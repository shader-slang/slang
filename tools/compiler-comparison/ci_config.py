"""Prepare explicit compiler-comparison inputs before the timed CI collection."""
import argparse
import csv
import ctypes
import io
import json
from pathlib import Path
import re
import subprocess
import sys

import suite
from measure import digest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'compile-perf'))
from track import runner_id


RHI_REVISION = 'b856e6350ea09f63a16a6c7497faa1d741fdd735'


def gpu_record(output):
    """Reject ambiguous selection instead of assuming the runner label names a GPU."""
    rows = list(csv.reader(io.StringIO(output.strip())))
    if len(rows) != 1 or len(rows[0]) != 5:
        raise ValueError('Require exactly one visible NVIDIA GPU with compute capability')
    name, uuid, pci, driver, capability = [item.strip() for item in rows[0]]
    if (not name.startswith('NVIDIA ') or not uuid.startswith('GPU-') or
            not pci or not re.fullmatch(r'\d+\.\d+', driver) or
            not re.fullmatch(r'\d{1,2}\.\d', capability)):
        raise ValueError('Incomplete NVIDIA GPU/driver/architecture identity')
    return dict(name=name, uuid=uuid, pci_bus_id=pci, driver=driver,
                arch=capability.replace('.', ''))


def nvrtc_architectures(path):
    """Query the selected library in this preparation process, never in the timer."""
    library = ctypes.WinDLL(str(path))
    major, minor = ctypes.c_int(), ctypes.c_int()
    library.nvrtcVersion.argtypes = [ctypes.POINTER(ctypes.c_int), ctypes.POINTER(ctypes.c_int)]
    if library.nvrtcVersion(ctypes.byref(major), ctypes.byref(minor)) != 0 or (major.value, minor.value) != (13, 0):
        raise ValueError('CI reference requires NVRTC 13.0 and its matching builtins')
    count = ctypes.c_int()
    library.nvrtcGetNumSupportedArchs.argtypes = [ctypes.POINTER(ctypes.c_int)]
    library.nvrtcGetSupportedArchs.argtypes = [ctypes.POINTER(ctypes.c_int)]
    if library.nvrtcGetNumSupportedArchs(ctypes.byref(count)) != 0 or not 1 <= count.value <= 256:
        raise ValueError('Cannot query supported architectures from selected NVRTC')
    values = (ctypes.c_int * count.value)()
    if library.nvrtcGetSupportedArchs(values) != 0:
        raise ValueError('Cannot read supported architectures from selected NVRTC')
    return list(values)


def make_config(package, build, dxc, nvrtc, revision, gpu, supported):
    """Return suite settings for existing packages and the selected GPU.

    The caller must first verify NVRTC 13.0 and query supported architectures
    from that same library. This function checks paths, revision, architecture
    and the runtime DLL copy, raising ValueError on mismatches; it does not
    load the compiler or prove which companion modules execution will load.
    """
    if not re.fullmatch(r'[0-9a-f]{40}', revision):
        raise ValueError('Require the measured compiler full revision')
    if int(gpu['arch']) not in supported:
        raise ValueError('Selected NVRTC does not support the actual GPU architecture')
    paths = dict(slang_root=package, compile_driver=build/'compare-compile.exe',
                 runtime_driver=build/'compare-runtime.exe',
                 profile_driver=build/'compare-profile.exe', dxc=dxc, nvrtc=nvrtc)
    # Inventory the fixed CI packages, not arbitrary DLLs found through PATH.
    # This proves selected-file identity; loaded-module qualification is separate.
    # DXC v1.10.2611 uses its internal validator in ValidateAndAssembleToContainer
    # (tools/clang/tools/dxcompiler/dxcutil.cpp). It does not load dxil.dll.
    # An empty expected set is checked against the actual profiling snapshot.
    dependencies = dict(nvrtc=[nvrtc.parent/'nvrtc-builtins64_130.dll'], dxc=[])
    for path in [package/'bin/slangc.exe', package/'bin/slang-compiler.dll',
                 *[value for key, value in paths.items() if key != 'slang_root'],
                 *[p for group in dependencies.values() for p in group]]:
        if not path.is_file():
            raise ValueError(f'Missing selected compiler or harness: {path}')
    if digest(build/'slang-compiler.dll') != digest(package/'bin/slang-compiler.dll'):
        raise ValueError('Runtime harness DLL differs from selected Slang package')
    return dict(suite.DEFAULTS, **{key: str(value.resolve()) for key, value in paths.items()},
                driver_id='NVIDIA ' + gpu['driver'], arch=gpu['arch'],
                slang_revision=revision, rounds=3,
                elements_by_case=dict(material_8=16777216),
                batches=dict(suite.DEFAULTS['batches'], material_8=512, material_32=1024),
                measurement_identity=dict(cpu=runner_id(), gpu_uuid=gpu['uuid']),
                reference_dependencies={key: [str(p.resolve()) for p in group]
                                        for key, group in dependencies.items()},
                expected_runtime=dict(adapter=gpu['name'], rhi=RHI_REVISION))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('package', 'build', 'dxc', 'nvrtc', 'checkout', 'rhi', 'output'):
        parser.add_argument('--' + name, required=True, type=Path)
    args = parser.parse_args()
    if args.output.exists():
        raise ValueError('Use a new preparation directory for each execution')
    git = lambda root, *command: subprocess.check_output(
        ['git', '-C', str(root), *command], text=True).strip()
    revision = git(args.checkout, 'rev-parse', 'HEAD')
    if git(args.checkout, 'diff', '--name-only', 'HEAD'):
        raise ValueError('Measured compiler checkout has tracked modifications')
    rhi = git(args.rhi, 'rev-parse', 'HEAD')
    if rhi != RHI_REVISION or git(args.rhi, 'status', '--porcelain', '--untracked-files=no'):
        raise ValueError('RHI must match the clean pinned comparison revision')
    query = ['nvidia-smi', '--query-gpu=name,uuid,pci.bus_id,driver_version,compute_cap',
             '--format=csv,noheader']
    gpu = gpu_record(subprocess.check_output(query, text=True, timeout=30))
    supported = nvrtc_architectures(args.nvrtc)
    settings = make_config(args.package, args.build, args.dxc, args.nvrtc, revision, gpu, supported)
    # Hashes split report cohorts if a provisioned compiler changes in place.
    # No claim of driver or hardware qualification follows from this preflight:
    # the complete collection still checks output, runtime identity and stability.
    evidence = dict(gpu=gpu, measurement_identity=settings['measurement_identity'],
                    rhi_revision=rhi, nvrtc_supported_architectures=supported,
                    compiler_revision=revision,
                    reference_dependencies=suite.reference_dependencies(settings),
                    libraries={key: dict(path=str(path.resolve()), sha256=digest(path))
                               for key, path in dict(dxc=args.dxc, nvrtc=args.nvrtc,
                                   slang=args.package/'bin/slang-compiler.dll').items()})
    args.output.mkdir(parents=True, exist_ok=False)
    suite.write(args.output/'config.json', settings)
    suite.write(args.output/'preflight.json', evidence)
    suite.config(args.output/'config.json')
    print(json.dumps(evidence, indent=2))


if __name__ == '__main__':
    main()
