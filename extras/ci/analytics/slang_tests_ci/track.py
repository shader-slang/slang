# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Refresh Slang source inventory and measured GitHub Actions test coverage.

Requires Python 3.10+, git and an authenticated gh CLI. No Python dependencies.
Only reads repository contents; fetching missing commit objects leaves the worktree intact.
"""

import argparse
import concurrent.futures
import csv
import datetime as dt
import io
import json
from pathlib import Path
import re
import subprocess
import tarfile
from collections import Counter, defaultdict

from history import capture as capture_history, store as store_history

RESULT = re.compile(r"(passed|ignored|failed\(expected\)|FAILED) test: '(tests/[^']+)'\s*(?:[0-9.eE+-]+(?:s|ms|us|ns))?\s*")
DIRECTIVE = re.compile(r"^\s*//[/]*\s*(DISABLE_)?(DIAGNOSTIC_TEST|TEST)(?=\s*[:(])", re.M)
# The runner accepts a bare TEST_IGNORE_FILE at the end of a line or file.
IGNORE = re.compile(r"^[ \t]*///*[ \t]*TEST_IGNORE_FILE(?=[:(]|\r?$)", re.M)
ANSI = re.compile(r"\x1b\[[0-9;]*m")
EXECUTED = {"passed", "failed(expected)", "FAILED"}
# The configuration that ci.yml uses as the first part of a job name, for example "linux-debug-gcc-x86_64".
CONFIGURATION = re.compile(r"(?:linux|windows|macos)-(?:debug|release)-[^-]+-(?:x86_64|aarch64)")


def standard_test_job_id(job_name):
    """Return the job id of a standard slang-test job, or None for any other job.

    ci.yml names a job after its configuration and its phase, so a job name is
    "linux-debug-gcc-x86_64 / test-t4" and the job id is
    "test-linux-debug-gcc-x86_64-t4". Earlier runs have the job id in the name:
    "test-linux-debug-gcc-x86_64-t4 / test-slang". Both forms give the job id.
    The slang-rhi jobs ("<configuration> / test-slang-rhi") are not standard slang-test jobs.
    """
    parts = job_name.split(" / ")
    if len(parts) != 2:
        return None
    if parts[1] == "test-slang":
        return parts[0]
    if CONFIGURATION.fullmatch(parts[0]) and parts[1].startswith("test-") and parts[1] != "test-slang-rhi":
        return f"test-{parts[0]}-{parts[1][len('test-'):]}"
    return None


def command(args, cwd=None):
    return subprocess.check_output(args, cwd=cwd)


def gh_json(args):
    return json.loads(command(["gh", *args]))


def ensure_revision(repo, remote, revision):
    """Fetch the tested commit without deepening a shallow CI checkout."""
    exists = subprocess.run(["git", "cat-file", "-e", revision], cwd=repo, capture_output=True)
    if not exists.returncode:
        return
    depth = ["--depth=1"] if command(["git", "rev-parse", "--is-shallow-repository"], repo).strip() == b"true" else []
    command(["git", "fetch", *depth, "--no-tags", "--no-recurse-submodules",
             "--no-write-fetch-head", remote, revision], repo)


def write_csv(path, rows, fields=None):
    """Write CSV using explicit fields or the first row's keys. Empty inputs require fields."""
    rows = list(rows)
    with path.open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields or list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def inventory(repo, revision):
    """Read allowed test files with directives or an ignore marker from the tested tree."""
    archive = command(["git", "archive", revision, "tests", "tools/slang-test/slang-test-main.cpp"], repo)
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        runner = tar.extractfile("tools/slang-test/slang-test-main.cpp").read().decode("utf-8")
        block = re.search(r"allowedExtensions\[\]\s*=\s*\{(.*?)\}", runner, re.S)
        if not block:
            raise RuntimeError("Cannot determine runner file extensions; source format changed")
        extensions = tuple(re.findall(r'"([^\"]+)"', block[1]))
        rows = {}
        for member in tar.getmembers():
            if not member.isfile() or not member.name.startswith("tests/") or not member.name.endswith(extensions):
                continue
            data = tar.extractfile(member).read()
            encoding = "utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
            content = data.decode(encoding, errors="replace")
            directives = DIRECTIVE.findall(content)
            ignored = bool(IGNORE.search(content))
            if not directives and not ignored:
                continue
            active = sum(not disabled for disabled, _ in directives)
            rows[member.name] = dict(path=member.name, active_directives=active,
                                     disabled_directives=len(directives)-active,
                                     ignore_file=ignored, eligible=bool(active and not ignored))
    return rows


def parse_results(text):
    """Use anchored result messages, and canonicalize .0 to the runner's execution key."""
    results = {}
    for line in text.splitlines():
        # gh run view prefixes each line with job, step and an ISO timestamp.
        line = ANSI.sub("", line)
        line = re.sub(r"^.*?\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d\.\d+Z\s*", "", line)
        match = RESULT.fullmatch(line.strip())
        if not match:
            continue
        status, name = match.groups()
        name = name.replace("\\", "/")
        name = re.sub(r"\.0(?=(?: syn)?(?: \(|$))", "", name)
        # Any execution is coverage, including an expected failure. A later ignored
        # occurrence must not erase a preceding executed result (e.g. the T4 pass).
        if status != "ignored" or name not in results:
            results[name] = status
    return results


def split_name(name, files):
    """Resolve a logged name with optional subtest and API labels to an inventoried file.

    An unknown test file raises RuntimeError.
    """
    label = re.search(r" \(([^)]+)\)$", name)
    backend = label[1] if label else "No render API"
    stem = name[:label.start()] if label else name
    # Older runners put a " syn" marker before the API label. Keep it in the
    # case identity, but remove it when mapping the case to its source file.
    stem = re.sub(r"\.\d+$", "", stem.removesuffix(" syn"))
    if stem not in files:
        raise RuntimeError(f"Logged test has no matching source inventory entry: {name}")
    return stem, backend


def percent(n, d):
    return round(100*n/d, 2) if d else None


def checkout_revisions(log):
    """Return all checkout SHAs reported by the job environment or checkout step."""
    # Older container jobs did not print their environment. The actions/checkout
    # step also records the commit using git log -1 --format=%H.
    environment = re.findall(r"\bGITHUB_SHA=([0-9a-f]{40})\b", log)
    checkout = re.findall(
        r'\[command\][^\r\n]*\bgit(?:\.exe)?"? log -1 --format=%H[^\r\n]*\r?\n'
        r'[^\r\n]*?Z[ \t]+([0-9a-f]{40})[ \t]*\r?$',
        ANSI.sub("", log), re.MULTILINE,
    )
    return set(environment + checkout)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="Existing Slang git checkout")
    parser.add_argument("--repo", default="shader-slang/slang")
    parser.add_argument("--run", help="Default: latest successful ci.yml run")
    parser.add_argument("--kind", choices=("original", "replay"), default="original",
                        help="Mark a new CI run against an old commit as a replay")
    parser.add_argument("--sample-date", type=dt.date.fromisoformat,
                        help="Historical date represented by the replay, in YYYY-MM-DD format")
    parser.add_argument("--expected-test-job", action="append", default=[],
                        help="Expected slang-test job name, repeat for each matrix entry")
    parser.add_argument("--out", type=Path, default=Path.cwd() / "output" / "slang-tests-ci")
    args = parser.parse_args()
    if args.sample_date and args.kind != "replay":
        parser.error("--sample-date requires --kind replay")
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    if args.run:
        run_id = args.run
    else:
        runs = gh_json(["run", "list", "-R", args.repo, "--workflow", "ci.yml", "--status", "success", "--limit", "1", "--json", "databaseId"])
        if not runs:
            raise RuntimeError("No successful CI run found")
        run_id = str(runs[0]["databaseId"])
    run = gh_json(["run", "view", run_id, "-R", args.repo, "--json",
                   "databaseId,attempt,jobs,headSha,url,createdAt,status,conclusion,event,headBranch"])
    replay_matrix = args.kind == "replay" and bool(args.expected_test_job)
    if run["status"] != "completed" and not replay_matrix:
        raise RuntimeError("Choose a completed run to avoid reporting partial coverage")
    cache = out / "evidence" / run_id
    if run["attempt"] > 1:
        cache /= f"attempt-{run['attempt']}"
    cache.mkdir(parents=True, exist_ok=True)
    (cache / "run.json").write_text(json.dumps(run, indent=2), encoding="utf-8")
    jobs = [j for j in run["jobs"] if standard_test_job_id(j["name"])]
    if not jobs:
        raise RuntimeError("No standard slang-test jobs found; CI naming may have changed")
    if args.expected_test_job and sorted(j["name"] for j in jobs) != sorted(args.expected_test_job):
        raise RuntimeError("The workflow did not run the expected slang-test matrix")
    if replay_matrix and any(job["status"] != "completed" or job["conclusion"] != "success" for job in jobs):
        raise RuntimeError("The expected slang-test matrix has not all passed")
    archive_run = replay_matrix or run["conclusion"] == "success"
    # Fetch each job directly. Concurrent `gh run view --log` calls can race on
    # the CLI's shared ZIP cache. The raw response stays in the evidence directory.
    api_command = ["gh", "api"]
    if b"--allow-escape-sequences" in command(["gh", "api", "--help"]):
        api_command.append("--allow-escape-sequences")

    def download(job):
        """Read a job log from the run-attempt cache, downloading it on the first read."""
        path = cache / f"{job['databaseId']}.log"
        if not path.exists():
            data = command([*api_command, f"repos/{args.repo}/actions/jobs/{job['databaseId']}/logs"])
            path.write_bytes(data)
        return job, path.read_text(encoding="utf-8-sig", errors="replace")

    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        logs = list(pool.map(download, jobs))
    # PR run.headSha is the PR head, while Actions checks out a generated merge.
    # Read the checkout recorded in the job logs rather than run.headSha.
    revisions = set()
    for job, log in logs:
        found = checkout_revisions(log)
        if len(found) != 1:
            raise RuntimeError(f"Cannot establish unique checkout revision for {job['name']}")
        revisions.update(found)
    if len(revisions) != 1:
        raise RuntimeError(f"CI jobs checked out different revisions: {revisions}")
    revision = revisions.pop()
    ensure_revision(args.source, f"https://github.com/{args.repo}.git", revision)
    files = inventory(args.source, revision)
    eligible = {p for p, row in files.items() if row["eligible"]}
    cases = defaultdict(dict)
    job_rows, observations = [], []
    for job, log in logs:
        name = standard_test_job_id(job["name"])
        dims = re.fullmatch(r"test-(linux|windows|macos)-(debug|release)-[^-]+-(x86_64|aarch64)(?:-(.+))?", name)
        if not dims:
            raise RuntimeError(f"Unrecognized job dimensions: {name}")
        os_name, config, arch, tier = dims.groups()
        results = parse_results(log)
        if not results:
            raise RuntimeError(f"No file test results found in {name}; cannot claim zero coverage")
        for key, status in results.items():
            path, backend = split_name(key, files)
            cases[key][name] = status
            observations.append(dict(test=key, path=path, backend=backend, os=os_name,
                                     config=config, arch=arch, tier=tier or "metal", status=status,
                                     job=name, job_url=job["url"]))
        counts = Counter(results.values())
        job_rows.append(dict(job=name, os=os_name, config=config, arch=arch, tier=tier or "metal",
                             conclusion=job["conclusion"], observed_cases=len(results),
                             executed_cases=sum(v for k,v in counts.items() if k in EXECUTED),
                             ignored_cases=counts["ignored"], job_url=job["url"]))

    # Names are identities supplied by the runner. Do not synthesize hypothetical
    # API variants or multiply directive counts by the number of backends.
    all_names = set(cases)
    backends = sorted({row["backend"] for row in observations})
    backend_names = {b: {r["test"] for r in observations if r["backend"] == b} for b in backends}
    matrices = []
    for os_name in ("linux", "windows", "macos", "ALL"):
        selected = [r for r in observations if os_name == "ALL" or r["os"] == os_name]
        for backend in ["ALL", *backends]:
            group = [r for r in selected if backend == "ALL" or r["backend"] == backend]
            executed = {r["test"] for r in group if r["status"] in EXECUTED}
            denominator = all_names if backend == "ALL" else backend_names[backend]
            matrices.append(dict(os=os_name, backend=backend, executed_cases=len(executed),
                                 observed_case_universe=len(denominator),
                                 case_coverage_pct=percent(len(executed), len(denominator))))
    executed_files = {r["path"] for r in observations if r["status"] in EXECUTED}
    file_rows = []
    observations_by_file = defaultdict(list)
    for observation in observations:
        observations_by_file[observation["path"]].append(observation)
    for path, row in sorted(files.items()):
        obs = observations_by_file[path]
        file_rows.append(dict(**row, executed_anywhere=path in executed_files,
                              executed_os=";".join(sorted({r["os"] for r in obs if r["status"] in EXECUTED})),
                              executed_backends=";".join(sorted({r["backend"] for r in obs if r["status"] in EXECUTED})),
                              observed_cases=len({r["test"] for r in obs})))
    summary = dict(repo=args.repo, run_id=run_id, attempt=run["attempt"], run_url=run["url"], run_created=run["createdAt"],
                   conclusion=run["conclusion"], tested_revision=revision, pr_head_revision=run["headSha"],
                   inventory_files=len(files), active_files=len(eligible),
                   active_directives=sum(r["active_directives"] for r in files.values() if not r["ignore_file"]),
                   disabled_directives=sum(r["disabled_directives"] for r in files.values()),
                   disabled_or_ignored_files=len(files)-len(eligible),
                   observed_unique_cases=len(all_names), jobs=len(jobs), matrix=matrices,
                   generated_utc=dt.datetime.now(dt.timezone.utc).isoformat())
    (out / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    write_csv(out / "coverage.csv", matrices)
    write_csv(out / "jobs.csv", job_rows)
    if archive_run and all(row["conclusion"] == "success" for row in job_rows):
        commit_date = command(["git", "show", "-s", "--format=%cI", revision], args.source).decode().strip()
        sample_date = args.sample_date.isoformat() if args.sample_date else None
        record = capture_history(summary, run, job_rows, commit_date, args.kind, sample_date)
        store_history(out / "history", record)
    write_csv(out / "files.csv", file_rows)
    write_csv(out / "results.csv", sorted(observations, key=lambda r:(r["job"],r["test"])))
    gaps = [r for r in file_rows if r["eligible"] and not r["executed_anywhere"]]
    write_csv(out / "uncovered-files.csv", gaps, list(file_rows[0]))
    history_path = out / "history.csv"
    total = next(r for r in matrices if r["os"] == "ALL" and r["backend"] == "ALL")
    snapshot = dict(run_id=run_id, run_created=run["createdAt"], revision=revision,
                    active_files=summary["active_files"], active_directives=summary["active_directives"],
                    observed_cases=len(all_names), executed_cases=total["executed_cases"],
                    case_coverage_pct=total["case_coverage_pct"])
    history = [snapshot]
    if history_path.exists():
        with history_path.open(encoding="utf-8-sig", newline="") as stream:
            history.extend({key: row.get(key, "") for key in snapshot} for row in csv.DictReader(stream)
                           if row["run_id"] != run_id)
    history.sort(key=lambda row: row["run_created"])
    write_csv(history_path, history)
    dashboard_files = []
    for row in file_rows:
        observations_for_file = observations_by_file[row["path"]]
        dashboard_files.append(dict(**row, execution=sorted({
            r["os"] + "/" + r["backend"] for r in observations_for_file if r["status"] in EXECUTED
        })))
    for row in job_rows:
        job_observations = [r for r in observations if r["job"] == row["job"]]
        row["backend_counts"] = {
            backend: {"observed": sum(r["backend"] == backend for r in job_observations),
                      "executed": sum(r["backend"] == backend and r["status"] in EXECUTED for r in job_observations)}
            for backend in backends
        }
    case_rows = []
    job_indices = {row["job"]: index for index, row in enumerate(job_rows)}
    for name in sorted(cases):
        path, backend = split_name(name, files)
        job_status = cases[name]
        row = dict(name=name, path=path, backend=backend)
        for os_name in ("linux", "windows", "macos"):
            states = [status for job, status in job_status.items() if job.startswith("test-" + os_name + "-")]
            row[os_name] = "executed" if any(s in EXECUTED for s in states) else "ignored" if states else "not reported"
        row["jobs"] = [[job_indices[job], status] for job, status in sorted(job_status.items())]
        case_rows.append(row)
    write_csv(out / "cases.csv", (dict(**{k:v for k,v in r.items() if k != "jobs"}, jobs=";".join(job_rows[i]["job"] + ":" + status for i, status in r["jobs"])) for r in case_rows))
    (out / "dashboard.json").write_text(json.dumps(dict(summary=summary, jobs=job_rows,
        files=dashboard_files, cases=case_rows, history=history), separators=(",", ":")), encoding="utf-8")
    report = ["# Slang test coverage tracker", "", f"Run: [{run_id}]({run['url']}) · {run['createdAt']} · {run['conclusion']}",
              f"Tested merge commit: `{revision}`. PR head: `{run['headSha']}`.", "",
              f"**{len(eligible):,} active test files**, **{summary['active_directives']:,} active directives**, "
              f"**{len(all_names):,} distinct expanded cases observed** across {len(jobs)} standard CI test jobs.",
              f"Another {summary['disabled_or_ignored_files']:,} files have only disabled directives or TEST_IGNORE_FILE; "
              f"{summary['disabled_directives']:,} disabled directives in the inventory.", "",
              "## Test execution by operating system", "", "| OS | Executed cases / reported cases | Case coverage |",
              "|---|---:|---:|"]
    for r in matrices:
        if r["backend"] == "ALL":
            report.append(f"| {r['os']} | {r['executed_cases']:,} / {r['observed_case_universe']:,} | {r['case_coverage_pct']}% |")
    report += ["", "## Render API execution coverage", "", "Cell = distinct executed cases / cases with that render API or path observed anywhere in this run (percentage).",
               "", "| Render API / path | Observed cases | Linux | Windows | macOS | Any OS |", "|---|---:|---:|---:|---:|---:|"]
    for backend in backends:
        row = [backend, f"{len(backend_names[backend]):,}"]
        for os_name in ("linux", "windows", "macos", "ALL"):
            r = next(r for r in matrices if r["os"] == os_name and r["backend"] == backend)
            row.append(f"{r['executed_cases']:,} ({r['case_coverage_pct']}%)")
        report.append("| " + " | ".join(row) + " |")
    report += ["", "## Counting rules and limits", "",
               "- Case coverage uses the union of case names actually reported (executed or ignored) across these CI jobs. It is an observed universe, not proof that CI discovered every possible case. Disabled cases can appear as ignored; wholly excluded variants cannot be recovered from logs.",
               "- Executed includes passed, FAILED and failed(expected). Ignored is not executed. This measures execution coverage, not pass rate or code coverage. Retries, GPU tiers, architectures and debug/release are deduplicated by runner case name for coverage; jobs.csv preserves job dimensions.",
               "- The backend column preserves runner render-API / execution-path labels, including vk versus glsl and cpu versus llvm. Unlabelled cases are No render API. Many still generate compiler output such as SPIR-V, HLSL or C++; the result lines do not identify those compiler targets. Multi-API labels remain combined.",
               "- Scope: standard ci.yml slang-test jobs (the test-<tier> jobs, not RHI), including their backend smoke probes and T4 follow-up passes. Unit tests outside tests/, RHI, examples, slangc-test and separate nightly/sanitizer workflows are excluded. A file with an enabled directive may still be filtered by its category or platform.",
               "- Source inventory uses the checkout commit recorded in every job log. A pull request's tested merge commit can differ from its head commit. The count follows the runner's source extensions and directive rules.",
               "", "## Files without recorded execution", "", f"{len(gaps):,} active files have no executed result in the selected run. See uncovered-files.csv for the full list.", ""]
    report += [f"- `{r['path']}`" for r in gaps[:40]]
    if len(gaps) > 40:
        report.append(f"- …and {len(gaps)-40:,} more in uncovered-files.csv.")
    report += ["", "## Refresh", "", "```text", "python extras/ci/analytics/slang_tests_ci/track.py --source /path/to/slang --out /path/to/output", "```", "",
               "Uses the latest successful upstream ci.yml run. Pin with --run RUN_ID; override --repo, --source or --out. Cached job logs live under output/evidence/RUN_ID. Each run updates history.csv once. Requires git, authenticated gh and Python 3.10+.", ""]
    (out / "REPORT.md").write_text("\n".join(report), encoding="utf-8")
    print(json.dumps({k:v for k,v in summary.items() if k != "matrix"}, indent=2))
    print(f"Report: {out / 'REPORT.md'}")


if __name__ == "__main__":
    main()
