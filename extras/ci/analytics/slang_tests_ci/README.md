# slang-test CI analytics

The [daily CI analytics workflow](../../../../.github/workflows/nightly-ci-analytics.yml)
collects per-case slang-test results from the latest successful merge-queue
run with test jobs on Linux, Windows, and macOS. The workflow uses its own
GITHUB_TOKEN to read Slang runs and the existing CI_ANALYTICS_PAT checkout
to publish the tracker in shader-slang/slang-ci-analytics under slang-tests-ci/.
The shared analytics workflow serializes publication with the CI health job.

Run the collector, publisher, and tests from the compiler repo:

```sh
python3 extras/ci/analytics/slang_tests_ci/track.py --source . --run RUN_ID --out /tmp/slang-test
python3 extras/ci/analytics/slang_tests_ci/publish_data.py /tmp/slang-test /path/to/analytics/slang-tests-ci
python3 -m unittest discover -s extras/ci/analytics/slang_tests_ci
```

The collector requires Python 3.10+, Git, and an authenticated GitHub CLI. It
uses the commit recorded in the job logs when reading the source inventory.
Job logs and raw per-job result files stay in the local collection directory.
The publisher copies the current static tracker and its public snapshot files.

## History

The archive in slang-tests-ci/data/history/runs/ stores one JSON file per
run ID and attempt. The publisher preserves existing records and rebuilds
index.json and execution.csv. Each full-history chart uses one point per
Monday–Sunday UTC week, based on the latest original CI run or the latest
replay when that week has no original CI run. The last-30-days charts show
every original CI run from that period, and the run table lists the full
archive. The workflow imports the initial snapshots from a pinned seed
commit in the analytics repository when the published archive is missing.
The `slang-tests-ci-seed-v1` tag retains that commit.

To backfill an older snapshot, run its CI and collect the results with
`track.py --kind replay --sample-date YYYY-MM-DD`. Pass one
`--expected-test-job` per job in the historical matrix. The collector saves
the replay when all specified slang-test jobs pass and records the workflow
run, the tested commit, and the sample date.

From the compiler repo, import the collected history into an analytics repo
checkout that has the published tracker:

```sh
python3 extras/ci/analytics/slang_tests_ci/history.py /tmp/slang-test/history /path/to/analytics/slang-tests-ci/data/history
```

Commit the new run records and regenerated index and CSV, then publish the
commit to `main` in the analytics repo.
The full-history charts use the sample date to place a replay in its week.

## Counting

The collector reads results for tests under tests/ from the standard
slang-test jobs of ci.yml (the "test-<tier>" jobs of a configuration, not the RHI jobs). Passed, failed, and expected-failure results count
as execution. Ignored results contribute to the denominator. The collector
deduplicates case names across jobs and uses the render API or execution-path
labels reported by the runner. The resulting percentages measure case
execution across the observed cases.
