"""Run CLI profiling in a child with the same environment as lean compilation."""
import json
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'compile-perf'))
import bench
from lib.manifest import WorkloadSpec


def main():
    request = json.loads(Path(sys.argv[1]).read_text(encoding='utf-8'))
    result = bench.run_spec(request['slangc'], WorkloadSpec(**request['spec']),
                            1, request['samples'], 1, request['source'], request['output'])
    Path(sys.argv[2]).write_text(json.dumps(result, allow_nan=False), encoding='utf-8')


if __name__ == '__main__':
    main()
