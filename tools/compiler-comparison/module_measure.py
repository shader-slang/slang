"""Measure authored Slang libraries separately from full-source vendor comparisons."""
import json
from pathlib import Path
import shutil
import subprocess

from measure import compile_requests, digest, lifecycle


def manifest(directory):
    """Return the optional library description, restricted to local authored files."""
    path = directory / 'module.json'
    if not path.exists():
        return None
    spec = json.loads(path.read_text(encoding='utf-8'))
    if set(spec) != {'source', 'artifact'}:
        raise ValueError('Module manifest requires source and artifact')
    for key in ('source', 'artifact'):
        value = spec[key]
        if (not isinstance(value, str) or not value or
                Path(value).name != value or '/' in value or '\\' in value):
            raise ValueError('Module manifest paths must be local filenames')
    if (not spec['source'].endswith('.slang') or not (directory/spec['source']).is_file() or
            spec['artifact'] != Path(spec['source']).stem + '.slang-module'):
        raise ValueError('Module artifact must match its authored source module')
    return spec


def reject_source_fallback(command, consumer, artifact, env):
    """Prove missing and corrupt binaries cannot silently compile from library source."""
    controls = {}
    for name in ('missing', 'corrupt'):
        directory = consumer.parent/name
        directory.mkdir()
        shutil.copy2(consumer/'main.slang', directory/'main.slang')
        if name == 'corrupt':
            (directory/artifact).write_bytes(b'Not a Slang module\n')
        process = subprocess.run(command + [str(directory/'main.slang'),
            str(directory/'target.bin'), 'once'], env=env, capture_output=True,
            text=True, timeout=120)
        (directory/'stderr.log').write_text(process.stderr, encoding='utf-8')
        if process.returncode == 0 or (directory/'target.bin').exists():
            raise ValueError(f'{name} module unexpectedly compiled; source fallback is possible')
        # A crash is not a successful negative control. Require a module diagnostic.
        if process.returncode != 1 or 'error[' not in process.stderr or Path(artifact).stem not in process.stderr:
            raise ValueError(f'{name} module failed without a module diagnostic: {process.stderr}')
        controls[name] = dict(exit_code=process.returncode, diagnostics=process.stderr)
    return controls


def collect(settings, library, backend, directory, env, expected_target, output=None):
    """Collect library creation and binary-only consumer compilation cold and warm.

    Each artifact is built with this exact compiler and source tree. No vendor
    speedup ratio is meaningful here: the consumer receives precompiled Slang IR.
    Require byte-identical target output to the full-source path before sharing
    its GPU validation. Errors propagate to the suite's independent stage record.
    """
    spec = manifest(directory)
    if spec is None:
        return None
    root = output if output is not None else directory/'modules'
    root.mkdir()
    command = [settings['compile_driver'], 'slang', str(library), backend, str(settings['arch'])]
    build = root/'build'
    build.mkdir()
    # Keep authored sources at the same paths used by full-source compilation.
    # Only output and worker logs go in the build directory.
    result = dict(policy='serialized-library-and-source-free-consumer-v1',
                  compiler_sha256=digest(library), manifest=spec,
                  sources={p.name:digest(p) for p in directory.iterdir() if p.is_file()
                           and p.suffix in ('.slang', '.slangh')})
    result['build'] = compile_requests({'slang':command+[str(directory/spec['source'])]},
        build, env, settings['compile_samples'], settings['rounds'], operation='module')['slang']
    consumer = root/'consumer'
    consumer.mkdir()
    shutil.copy2(directory/'main.slang', consumer/'main.slang')
    artifact = consumer/spec['artifact']
    shutil.copy2(build/'slang.bin', artifact)
    result['artifact_sha256'] = digest(artifact)
    result['artifact_bytes'] = artifact.stat().st_size
    result['controls'] = reject_source_fallback(command, consumer, spec['artifact'], env)
    result['consumer'] = compile_requests({'slang':command+[str(consumer/'main.slang')]},
        consumer, env, settings['compile_samples'], settings['rounds'])['slang']
    result['target_sha256'] = digest(consumer/'slang.bin')
    if result['target_sha256'] != expected_target:
        raise ValueError('Module consumer target differs from full source; separate GPU validation is required')
    if digest(artifact) != result['artifact_sha256']:
        raise ValueError('Compiler changed the staged binary module')
    result['valid'] = True
    return result


def profile(settings, library, backend, directory, env, result, output=None):
    """Profile validated operations independently; failure preserves lean observations."""
    root = output if output is not None else directory/'modules'
    build, consumer = root/'build', root/'consumer'
    spec = result['manifest']
    if (digest(library) != result['compiler_sha256'] or
            digest(consumer/spec['artifact']) != result['artifact_sha256']):
        raise ValueError('Module compiler or artifact changed before profiling')
    profiles = {}
    reference = 'nvrtc' if backend == 'cuda' else 'dxc'
    profiles['build'] = lifecycle(settings['profile_driver'], library, backend,
        str(settings['arch']), build, env, settings['profile_samples'], result['artifact_sha256'],
        source_name=str(directory/spec['source']), operation='module', dependencies=[])
    profiles['consumer'] = lifecycle(settings['profile_driver'], library, backend,
        str(settings['arch']), consumer, env, settings['profile_samples'], result['target_sha256'],
        downstream=settings[reference], dependencies=settings.get('reference_dependencies', {}).get(reference))
    return profiles
