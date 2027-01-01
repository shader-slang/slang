"""Test the coverage summary CLI with controlled LLVM reports.

Run the generator in a temporary directory and inspect the dashboard JSON
and GitHub Actions files it produces.
"""

import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


TOOLS = Path(__file__).resolve().parents[2]
SCRIPT = TOOLS / "coverage" / "generate-coverage-summary.py"
FIXTURE = TOOLS / "coverage-html" / "tests" / "fixtures" / "llvm-cov-report-sample.txt"


class CoverageSummaryTests(unittest.TestCase):
    """Check that the CLI reports covered and total counts and rejects bad data before writing."""

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.markdown = self.root / "summary.md"
        self.output = self.root / "output"
        self.summary = self.root / "coverage-summary.json"
        (self.root / "coverage-report.txt").write_bytes(FIXTURE.read_bytes())

    def generate(self, compiler_report):
        """Replace the slangc report and run the CLI in the temporary directory.

        Return a CompletedProcess with captured stdout and stderr, even when
        the CLI exits with a nonzero status.
        """
        (self.root / "coverage-report-slangc.txt").write_text(compiler_report)
        return subprocess.run(
            [sys.executable, SCRIPT, "--platform", "linux", "--arch", "x86_64",
             "--date", "2026-12-28", "--commit", "1b2fae8b0"],
            cwd=self.root, capture_output=True, text=True,
            env=dict(os.environ, GITHUB_STEP_SUMMARY=str(self.markdown),
                     GITHUB_OUTPUT=str(self.output)),
        )

    def test_dashboard_and_step_summary_use_covered_over_total(self):
        result = self.generate("TOTAL 50 4 92.00% 15 4 73.33% 79 20 74.68% 0 0 -\n")
        self.assertEqual(result.returncode, 0, result.stderr)
        summary = json.loads(self.summary.read_text())
        self.assertEqual(summary["platform_detail"], "linux-x86_64")
        for key, covered, total in (
            ("lines", 234, 325), ("regions", 124, 160),
            ("functions", 33, 44), ("branches", 96, 130),
            ("slangc_lines", 59, 79), ("slangc_regions", 46, 50),
            ("slangc_functions", 11, 15), ("slangc_branches", 0, 0),
        ):
            self.assertEqual(summary[key + "_hit"], covered, key)
            self.assertEqual(summary[key + "_found"], total, key)
        self.assertEqual(summary["slangc_branch_coverage"], "-")
        self.assertEqual(self.output.read_text(), "coverage=72.00%\n")
        text = self.markdown.read_text()
        self.assertIn("72.00% (234 / 325)", text)
        self.assertIn("74.68% (59 / 79)", text)
        self.assertNotIn("%%", text)

    def test_rejects_missing_or_impossible_totals_before_publishing(self):
        for report in ("Filename Regions Missed Regions", "TOTAL 1 2 - 3 0 - 4 0 - 5 0 -"):
            with self.subTest(report=report):
                self.assertNotEqual(self.generate(report).returncode, 0)
                self.assertFalse(self.summary.exists())
                self.assertFalse(self.markdown.exists())
