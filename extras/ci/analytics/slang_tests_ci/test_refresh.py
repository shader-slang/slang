# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Check that the daily tracker skips runs without the standard test matrix."""

import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import refresh
from job_names import standard_test_job_id
from history import regenerate, store


def make_test_job(system, conclusion="success"):
    return {"name": f"test-{system}-release / test-slang", "conclusion": conclusion}


class TestJobNames(unittest.TestCase):
    def test_recognizes_standard_test_jobs_in_both_name_forms(self):
        blank = "\u200b"
        names = {
            f"linux-debug-gcc-x86_64 / {blank} / test-t4": "test-linux-debug-gcc-x86_64-t4",
            f"macos-release-clang-aarch64 / {blank} / test-metal": "test-macos-release-clang-aarch64-metal",
            f"windows-release-cl-aarch64 / {blank} / test-nogpu": "test-windows-release-cl-aarch64-nogpu",
            f"linux-release-gcc-x86_64 / {blank} / test-sm80plus": "test-linux-release-gcc-x86_64-sm80plus",
            "test-windows-release-cl-x86_64-cpu / test-slang": "test-windows-release-cl-x86_64-cpu",
            f"linux-debug-gcc-x86_64 / {blank} / test-rhi": None,
            "test-windows-release-cl-x86_64-rhi / test-slang-rhi": None,
            f"linux-debug-gcc-x86_64 / {blank} / build": None,
            "linux-debug-gcc-x86_64 / test-t4": None,
            "build-linux-debug-gcc-x86_64 / build": None,
            f"windows-release-cl-x86_64 / {blank} / Test (Compile Regression)": None,
            "test-falcor / Test (Falcor)": None,
            "filter": None,
        }
        for name, expected in names.items():
            self.assertEqual(standard_test_job_id(name), expected, name)


class TestSelection(unittest.TestCase):
    def test_selects_first_successful_run_with_standard_tests_on_all_oses(self):
        complete = {
            "databaseId": 2, "status": "completed", "conclusion": "success",
            "jobs": [make_test_job(system) for system in refresh.SYSTEMS],
        }
        unrelated = {"name": "build-windows / build-windows-release-cl-x86_64", "conclusion": "success"}
        missing_os = {**complete, "jobs": complete["jobs"][:2] + [unrelated]}
        failed_test = {**complete, "jobs": [*complete["jobs"], make_test_job("windows", "failure")]}
        with patch.object(refresh, "gh_json", side_effect=[
            [{"databaseId": 4}, {"databaseId": 3}, {"databaseId": 2}],
            missing_os, failed_test, complete,
        ]) as api:
            self.assertEqual(refresh.latest_test_run(), complete)
        self.assertIn("merge_group", api.call_args_list[0].args[0])


class TestSeed(unittest.TestCase):
    def test_seed_restores_missing_index_and_preserves_a_newer_snapshot(self):
        replay = {
            "schema_version": 1, "run_id": "1", "attempt": 1, "kind": "replay",
            "sample_date": "2026-09-08", "event": "workflow_dispatch", "conclusion": "success",
            "run_created": "2026-12-01T10:00:00Z", "run_url": "https://github.com/slang/actions/runs/1",
            "tested_revision": "a" * 40, "tested_commit_date": "2026-09-08T05:30:00Z",
            "active_files": 2, "active_directives": 2,
            "matrix": [{"os": "ALL", "backend": "ALL", "executed_cases": 2,
                        "observed_case_universe": 2, "case_coverage_pct": 100}],
        }
        original = {**replay, "run_id": "2", "kind": "original", "run_created": "2026-12-02T10:00:00Z"}
        original.pop("sample_date")
        with tempfile.TemporaryDirectory() as name:
            root = Path(name)
            seed = root / "seed"
            destination = root / "tracker"
            store(seed / "history", replay)
            regenerate(seed / "history")
            store(destination / "data/history", original)
            dashboard = destination / "data/dashboard.json"
            dashboard.write_text('{"snapshot":"newer"}', encoding="utf-8")

            refresh.restore_seed(seed, destination)

            self.assertEqual(json.loads(dashboard.read_bytes()), {"snapshot": "newer"})
            index = destination / "data/history/index.json"
            self.assertEqual(json.loads(index.read_bytes())["runs"], [replay, original])
            refresh.restore_seed(root / "absent-seed", destination)
            self.assertEqual(json.loads(index.read_bytes())["runs"], [replay, original])


if __name__ == "__main__":
    unittest.main()
