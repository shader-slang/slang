# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Store each verified CI run attempt and generate the public history index."""

import csv
import argparse
import io
import json
from pathlib import Path
import tempfile


SCHEMA_VERSION = 1
METRIC_VERSION = 1


def write_atomic(path, text):
    """Replace a UTF-8 file after its complete contents have been written beside it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", newline="", dir=path.parent,
                                     delete=False) as stream:
        temporary = Path(stream.name)
        stream.write(text)
    try:
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)


def capture(summary, run, jobs, commit_date, kind, sample_date=None):
    """Build a history record after checking run metadata, test job completion, and counts."""
    if kind not in {"original", "replay"} or run["attempt"] < 1:
        raise ValueError("Invalid run kind or attempt")
    if str(run["databaseId"]) != summary["run_id"] or run["conclusion"] != summary["conclusion"]:
        raise ValueError("Run metadata does not match the collected snapshot")
    urls = sorted(job["job_url"] for job in jobs)
    completed = {job["url"]: job["completedAt"] for job in run["jobs"]
                 if job["status"] == "completed" and job["conclusion"] == "success" and job["completedAt"]}
    if kind == "original" and (run["status"] != "completed" or run["conclusion"] != "success"):
        raise ValueError("Original history needs a successful workflow")
    if (
            not urls or len(urls) != summary["jobs"] or len(set(urls)) != len(urls)
            or any(job["conclusion"] != "success" for job in jobs)
            or any(url not in completed for url in urls)):
        raise ValueError("History needs a complete matrix of successful slang-test jobs")
    if any(not 0 <= row["executed_cases"] <= row["observed_case_universe"] for row in summary["matrix"]):
        raise ValueError("Invalid execution counts")
    record = dict(schema_version=SCHEMA_VERSION, metric_version=METRIC_VERSION, kind=kind,
                repo=summary["repo"], run_id=summary["run_id"], attempt=run["attempt"],
                run_url=summary["run_url"], event=run["event"], run_created=summary["run_created"],
                test_jobs_finished=max(completed[url] for url in urls), tested_revision=summary["tested_revision"],
                tested_commit_date=commit_date, conclusion=summary["conclusion"], job_urls=urls,
                active_files=summary["active_files"], active_directives=summary["active_directives"],
                matrix=summary["matrix"])
    if kind == "replay":
        record["sample_date"] = sample_date or commit_date[:10]
        if run["status"] != "completed":
            record["workflow_status_at_capture"] = run["status"]
    return record


def store(archive, record):
    """Validate the schema and identity, then keep the first record for each run attempt.

    Replay workflow status may change after capture. Different measurements raise an error.
    """
    if record["schema_version"] != SCHEMA_VERSION:
        raise ValueError("Unsupported history record schema")
    identity = f'{record["run_id"]}-{record["attempt"]}'
    if not all(part.isascii() and part.isdigit() for part in identity.split("-")):
        raise ValueError("Invalid history record identity")
    path = archive / "runs" / f"{identity}.json"
    if path.exists():
        existing = json.loads(path.read_text(encoding="utf-8"))
        if existing["kind"] == record["kind"] == "replay":
            # Unrelated jobs can finish after the replay's test matrix was captured.
            status_fields = {"conclusion", "workflow_status_at_capture"}
            existing = {key: value for key, value in existing.items() if key not in status_fields}
            record = {key: value for key, value in record.items() if key not in status_fields}
        if existing != record:
            raise ValueError(f"Archived run {identity} already exists with different data")
        return
    write_atomic(path, json.dumps(record, indent=2) + "\n")


def import_records(source, destination):
    """Store available records from source. A missing source archive has no records."""
    for path in sorted((source / "runs").glob("*.json")):
        store(destination, json.loads(path.read_text(encoding="utf-8")))


def regenerate(archive):
    """Replace the index and execution CSV from stored records when the archive has data."""
    runs = [json.loads(path.read_text(encoding="utf-8")) for path in (archive / "runs").glob("*.json")]
    runs.sort(key=lambda run: (run["run_created"], run["run_id"], run["attempt"]))
    if not runs:
        return
    write_atomic(archive / "index.json", json.dumps({"schema_version": SCHEMA_VERSION,
                 "runs": runs}, separators=(",", ":")) + "\n")

    rows = [dict(run_id=run["run_id"], attempt=run["attempt"], kind=run["kind"],
                 sample_date=run.get("sample_date", ""),
                 event=run["event"], conclusion=run["conclusion"],
                 workflow_status_at_capture=run.get("workflow_status_at_capture", "completed"),
                 run_created=run["run_created"], run_url=run["run_url"],
                 revision=run["tested_revision"], tested_commit_date=run["tested_commit_date"],
                 base_revision=run.get("base_revision", ""),
                 windows_arm64_toolset=run.get("windows_arm64_toolset", ""),
                 toolset_pin_revision=run.get("toolset_pin_revision", ""),
                 windows_arm64_llvm_revision=run.get("windows_arm64_llvm_revision", ""),
                 active_files=run["active_files"], active_directives=run["active_directives"], **row)
            for run in runs for row in run["matrix"]]
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=list(rows[0]), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    write_atomic(archive / "execution.csv", "\ufeff" + stream.getvalue())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="History directory in collector output")
    parser.add_argument("destination", type=Path, help="Existing public history directory")
    args = parser.parse_args()
    import_records(args.source, args.destination)
    regenerate(args.destination)
