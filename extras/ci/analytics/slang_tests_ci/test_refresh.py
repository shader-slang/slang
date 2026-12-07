# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Check that the daily tracker skips runs without the standard test matrix."""

import unittest
from unittest.mock import patch

import refresh


def make_test_job(system, conclusion="success"):
    return {"name": f"test-{system}-release / test-slang", "conclusion": conclusion}


class TestSelection(unittest.TestCase):
    def test_selects_first_successful_run_with_standard_tests_on_all_oses(self):
        complete = {
            "databaseId": 2, "status": "completed", "conclusion": "success",
            "jobs": [make_test_job(system) for system in refresh.SYSTEMS],
        }
        unrelated = {"name": "build-windows / build", "conclusion": "success"}
        missing_os = {**complete, "jobs": complete["jobs"][:2] + [unrelated]}
        failed_test = {**complete, "jobs": [*complete["jobs"], make_test_job("windows", "failure")]}
        with patch.object(refresh, "gh_json", side_effect=[
            [{"databaseId": 4}, {"databaseId": 3}, {"databaseId": 2}],
            missing_os, failed_test, complete,
        ]) as api:
            self.assertEqual(refresh.latest_test_run(), complete)
        self.assertIn("merge_group", api.call_args_list[0].args[0])


if __name__ == "__main__":
    unittest.main()
