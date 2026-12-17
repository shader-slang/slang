# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Refresh the test tracker alongside the daily CI analytics report."""

import argparse
from contextlib import contextmanager
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from history import import_records, regenerate
from job_names import standard_test_job_id
from publish_data import publish_site, publish_snapshot
from track import gh_json


REPO = "shader-slang/slang"
SYSTEMS = ("linux", "windows", "macos")


def latest_test_run():
    """Return GitHub's metadata for the newest eligible run among the 20 latest successes.

    Require a completed merge-queue workflow, passing standard slang-test jobs,
    and at least one of those jobs on each of Linux, Windows, and macOS.
    Raise RuntimeError if none qualifies.
    """
    candidates = gh_json([
        "run", "list", "-R", REPO, "--workflow", "ci.yml", "--event", "merge_group",
        "--status", "success", "--limit", "20", "--json", "databaseId",
    ])
    for candidate in candidates:
        run = gh_json([
            "run", "view", str(candidate["databaseId"]), "-R", REPO, "--json",
            "databaseId,attempt,createdAt,status,conclusion,jobs",
        ])
        jobs = [job for job in run["jobs"] if standard_test_job_id(job["name"])]
        all_systems = all(any(standard_test_job_id(job["name"]).startswith(f"test-{system}-") for job in jobs)
                          for system in SYSTEMS)
        if (run["status"] == "completed" and run["conclusion"] == "success"
                and all_systems
                and all(job["conclusion"] == "success" for job in jobs)):
            return run
    raise RuntimeError("No recent successful merge-queue CI run with slang-test results on all three OSes")


def collect(source, work, previous, run):
    """Collect the selected GitHub run using the local Slang checkout at source.

    Create and return work/collection, seeding its legacy history CSV from
    previous when available. Require a record for the exact run attempt so a
    rerun during collection cannot silently replace the selected attempt.
    """
    out = work / "collection"
    out.mkdir()
    old_history = previous / "data/history.csv"
    if old_history.exists():
        shutil.copyfile(old_history, out / "history.csv")
    run_id = str(run["databaseId"])
    subprocess.run([
        sys.executable, str(Path(__file__).with_name("track.py")), "--source", str(source),
        "--run", run_id, "--out", str(out),
        *(arg for job in run["jobs"] if standard_test_job_id(job["name"])
          for arg in ("--expected-test-job", job["name"])),
    ], check=True)
    record = out / "history/runs" / f"{run_id}-{run['attempt']}.json"
    if not record.is_file():
        raise RuntimeError("The selected attempt changed before its history could be collected")
    return out


@contextmanager
def stage_site(destination):
    """Stage changes beside destination and replace it only after the staging block succeeds."""
    with tempfile.TemporaryDirectory(prefix=".slang-tests-ci-", dir=destination.parent) as tmp:
        work = Path(tmp)
        staged = work / "site"
        if destination.exists():
            shutil.copytree(destination, staged)
        yield work, staged
        backup = work / "previous"
        if destination.exists():
            destination.rename(backup)
        try:
            staged.rename(destination)
        except OSError:
            if backup.exists():
                backup.rename(destination)
            raise


def restore_seed(seed, destination):
    """Restore missing history, preserving an existing snapshot and its recorded runs."""
    archive = destination / "data/history"
    if (archive / "index.json").is_file():
        return
    if not (seed / "history/index.json").is_file():
        raise RuntimeError(f"The initial slang-test history seed is missing in {seed}")
    with stage_site(destination) as (_, staged):
        if (staged / "data/dashboard.json").is_file():
            staged_archive = staged / "data/history"
            import_records(seed / "history", staged_archive)
            regenerate(staged_archive)
            publish_site(staged)
        else:
            publish_snapshot(seed, staged)


def refresh(source, destination):
    """Refresh the tracker from a Slang checkout under an existing destination parent.

    Update the static site even when the published snapshot is current. Stage
    all writes beside destination and replace it only after staging succeeds.
    """
    run = latest_test_run()
    summary = destination / "data/summary.json"
    published = json.loads(summary.read_bytes()) if summary.exists() else None
    same_run = published and str(run["databaseId"]) == str(published["run_id"])
    same_or_older = published and (run["createdAt"] < published["run_created"] or (
        same_run and run["attempt"] <= published.get("attempt", 1)))
    with stage_site(destination) as (work, staged):
        if same_or_older:
            publish_site(staged)
            print("The published test snapshot already contains this CI run or a newer one.")
        else:
            publish_snapshot(collect(source, work, destination, run), staged)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="Local Slang checkout")
    parser.add_argument("--destination", type=Path, required=True, help="Tracker directory in the analytics checkout")
    parser.add_argument("--seed", type=Path, help="Public snapshot data used when the history index is missing")
    args = parser.parse_args()
    destination = args.destination.resolve()
    if args.seed:
        restore_seed(args.seed.resolve(), destination)
    refresh(args.source.resolve(), destination)


if __name__ == "__main__":
    main()
