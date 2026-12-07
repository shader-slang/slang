# SPDX-FileCopyrightText: 2026 The Khronos Group, Inc.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Regression checks for the counting boundaries used by the public tracker."""
import io
from pathlib import Path
import tarfile
import unittest
from unittest.mock import patch

import track


class TestResults(unittest.TestCase):
    def test_execution_survives_ignored_followup_and_retry(self):
        text = "\n".join([
            "test-job\tUNKNOWN STEP\t2026-12-04T03:32:00.1234567Z ignored test: 'tests/a.slang.0 (cuda)' ",
            "test-job\tUNKNOWN STEP\t2026-12-04T03:32:00.1234567Z FAILED test: 'tests/a.slang (cuda)' 5ms",
            "test-job\tUNKNOWN STEP\t2026-12-04T03:32:00.1234567Z passed test: 'tests/a.slang (cuda)' 1.2s",
            "test-job\tUNKNOWN STEP\t2026-12-04T03:32:00.1234567Z ignored test: 'tests/a.slang (cuda)' ",
            "passed test: 'tests/a.slang.1 (cuda)' 7us",
            "failed(expected) test: 'tests/b.slang' ",
            "passed test: 'unit-test/example' ",
            "echo passed test: 'tests/fake.slang' ",
        ])
        self.assertEqual(track.parse_results(text), {
            "tests/a.slang (cuda)": "passed", "tests/a.slang.1 (cuda)": "passed",
            "tests/b.slang": "failed(expected)",
        })

    def test_backend_labels_and_subtests(self):
        files = {"tests/a.slang": {}}
        self.assertEqual(track.split_name("tests/a.slang.12 (vk)", files), ("tests/a.slang", "vk"))
        self.assertEqual(track.split_name("tests/a.slang (cpu,dx12)", files), ("tests/a.slang", "cpu,dx12"))
        self.assertEqual(track.split_name("tests/a.slang", files), ("tests/a.slang", "No render API"))
        with self.assertRaises(RuntimeError):
            track.split_name("tests/not-in-inventory.slang", files)

    def test_source_inventory_respects_encodings_and_ignore_file(self):
        buf = io.BytesIO()
        contents = {
            "tools/slang-test/slang-test-main.cpp": b'const char* allowedExtensions[] = {".slang", ".hlsl"};',
            "tests/utf16.slang": "// TEST:SIMPLE: -target hlsl\n".encode("utf-16"),
            "tests/disabled.slang": b"///DISABLE_TEST:SIMPLE:\n",
            "tests/ignored.slang": b"//TEST:SIMPLE:\n//TEST_IGNORE_FILE:\n",
            "tests/ignored-bare.hlsl": b"//TEST:SIMPLE:\r\n/// TEST_IGNORE_FILE\r\n",
            "tests/ignored-eof.hlsl": b"//TEST:SIMPLE:\n//TEST_IGNORE_FILE",
            "tests/similar-marker.hlsl": b"//TEST:SIMPLE:\n//TEST_IGNORE_FILE_OTHER:\n",
            "tests/multi.hlsl": b"//TEST:SIMPLE:\n//DIAGNOSTIC_TEST:SIMPLE:\n//DISABLE_TEST:SIMPLE:\n",
            "tests/helper.txt": b"//TEST:SIMPLE:\n",
        }
        with tarfile.open(fileobj=buf, mode="w") as archive:
            for name, value in contents.items():
                info = tarfile.TarInfo(name)
                info.size = len(value)
                archive.addfile(info, io.BytesIO(value))
        with patch.object(track, "command", return_value=buf.getvalue()):
            rows = track.inventory(Path("."), "revision")
        self.assertTrue(rows["tests/utf16.slang"]["eligible"])
        self.assertFalse(rows["tests/ignored.slang"]["eligible"])
        self.assertFalse(rows["tests/ignored-bare.hlsl"]["eligible"])
        self.assertFalse(rows["tests/ignored-eof.hlsl"]["eligible"])
        self.assertTrue(rows["tests/similar-marker.hlsl"]["eligible"])
        self.assertFalse(rows["tests/disabled.slang"]["eligible"])
        self.assertNotIn("tests/helper.txt", rows)
        self.assertEqual(rows["tests/multi.hlsl"]["active_directives"], 2)
        self.assertEqual(rows["tests/multi.hlsl"]["disabled_directives"], 1)


if __name__ == "__main__":
    unittest.main()
