# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Refresh the test tracker alongside the daily CI analytics report."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from publish_data import publish_site, publish_snapshot
from track import gh_json


REPO = "shader-slang/slang"
SYSTEMS = ("linux", "windows", "macos")


def latest_test_run():
    candidates = gh_json([
        "run", "list", "-R", REPO, "--workflow", "ci.yml", "--event", "merge_group",
        "--status", "success", "--limit", "20", "--json", "databaseId",
    ])
    for candidate in candidates:
        run = gh_json([
            "run", "view", str(candidate["databaseId"]), "-R", REPO, "--json",
            "databaseId,attempt,createdAt,status,conclusion,jobs",
        ])
        jobs = [job for job in run["jobs"] if job["name"].endswith(" / test-slang")]
        all_systems = all(any(job["name"].startswith(f"test-{system}-") for job in jobs)
                          for system in SYSTEMS)
        if (run["status"] == "completed" and run["conclusion"] == "success"
                and all_systems
                and all(job["conclusion"] == "success" for job in jobs)):
            return run
    raise RuntimeError("No recent successful merge-queue CI run with slang-test results on all three OSes")


def collect(source, work, previous, run):
    out = work / "collection"
    out.mkdir()
    old_history = previous / "data/history.csv"
    if old_history.exists():
        shutil.copyfile(old_history, out / "history.csv")
    run_id = str(run["databaseId"])
    subprocess.run([
        sys.executable, str(Path(__file__).with_name("track.py")), "--source", str(source),
        "--run", run_id, "--out", str(out),
        *(arg for job in run["jobs"] if job["name"].endswith(" / test-slang")
          for arg in ("--expected-test-job", job["name"])),
    ], check=True)
    record = out / "history/runs" / f"{run_id}-{run['attempt']}.json"
    if not record.is_file():
        raise RuntimeError("The selected attempt changed before its history could be collected")
    return out


def refresh(source, destination):
    run = latest_test_run()
    summary = destination / "data/summary.json"
    published = json.loads(summary.read_bytes()) if summary.exists() else None
    same_run = published and str(run["databaseId"]) == str(published["run_id"])
    same_or_older = published and (run["createdAt"] < published["run_created"] or (
        same_run and run["attempt"] <= published.get("attempt", 1)))

    with tempfile.TemporaryDirectory(prefix=".slang-tests-ci-", dir=destination.parent) as tmp:
        work = Path(tmp)
        staged = work / "site"
        if destination.exists():
            shutil.copytree(destination, staged)
        if same_or_older:
            publish_site(staged)
            print("The published test snapshot already contains this CI run or a newer one.")
        else:
            publish_snapshot(collect(source, work, destination, run), staged)

        # Stage a complete site before handing its files to the analytics commit.
        backup = work / "previous"
        if destination.exists():
            destination.rename(backup)
        try:
            staged.rename(destination)
        except OSError:
            if backup.exists():
                backup.rename(destination)
            raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="Local Slang checkout")
    parser.add_argument("--destination", type=Path, required=True, help="Tracker directory in the analytics checkout")
    args = parser.parse_args()
    refresh(args.source.resolve(), args.destination.resolve())


if __name__ == "__main__":
    main()
