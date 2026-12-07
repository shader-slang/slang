# slang-test CI analytics

The [daily CI analytics workflow](../../../../.github/workflows/ci-analytics.yml)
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
index.json and execution.csv. The two charts for each metric show monthly
replay samples and original CI runs from the last 30 UTC days. The source PR
contains the collector and static page assets. On first publication, the
workflow imports the initial snapshots from a pinned seed commit in the
analytics repository. The `slang-tests-ci-seed-v1` tag retains that commit.

Use --kind replay --sample-date YYYY-MM-DD on an older Slang snapshot. Pass
one --expected-test-job per job in the historical matrix to archive a replay
when all specified slang-test jobs pass. Replay records preserve the workflow
run, the tested commit, and the sample date.

## Counting

The collector reads results for tests under tests/ from the standard jobs
ending in / test-slang. Passed, failed, and expected-failure results count
as execution. Ignored results contribute to the denominator. The collector
deduplicates case names across jobs and uses the render API or execution-path
labels reported by the runner. The resulting percentages measure case
execution across the observed cases.
