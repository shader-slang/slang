"""Copy immutable JSON observations to a results checkout; never commit or push."""
import argparse
from pathlib import Path
import shutil
from comparison_report import render


def export(source, destination):
    source = Path(source).resolve()/'compiler-comparison'
    destination = Path(destination).resolve()/'compiler-comparison'
    for path in source.glob('*/*/*/results.json'):
        target = destination/path.relative_to(source)
        if target.exists():
            if target.read_bytes() != path.read_bytes():
                raise ValueError(f'Immutable attempt differs: {target}')
            continue
        target.parent.mkdir(parents=True,exist_ok=True)
        temporary=target.with_suffix('.tmp')
        shutil.copyfile(path,temporary)
        temporary.replace(target)
    render(destination.parent)


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',required=True)
    parser.add_argument('--destination',required=True)
    args=parser.parse_args()
    export(args.source,args.destination)
