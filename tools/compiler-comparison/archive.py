"""Copy immutable JSON observations to a results checkout; never commit or push."""
import argparse
from pathlib import Path
import shutil
from comparison_report import render


def copy_attempts(source, destination):
    """Copy only immutable observations, including failed attempts."""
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


def export(source, destination, report_directory=None):
    source = Path(source).resolve()/'compiler-comparison'
    destination = Path(destination).resolve()/'compiler-comparison'
    copy_attempts(source, destination)
    # The results repository commits observations and publishes derived reports
    # from analysis/. Include JSON there too so raw-result links remain usable
    # when only the report directory is deployed to GitHub Pages.
    report_root = Path(report_directory).resolve() if report_directory else destination.parent
    if report_root != destination.parent:
        copy_attempts(destination, report_root/'compiler-comparison')
    render(report_root)


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',required=True)
    parser.add_argument('--destination',required=True)
    parser.add_argument('--report-directory',help='Separate publication root, e.g. checkout/analysis')
    args=parser.parse_args()
    export(args.source,args.destination,args.report_directory)
