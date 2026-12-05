"""Collect instrumented Slang CLI phases separately from lean compiler comparisons."""
import argparse
import dataclasses
from pathlib import Path
import platform
import shutil
import subprocess
import time

import perf
from lib import manifest, shader_corpus, sensitive_workloads


def collect(args):
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=False)
    slangc = Path(args.slangc).resolve()
    libraries = {name: Path(getattr(args, name)).resolve() for name in ('dxc', 'nvrtc')}
    flag = perf.bench.resolve_perf_flag(str(slangc))
    result = dict(schema_version=1, measurement_mode="slang_phase_profile", complete=False,
                  created_unix=time.time(), environment=dict(host=platform.node()),
                  compiler=subprocess.check_output([str(slangc), "-version"], stderr=subprocess.STDOUT, text=True).strip(),
                  compiler_sha256=perf.digest(slangc.read_bytes()),
                  libraries={k: dict(path=str(v), sha256=perf.digest(v.read_bytes())) for k, v in libraries.items()},
                  compiler_library_sha256=perf.digest((slangc.parent / "slang-compiler.dll").read_bytes()),
                  shader_manifest_sha256=shader_corpus.manifest_hash(),
                  policy=dict(samples=args.samples, warmup=1, boundary="Fresh instrumented CLI process; phase slices partition compileInner, not API or process wall time.",
                              instrumentation=flag, architecture=args.arch), cases=[])
    shutil.copyfile(shader_corpus.ROOT / "manifest.json", output / "shader-manifest.json")
    perf.write_json(output / "results.json", result)
    for backend in args.backends.split(","):
        for case in sensitive_workloads.CASES:
            flags = ["-target", {"cuda": "ptx", "d3d12": "dxil", "vulkan": "spirv"}[backend],
                     "-profile", "sm_6_6", "-O3", "-matrix-layout-row-major"]
            flags += ["-dxc-path", str(libraries["dxc"].parent), "-nvrtc-path", str(libraries["nvrtc"].with_suffix(""))]
            if backend == "cuda":
                flags += ["-capability", f"cuda_sm_{args.arch[:-1]}_{args.arch[-1]}"]
            spec = dataclasses.replace(manifest.BY_NAME["runtime_" + case], extra_flags=flags, downstream_required=True)
            record = perf.bench.run_spec(str(slangc), spec, spec.default_size, args.samples, 1,
                                         str(output / backend / "sources"), str(output / backend / "artifacts"))
            row = dict(case=case, backend=backend, source_sha256=perf.source_hash(spec.gen(spec.default_size)), run=record)
            result["cases"].append(row)
            perf.write_json(output / "results.json", result)
            if not record["ok"] or not record["timers"].get("compileInner"):
                raise RuntimeError(f"Profiling failed for {backend}/{case}: {record['error']}")
            print(f"{backend} {case}: profiled ({record['timer_schema']})", flush=True)
    result["complete"] = True
    perf.write_json(output / "results.json", result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--slangc", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--dxc", required=True)
    parser.add_argument("--nvrtc", required=True)
    parser.add_argument("--samples", type=int, default=10)
    parser.add_argument("--arch", default="89")
    parser.add_argument("--backends", default="cuda,d3d12")
    args = parser.parse_args()
    if args.samples < 3 or not args.arch.isdigit() or len(args.arch) < 2:
        parser.error("Require at least three samples and a numeric CUDA architecture")
    if any(b not in ("cuda", "d3d12", "vulkan") for b in args.backends.split(",")):
        parser.error("Supported backends: cuda,d3d12,vulkan")
    collect(args)


if __name__ == "__main__":
    main()
