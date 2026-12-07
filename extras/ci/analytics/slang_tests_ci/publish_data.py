# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Publish the static tracker and its public data into the analytics site."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil

from history import import_records, regenerate

SITE = Path(__file__).with_name("site")
FONT_LICENSE = Path(__file__).resolve().parents[4] / "LICENSES/OFL-1.1.txt"
PUBLIC_FILES = (
    "dashboard.json", "summary.json", "coverage.csv", "jobs.csv", "files.csv",
    "cases.csv", "uncovered-files.csv", "history.csv", "REPORT.md",
)


def validate(data):
    """Check the parsed dashboard's internal totals and case observations.

    The checks cover dashboard.json. The other public files are copied as supplied.
    """
    summary = data["summary"]
    assert len(data["jobs"]) == summary["jobs"], "Job count mismatch"
    assert len(data["cases"]) == summary["observed_unique_cases"], "Case count mismatch"
    assert sum(row["eligible"] for row in data["files"]) == summary["active_files"], "Inventory mismatch"
    for row in summary["matrix"]:
        assert 0 <= row["executed_cases"] <= row["observed_case_universe"]
    for job in data["jobs"]:
        assert job["observed_cases"] == job["executed_cases"] + job["ignored_cases"]
        assert sum(row["observed"] for row in job["backend_counts"].values()) == job["observed_cases"]
    for case in data["cases"]:
        for index, state in case["jobs"]:
            assert 0 <= index < len(data["jobs"])
            assert state in {"passed", "ignored", "FAILED", "failed(expected)"}


def publish_site(destination):
    """Copy static pages and assets into destination and version the asset URLs.

    Existing site files are overwritten in place. The data directory is untouched.
    """
    shutil.copytree(SITE, destination, dirs_exist_ok=True)
    shutil.copyfile(FONT_LICENSE, destination / "assets/fonts/OFL-1.1.txt")
    assets = sorted(path for path in (SITE / "assets").rglob("*") if path.suffix in {".css", ".js", ".woff2"})
    digest = hashlib.sha256()
    for path in assets:
        content = path.read_bytes()
        if path.suffix in {".css", ".js"}:
            content = content.replace(b"\r\n", b"\n")
        digest.update(path.relative_to(SITE).as_posix().encode("utf-8"))
        digest.update(b"\0")
        digest.update(hashlib.sha256(content).digest())
    version = digest.hexdigest()[:12].encode("ascii")
    for name in ("index.html", "history/index.html"):
        page = destination / name
        page.write_bytes(page.read_bytes().replace(b"__ASSET_VERSION__", version))


def publish_snapshot(source, destination):
    """Validate the collected dashboard, import its history, and replace public files.

    Writes happen in place and may leave partial updates on failure. Callers that
    need to preserve the published tracker on errors must use a staged destination.
    """
    validate(json.loads((source / "dashboard.json").read_text(encoding="utf-8")))
    data = destination / "data"
    data.mkdir(parents=True, exist_ok=True)
    import_records(source / "history", data / "history")
    regenerate(data / "history")
    for name in PUBLIC_FILES:
        shutil.copyfile(source / name, data / name)
    publish_site(destination)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    publish_snapshot(args.source, args.destination)
    print(f"Validated and copied {len(PUBLIC_FILES)} public files; job logs and raw per-job results stay local.")


if __name__ == "__main__":
    main()
