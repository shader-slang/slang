"""Measure matched cold/warm API and command-line service compilation boundaries."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import math
import re
import shutil
import os
from pathlib import Path
import platform
import statistics
import subprocess
import time

import perf
from lib import sensitive_workloads as workloads, shader_corpus


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def summary(samples):
    median = statistics.median(samples)
    return dict(samples=samples, median=median,
                relative_mad=statistics.median(abs(x-median) for x in samples)/median)


def validate_record(record):
    if not record.get("bytes", 0) > 0 or not record.get("api_ms", 0) > 0 or not math.isfinite(record["api_ms"]):
        raise ValueError("Compiler did not produce a valid timed output")
    return record


class Service:
    """Keep compiler context resident while serializing timed requests with a timeout."""
    def __init__(self, command, env, log):
        self.log = log.open("w", encoding="utf-8")
        self.process = subprocess.Popen(command, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                        stderr=self.log, text=True, bufsize=1)
        self.reader = ThreadPoolExecutor(max_workers=1)

    def sample(self):
        start = time.perf_counter()
        self.process.stdin.write("compile\n")
        self.process.stdin.flush()
        try:
            line = self.reader.submit(self.process.stdout.readline).result(timeout=120)
            result = validate_record(json.loads(line))
        except Exception:
            self.process.kill()
            raise
        result["command_ms"] = (time.perf_counter()-start)*1000
        return result

    def close(self):
        self.process.stdin.close()
        try:
            self.process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()
        self.process.stdout.close()
        self.reader.shutdown()
        self.log.close()
        if self.process.returncode:
            raise RuntimeError("Compiler service failed; see stderr log")


def collect(args):
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=False)
    libraries = {"slang": Path(args.slang).resolve(), "dxc": Path(args.dxc).resolve(), "nvrtc": Path(args.nvrtc).resolve()}
    driver = Path(args.driver).resolve()
    env = dict(os.environ, MATCHED_DXC=str(libraries['dxc'].parent), MATCHED_NVRTC=str(libraries['nvrtc'].with_suffix('')))
    env['PATH'] = ';'.join(str(p.parent) for p in libraries.values()) + ';' + env['PATH']
    result = dict(schema_version=2, measurement_mode="lean_comparison", shader_manifest_sha256=shader_corpus.manifest_hash(), complete=False, created_unix=time.time(),
                  environment=dict(host=platform.node(), os=platform.platform(), cpu=platform.processor()),
                  compiler=subprocess.check_output([str(libraries['slang'].parent/'slangc.exe'),'-version'],env=env,text=True,stderr=subprocess.STDOUT).strip(),
                  driver_sha256=digest(driver), driver_source_sha256=digest(perf.HERE/'native/compile-compare.cpp'),
                  libraries={k:dict(path=str(v),sha256=digest(v)) for k,v in libraries.items()},
                  policy=dict(samples=args.samples,rounds=args.rounds,warmup=2,architecture=args.arch,
                    cold='Fresh process and compiler context. API includes DLL load/init; command includes startup, source read, binary write and teardown.',
                    warm='Resident command-line service after two warmups. Fresh Slang session/module, DXC compile or NVRTC program each request. Command includes IPC/read/write.',
                    cache='OS filesystem caches are not flushed; cold means process/context-cold, not machine-cold.',
                    api='In-memory source through copied DXIL/PTX output and request cleanup; no source/binary file I/O or GPU pipeline/JIT; cold includes library/context initialization.',
                    instrumentation='No phase profiling or successful diagnostic retrieval/logging; errors invalidate the sample.',
                    flags='Slang O3, row-major, sm_6_6; DXC O3/Zpr/cs_6_6; NVRTC C++17/fmad, matching CUDA architecture.'),cases=[])
    shutil.copyfile(shader_corpus.ROOT/"manifest.json", output/"shader-manifest.json")
    shutil.copyfile(perf.HERE/"native/compile-compare.cpp", output/"compile-compare.cpp")
    shutil.copyfile(driver, output/driver.name)
    perf.write_json(output/'results.json',result)
    for backend, reference, language in [('cuda','nvrtc','cuda'),('d3d12','dxc','hlsl')]:
        for case in workloads.CASES:
            directory=output/backend/case
            directory.mkdir(parents=True)
            sources={}
            commands={}
            for implementation, lang in [('slang','slang'),(reference,language)]:
                source=directory/('main.slang' if implementation=='slang' else 'reference.'+lang)
                source.write_text(workloads.generate(case,lang),encoding='utf-8')
                sources[implementation]=dict(path=str(source.relative_to(output)),sha256=digest(source))
                commands[implementation]=[str(driver),implementation,str(libraries[implementation]),backend,args.arch,str(source)]
            row=dict(case=case,backend=backend,reference=reference,sources=sources,implementations={})
            for implementation in commands:
                row['implementations'][implementation]={mode:dict(samples=[],binary_hashes=[]) for mode in ['cold','warm']}
            for round_index in range(args.rounds):
                order=list(commands) if round_index%2==0 else list(reversed(commands))
                for i in range(args.samples):
                    for implementation in order if i%2==0 else order[::-1]:
                        binary=directory/(implementation+'-cold.bin')
                        command=commands[implementation]+[str(binary),'once']
                        start=time.perf_counter()
                        process=subprocess.run(command,env=env,capture_output=True,text=True,timeout=120)
                        elapsed=(time.perf_counter()-start)*1000
                        (directory/(implementation+'-cold.stderr.log')).write_text(process.stderr,encoding='utf-8')
                        if process.returncode: raise RuntimeError(f'{implementation} failed: {process.stderr}')
                        sample=validate_record(json.loads(process.stdout));sample.update(command_ms=elapsed,round=round_index)
                        data=row['implementations'][implementation]['cold'];data['samples'].append(sample);data['binary_hashes'].append(digest(binary))
                services={}
                try:
                    for implementation in order:
                        binary=directory/(implementation+'-warm.bin')
                        services[implementation]=Service(commands[implementation]+[str(binary),'service'],env,
                                                        directory/(implementation+f'-warm-{round_index}.stderr.log'))
                        for _ in range(2): services[implementation].sample()
                    for i in range(args.samples):
                        for implementation in order if i%2==0 else order[::-1]:
                            sample=services[implementation].sample();sample['round']=round_index
                            data=row['implementations'][implementation]['warm'];data['samples'].append(sample)
                            data['binary_hashes'].append(digest(directory/(implementation+'-warm.bin')))
                finally:
                    for service in services.values(): service.close()
            for implementation, modes in row['implementations'].items():
                for mode,data in modes.items():
                    data['timers']={key:summary([s[key] for s in data['samples']]) for key in ['api_ms','command_ms']}
                    if len(set(data['binary_hashes']))!=1: raise ValueError('Compiled output changed between samples')
                    binary=directory/(implementation+'-'+mode+'.bin')
                    if backend == 'cuda':
                        target=re.search(rb'\.target\s+sm_(\d+)',binary.read_bytes())
                        if not target or target[1].decode()!=args.arch: raise ValueError('PTX architecture mismatch')
                    # Validate each cold/warm artifact using the same CPU expectations as runtime benchmarks.
                    command=[str(Path(args.runner).resolve()),'--backend',backend,'--case',case,'--directory',str(directory),
                             '--reference-binary',str(binary),'--elements','65536','--batch','1','--samples','3','--max-samples','3','--target-ms','1']
                    process=subprocess.run(command,env=env,capture_output=True,text=True,timeout=120)
                    (directory/(implementation+'-'+mode+'.validation.json')).write_text(process.stdout,encoding='utf-8')
                    (directory/(implementation+'-'+mode+'.validation.log')).write_text(process.stderr,encoding='utf-8')
                    validation=json.loads(process.stdout)
                    if process.returncode not in (0,2) or not validation.get('validated') or validation.get('reference_cache_hits',0)<1: raise ValueError(f'Output validation failed: {case}/{implementation}/{mode}')
                    data['validated']=True
            result['cases'].append(row)
            perf.write_json(output/'results.json',result)
            print(f'{backend} {case}: measured and validated',flush=True)
    result['complete']=True
    perf.write_json(output/'results.json',result)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ['driver','slang','dxc','nvrtc','runner','output']: parser.add_argument('--'+name,required=True)
    parser.add_argument('--arch',default='89')
    parser.add_argument('--samples',type=int,default=10)
    parser.add_argument('--rounds',type=int,default=2)
    args=parser.parse_args()
    if args.samples<3 or args.rounds<2: parser.error('Require at least three samples and two rounds')
    collect(args)


if __name__=='__main__': main()
