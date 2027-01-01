#!/usr/bin/env python3
"""Generate nightly coverage summaries for Linux and macOS.

Parse the full-library and slangc llvm-cov reports and validate their TOTAL
rows. Use the same covered and total counts for the dashboard JSON and
GitHub Actions summary.
"""

import argparse
import json
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "coverage-html"))
from lcov_io import format_percent, parse_llvm_cov_report


def add_report(summary, markdown, path, title, prefix=""):
    """Update summary with the report's metrics and append a section to markdown.

    Raise ValueError if the TOTAL row is missing, has no instrumented lines,
    or contains invalid counts. Both outputs may be partially updated on error.

    For example, llvm-cov prints "325 91 72.00%" for 325 lines with 91 missed.
    The dashboard needs 234 lines hit and 325 found. The parser already computes
    the hit count from the total and missed columns for each metric.
    """
    totals = parse_llvm_cov_report(path).total
    if totals.line_total <= 0:
        raise ValueError(f"{path}: expected a TOTAL row with instrumented lines")

    markdown.extend(["", f"## {title}"])
    for metric, counts, hit, total in (
        ("line", "lines", totals.line_hit, totals.line_total),
        ("region", "regions", totals.region_hit, totals.region_total),
        ("function", "functions", totals.func_hit, totals.func_total),
        ("branch", "branches", totals.branch_hit, totals.branch_total),
    ):
        if not 0 <= hit <= total:
            raise ValueError(f"{path}: invalid {metric} counts ({hit} / {total})")
        percent = format_percent(hit, total)
        summary[f"{prefix}{metric}_coverage"] = percent
        summary[f"{prefix}{counts}_hit"] = hit
        summary[f"{prefix}{counts}_found"] = total
        markdown.append(f"- **{metric.title()} Coverage:** {percent} ({hit} / {total})")


def main():
    """Read coverage-report.txt and coverage-report-slangc.txt in the working directory.

    Both reports must pass validation before the CLI writes coverage-summary.json
    or appends to the two required GitHub Actions files. GITHUB_STEP_SUMMARY
    names the file for the Markdown report. GITHUB_OUTPUT names the file for
    the full-library line coverage percentage.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--platform", required=True, choices=["linux", "macos"])
    parser.add_argument("--arch", required=True)
    parser.add_argument("--date", required=True)
    parser.add_argument("--commit", required=True)
    args = parser.parse_args()

    summary = {
        "date": args.date,
        "commit": args.commit,
        "platform": args.platform,
        "platform_detail": f"{args.platform}-{args.arch}",
    }
    markdown = ["# Coverage Report"]
    add_report(summary, markdown, "coverage-report.txt", "Full Library")
    add_report(summary, markdown, "coverage-report-slangc.txt", "slangc Compiler Pipeline", "slangc_")
    summary["_version"] = 2
    Path("coverage-summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as output:
        print("\n".join(markdown), file=output)
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
        print(f"coverage={summary['line_coverage']}", file=output)


if __name__ == "__main__":
    main()
