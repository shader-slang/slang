"""Run CLI profiling in a child with the same environment as lean compilation."""
import json
from pathlib import Path
import shutil
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'compile-perf'))
import bench
from lib.manifest import WorkloadSpec
from lib.corpus import dir_name


def stage_sources(spec, source_root, files):
    """Copy the exact authored inventory, including headers and nested imports.

    The compile-perf materializer accepts flat .slang corpora. Its prepared-input
    path lets this suite preserve its complete file graph without generating or
    rewriting shader text, or copying compiler outputs back into the inputs.
    """
    source = Path(spec.source_dir).resolve()
    destination = Path(source_root)/dir_name(spec, 1)
    destination.mkdir(parents=True, exist_ok=False)
    for name in files:
        path = (source/name).resolve()
        if not path.is_relative_to(source) or not path.is_file():
            raise ValueError('Profiling source must be a file inside the authored corpus')
        target = destination/path.relative_to(source)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, target)
    if not (destination/spec.main_file).is_file():
        raise ValueError('Profiling inventory is missing the entry point')
    return destination


def main():
    request = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8'))
    spec = WorkloadSpec(**request['spec'])
    stage_sources(spec, request['source'], request['source_files'])
    result = bench.run_spec(request['slangc'], spec,
                            1, request['samples'], 1, request['source'], request['output'],
                            prepared=True)
    Path(sys.argv[2]).write_text(json.dumps(result, allow_nan=False), encoding='utf-8')


if __name__ == '__main__':
    main()
