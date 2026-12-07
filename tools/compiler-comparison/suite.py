"""Local-first CUDA/HLSL comparison collection, release matrices and history rendering."""
import argparse
import datetime as dt
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import sys
import time
import uuid

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'compile-perf'))
from measure import compile_pair, digest, summary, lifecycle
import module_measure
from runtime_quality import assess_pair, DEFAULT_MAX_ROUND_SPREAD

CASES = ('registers_16', 'registers_48', 'loops_8', 'loops_32', 'material_8', 'material_32')
DEFAULTS = dict(cases=list(CASES), backends=['cuda', 'd3d12'], arch='89', elements=2097152, elements_by_case={},
                batches=dict(registers_16=32, registers_48=8, loops_8=256, loops_32=64, material_8=2048, material_32=512), compile_samples=7, runtime_samples=10, profile_samples=5, rounds=2,
                max_mad=0.05, max_round_spread=DEFAULT_MAX_ROUND_SPREAD, min_batch_ms=20, compiler_cache_policy="disabled")
RUNTIME_POLICY = 'gpu-conditioning-1000ms-after-validation-v1'
PATHS = ('slang_root', 'compile_driver', 'runtime_driver', 'profile_driver', 'dxc', 'nvrtc')


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix('.tmp')
    temporary.write_text(json.dumps(data, indent=2, allow_nan=False) + '\n', encoding='utf-8')
    # Windows readers/scanners can briefly deny atomic replacement. Retry only
    # sharing/access errors, outside compiler/GPU timing; persistent errors fail.
    for attempt in range(21):
        try:
            temporary.replace(path)
            break
        except PermissionError as error:
            if getattr(error, 'winerror', None) not in (5, 32) or attempt == 20:
                raise
            time.sleep(0.05)


def config(path):
    path = Path(path).resolve()
    data = dict(DEFAULTS, **json.loads(path.read_text(encoding='utf-8')))
    unknown = set(data) - set(DEFAULTS) - set(PATHS) - {'driver_id', 'slang_revision', 'expected_runtime', 'reference_dependencies', 'measurement_identity'}
    if unknown: raise ValueError(f'Unknown settings: {sorted(unknown)}')
    if 'measurement_identity' in data:
        from machine_identity import validate
        validate(data['measurement_identity'])
    if data['compiler_cache_policy'] != 'disabled': raise ValueError('Only disabled compiler caching is supported')
    for key in PATHS:
        data[key] = str((path.parent / data[key]).resolve())
    if not data.get('driver_id'): raise ValueError('Record the actual GPU driver_id')
    if not data['cases'] or set(data['cases']) - set(CASES): raise ValueError('Unknown or empty cases')
    if not data['backends'] or set(data['backends']) - {'cuda', 'd3d12'}: raise ValueError('Unknown backend')
    for key in ('compile_samples', 'runtime_samples', 'profile_samples'):
        if type(data[key]) is not int or not 3 <= data[key] <= 1000: raise ValueError(f'Invalid {key}')
    if type(data['rounds']) is not int or not 2 <= data['rounds'] <= 20: raise ValueError('Require at least two alternating rounds')
    if not isinstance(data['elements_by_case'], dict) or set(data['elements_by_case']) - set(CASES):
        raise ValueError('Invalid per-case element counts')
    if any(type(n) is not int or not 65536 <= n <= 16777216 or n % 256
           for n in [data['elements'], *data['elements_by_case'].values()]):
        raise ValueError('Invalid element count')
    if set(data['batches']) != set(CASES) or any(type(v) is not int or not 1 <= v <= 2048 for v in data['batches'].values()):
        raise ValueError('Specify a fixed batch for every case')
    if not re.fullmatch(r'\d{2,3}', str(data['arch'])): raise ValueError('Invalid CUDA architecture')
    for key in ('max_mad', 'max_round_spread', 'min_batch_ms'):
        if not isinstance(data[key], (float, int)) or not math.isfinite(data[key]) or data[key] <= 0:
            raise ValueError(f'Invalid {key}')
    if 'expected_runtime' in data:
        expected = data['expected_runtime']
        if (not isinstance(expected, dict) or set(expected) != {'adapter', 'rhi'} or
                not isinstance(expected['adapter'], str) or not expected['adapter'].strip() or
                not isinstance(expected['rhi'], str) or not re.fullmatch(r'[0-9a-f]{40}', expected['rhi'])):
            raise ValueError('Invalid expected_runtime preflight identity')
    if 'reference_dependencies' in data:
        dependencies = data['reference_dependencies']
        if not isinstance(dependencies, dict) or set(dependencies) != {'nvrtc', 'dxc'}:
            raise ValueError('Invalid reference dependency inventory')
        for kind, paths in dependencies.items():
            if (not isinstance(paths, list) or (kind == 'nvrtc' and not paths) or
                    any(not isinstance(p, str) or not p.strip() for p in paths)):
                raise ValueError('Invalid reference dependency paths')
            resolved = [str((path.parent / p).resolve()) for p in paths]
            names = [Path(p).name.lower() for p in resolved]
            if len(set(names)) != len(names) or any(Path(p).suffix.lower() != '.dll' for p in resolved):
                raise ValueError('Reference dependencies need unique DLL names')
            dependencies[kind] = resolved
    return data


def label_check(kind, label):
    if not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]*', label): raise ValueError('Unsafe archive label')
    if kind == 'release' and not re.fullmatch(r'v\d{4}\.\d+', label):
        raise ValueError('Backfills use main release tags, e.g. v2026.19')
    if kind == 'daily': dt.date.fromisoformat(label)


def compiler_environment(runtime_env):
    """Disable persistent CUDA compilation caching without changing GPU execution."""
    return dict(runtime_env, CUDA_CACHE_DISABLE='1')


def cache_contract(compile_env, runtime_env):
    return dict(requested='disabled',
                cuda=dict(mechanism='CUDA_CACHE_DISABLE', value=compile_env['CUDA_CACHE_DISABLE']),
                dxc='No application result cache; fresh compile requests',
                slang='Fresh sessions/modules; global session retained only in warm service',
                os_cache='Not flushed', runtime_cuda_cache_disable=runtime_env.get('CUDA_CACHE_DISABLE'),
                cold='Fresh process and compiler context', warm='Fresh requests in resident context')


def validate_runtime_sample(sample, version, expected_runtime=None):
    if not sample.get('validated') or sample.get('compiler', '').lstrip('v') != version.lstrip('v'):
        raise ValueError('Runtime validation/compiler identity mismatch; build runner against selected package')
    if sample.get('runtime_policy') != RUNTIME_POLICY:
        raise ValueError('Runtime conditioning policy mismatch; rebuild the runtime runner')
    duration = sample.get('conditioning_gpu_ms')
    batches = sample.get('conditioning_batches')
    if (type(duration) not in (int, float) or not math.isfinite(duration) or duration < 1000 or
            type(batches) is not int or not 1 <= batches <= 10000):
        raise ValueError('Runtime GPU conditioning is incomplete or invalid')
    if expected_runtime and any(sample.get(key) != value for key, value in expected_runtime.items()):
        raise ValueError('Runtime device/RHI differs from the preflight identity')


def profile_cli(slangc, spec, samples, directory, env, source_files=None):
    request = directory/'profile-request.json'
    result = directory/'profile-result.json'
    if source_files is None:
        source_root = Path(spec['source_dir'])
        source_files = [p.relative_to(source_root).as_posix() for p in sorted(source_root.rglob('*')) if p.is_file()]
    write(request, dict(slangc=str(slangc), spec=spec, samples=samples, source_files=source_files,
                        source=str(directory/'profile-source'), output=str(directory/'profile-output')))
    process = subprocess.run([sys.executable, str(HERE/'profile_worker.py'), str(request), str(result)],
                             env=env, capture_output=True, text=True, timeout=600)
    (directory/'profile-worker.log').write_text(process.stdout+process.stderr, encoding='utf-8')
    if process.returncode: raise RuntimeError('CLI profiling failed: '+process.stderr)
    return json.loads(result.read_text(encoding='utf-8'))


def cuda_architecture_flags(driver, library, architecture, env):
    """Use the selected Slang's capability vocabulary, queried in a separate process."""
    arch = str(architecture)
    result = json.loads(subprocess.check_output(
        [str(driver), 'slang', str(library), 'cuda', arch, 'architecture'],
        env=env, text=True, timeout=120))
    capability = f'cuda_sm_{arch[:-1]}_{arch[-1]}'
    if result.get('architecture') != arch or result.get('capability') not in ('', capability):
        raise ValueError('Invalid CUDA architecture discovery result')
    return (['-capability', capability] if result['capability'] else
            ['-Xnvrtc', '--gpu-architecture=compute_' + arch])


def reference_dependencies(settings):
    """Record companion files outside timing; this is not loaded-module telemetry."""
    return {kind: {Path(p).name.lower(): digest(p) for p in paths}
            for kind, paths in settings.get('reference_dependencies', {}).items()}


def collect(settings, results, kind, label):
    label_check(kind, label)
    if kind == 'daily' and not re.fullmatch(r'[0-9a-f]{40}', settings.get('slang_revision', '')):
        raise ValueError('Daily collection requires the measured compiler slang_revision SHA')
    stamp = dt.datetime.now(dt.timezone.utc).isoformat()
    output = Path(results).resolve() / 'compiler-comparison' / kind / label / uuid.uuid4().hex[:12]
    output.mkdir(parents=True)
    data = dict(schema_version=2, complete=False, kind=kind, label=label, created=stamp,
                compiler='unavailable', rows=[], config=settings,
                environment=dict(host=platform.node(), os=platform.platform(), driver=settings.get('driver_id')))
    if 'measurement_identity' in settings:
        data['environment']['measurement_identity'] = settings['measurement_identity']
    write(output/'results.json', data)
    try:
        slangc = Path(settings['slang_root']) / 'bin/slangc.exe'
        libraries = dict(slang=slangc.parent / 'slang-compiler.dll', dxc=Path(settings['dxc']), nvrtc=Path(settings['nvrtc']))
        env = dict(os.environ, MATCHED_DXC=str(libraries['dxc'].parent), MATCHED_NVRTC=str(libraries['nvrtc'].with_suffix('')))
        env['PATH'] = ';'.join(str(p.parent) for p in libraries.values()) + ';' + env['PATH']
        runtime_env = env
        env = compiler_environment(runtime_env)
        version = subprocess.check_output([str(slangc), '-version'], env=env, stderr=subprocess.STDOUT, text=True).strip()
        if kind == 'release' and version.lstrip('v') != label[1:]: raise ValueError(f'Release label differs from compiler: {version}')
        source_hashes = {p.relative_to(HERE).as_posix(): digest(p) for case in settings['cases'] for p in sorted((HERE/'shaders'/case).rglob('*')) if p.is_file()}
        harness = {p.relative_to(HERE).as_posix(): digest(p) for p in sorted((HERE/'native').iterdir())}
        harness.update({name: digest(HERE/name) for name in ('suite.py', 'measure.py', 'module_measure.py', 'profile_worker.py', 'runtime_quality.py', 'machine_identity.py')})
        data = dict(schema_version=2, complete=False, kind=kind, label=label, created=stamp,
                    compiler=version, config=settings, runtime_policy=RUNTIME_POLICY, cache_policy=cache_contract(env, runtime_env), environment=dict(host=platform.node(), os=platform.platform(), driver=settings['driver_id']),
                    sources=source_hashes, harness=harness, libraries={k:digest(v) for k,v in libraries.items()},
                    binaries={key:digest(settings[key]) for key in ('compile_driver','runtime_driver','profile_driver')}, rows=[])
        if 'reference_dependencies' in settings:
            data['reference_dependencies'] = reference_dependencies(settings)
        if 'measurement_identity' in settings:
            data['environment']['measurement_identity'] = settings['measurement_identity']
        if 'cuda' in settings['backends']:
            data['cuda_architecture_flags'] = cuda_architecture_flags(
                settings['compile_driver'], libraries['slang'], settings['arch'], env)
    except Exception as error:
        data['error'] = str(error)
        write(output/'results.json', data)
        raise
    write(output/'results.json', data)
    try:
        for backend in settings['backends']:
            reference = 'nvrtc' if backend == 'cuda' else 'dxc'
            for case in settings['cases']:
                batch = settings['batches'][case]
                elements = settings.get('elements_by_case', {}).get(case, settings['elements'])
                directory = output/backend/case
                shutil.copytree(HERE/'shaders'/case, directory)
                row = dict(elements=elements, batch=batch, case=case, backend=backend,
                           reference=reference, compile={}, compile_valid=False,
                           runtime={impl: [] for impl in ('slang', reference)}, stable=False, errors={})
                data['rows'].append(row)

                def stage(name, action):
                    """Checkpoint a stage even on failure; independent later stages may proceed."""
                    try:
                        action()
                        return True
                    except Exception as error:
                        row['errors'][name] = str(error)
                        return False
                    finally:
                        write(output/'results.json', data)

                def compile_case():
                    row['compile'] = compile_pair(settings['compile_driver'], libraries, backend,
                        str(settings['arch']), directory, env, settings['compile_samples'], settings['rounds'])
                    if backend == 'cuda':
                        for impl in ('slang', reference):
                            target = re.search(rb'\.target\s+sm_(\d+)', (directory/(impl+'.bin')).read_bytes())
                            if not target or target[1].decode() != str(settings['arch']):
                                actual = target[1].decode() if target else 'missing'
                                raise ValueError(f'{impl} PTX target sm_{actual} differs from requested sm_{settings["arch"]}; selected compiler may not support this architecture')
                    row['compile_valid'] = True

                if not stage('compile', compile_case):
                    continue

                def runtime_case():
                    runtime = row['runtime']
                    for round_index in range(settings['rounds']):
                        order = list(runtime) if round_index % 2 == 0 else list(reversed(runtime))
                        for impl in order:
                            command = [settings['runtime_driver'], backend, case, str(directory), str(directory/(impl+'.bin')),
                                       str(elements), str(batch), str(settings['runtime_samples'])]
                            process = subprocess.run(command, env=runtime_env, capture_output=True, text=True, timeout=600)
                            (directory/f'{impl}-runtime-{round_index}.log').write_text(process.stderr, encoding='utf-8')
                            (directory/f'{impl}-runtime-{round_index}.json').write_text(process.stdout, encoding='utf-8')
                            if process.returncode: raise RuntimeError(f'{backend}/{case}/{impl}: {process.stderr}')
                            sample = json.loads(process.stdout)
                            runtime[impl].append(sample)
                            write(output/'results.json', data)
                            validate_runtime_sample(sample, version, settings.get('expected_runtime'))
                    identities = {(r['rhi'],r['adapter'],r['timestamp_frequency']) for rounds in runtime.values() for r in rounds}
                    if len(identities) != 1: raise ValueError('Runtime implementations used different devices or harnesses')
                    row['runtime_quality'] = assess_pair(runtime, settings, batch)
                    row['runtime_summary'] = {impl:summary([v for r in rounds for v in r['gpu_ms']]) for impl,rounds in runtime.items()}
                    row['stable'] = all(v['stable'] for v in row['runtime_quality'].values())

                stage('runtime', runtime_case)
                flags = ['-target', 'ptx' if backend == 'cuda' else 'dxil', '-profile', 'sm_6_6', '-O3', '-matrix-layout-row-major',
                         '-dxc-path', str(libraries['dxc'].parent), '-nvrtc-path', str(libraries['nvrtc'].with_suffix(''))]
                if backend == 'cuda': flags += data['cuda_architecture_flags']
                spec = dict(name=case, bucket='compiler_comparison', default_size=1,
                                    source_dir=str(directory), main_file='main.slang', extra_flags=flags, downstream_required=True)
                def profile_case():
                    authored_files = [p.relative_to(HERE/'shaders'/case).as_posix()
                                      for p in sorted((HERE/'shaders'/case).rglob('*')) if p.is_file()]
                    row['profile'] = profile_cli(slangc, spec, settings['profile_samples'], directory, env, authored_files)
                    if not row['profile']['ok']:
                        raise RuntimeError(f"Phase profiling failed: {row['profile']['error']}")

                stage('profile', profile_case)
                for impl, key in (('slang', 'lifecycle'), (reference, 'reference_lifecycle')):
                    def profile_api():
                        row[key] = lifecycle(settings['profile_driver'], libraries[impl], backend,
                            str(settings['arch']), directory, env, settings['profile_samples'],
                            digest(directory/(impl+'.bin')), kind=impl,
                            downstream=libraries[reference] if impl == 'slang' else None,
                            dependencies=settings.get('reference_dependencies', {}).get(reference))
                    stage(key, profile_api)
                if (directory/'module.json').exists():
                    def module_case():
                        row['modules'] = module_measure.collect(settings, libraries['slang'],
                            backend, directory, env, digest(directory/'slang.bin'))
                    if stage('modules', module_case):
                        def module_profiles():
                            row['modules']['profiles'] = module_measure.profile(settings, libraries['slang'],
                                backend, directory, env, row['modules'])
                        stage('module_profiles', module_profiles)
                print(f'{backend}/{case}: runtime stable={row["stable"]}; failed stages={list(row["errors"])}', flush=True)
        failures = [f'{r["backend"]}/{r["case"]}/{name}: {error}'
                    for r in data['rows'] for name,error in r['errors'].items()]
        if failures:
            raise RuntimeError('\n'.join(failures))
        data['complete'] = True
    except Exception as error:
        data['error'] = str(error)
        raise
    finally:
        write(output/'results.json', data)
    print(output, flush=True)
    return output


def backfill(matrix, results):
    matrix = Path(matrix).resolve()
    entries = json.loads(matrix.read_text(encoding='utf-8'))
    failures = []
    for entry in entries:
        try:
            collect(config(matrix.parent/entry['config']), results, 'release', entry['release'])
        except Exception as error:
            failures.append(f"{entry['release']}: {error}")
    if failures: raise RuntimeError('\n'.join(failures))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    run = commands.add_parser('run')
    run.add_argument('--config', required=True)
    run.add_argument('--kind', choices=['local','daily','release'], default='local')
    run.add_argument('--label', default=dt.date.today().isoformat())
    fill = commands.add_parser('backfill'); fill.add_argument('--matrix', required=True)
    for command in (run, fill, commands.add_parser('report')):
        command.add_argument('--results', default=str(HERE/'results'))
    args = parser.parse_args()
    try:
        if args.command == 'run': collect(config(args.config), args.results, args.kind, args.label)
        elif args.command == 'backfill': backfill(args.matrix, args.results)
    finally:
        from comparison_report import render
        render(Path(args.results).resolve())


if __name__ == '__main__': main()
