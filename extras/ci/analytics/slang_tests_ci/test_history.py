# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Check the replay history's immutable measurement contract."""

import json
from pathlib import Path
import tempfile
import unittest

from history import store


class TestReplayHistory(unittest.TestCase):
    def test_reimport_keeps_the_first_replay_status(self):
        queued = {
            "schema_version": 1, "kind": "replay", "run_id": "42", "attempt": 1,
            "conclusion": "", "workflow_status_at_capture": "queued",
            "matrix": [{"executed_cases": 100}],
        }
        completed = {key: value for key, value in queued.items() if key != "workflow_status_at_capture"}
        completed["conclusion"] = "failure"
        with tempfile.TemporaryDirectory() as name:
            archive = Path(name)
            store(archive, queued)
            store(archive, completed)
            self.assertEqual(json.loads((archive / "runs/42-1.json").read_bytes()), queued)
            with self.assertRaisesRegex(ValueError, "different data"):
                store(archive, {**completed, "matrix": [{"executed_cases": 99}]})


if __name__ == "__main__":
    unittest.main()
