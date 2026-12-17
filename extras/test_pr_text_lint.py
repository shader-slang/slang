#!/usr/bin/env python3
"""Tests for extras/pr_text_lint.py. Run: python3 extras/test_pr_text_lint.py"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pr_text_lint import check  # noqa: E402

GOOD = (
    "## Motivation\nThe lexer dropped the last token when a file had no final newline.\n\n"
    "## Approach\nTreat end-of-input as a token boundary in the lexer, not in the parser.\n\n"
    "## Key choices\nNo new token kind; the fix lives where the boundary is decided.\n\n"
    "## Evidence\nAdded tests/lexer/no-final-newline.slang; slang-test passes on CPU.\n\n"
    "Fixes #1\nAI assistance: None\n"
)
TITLE = "lexer: keep the last token without a final newline"


class PrTextLintTest(unittest.TestCase):
    def test_four_short_sections_pass(self):
        self.assertEqual(check(TITLE, GOOD), [])

    def test_bold_labels_count_as_sections(self):
        bold = GOOD.replace("## Motivation\n", "**Motivation:** ").replace("## Approach\n", "**Approach:** ")
        self.assertEqual(check(TITLE, bold), [])

    def test_each_rule_reports_its_problem(self):
        bad = "## Motivation\n" + "\n".join(["line"] * 4) + "\n\n| a | b |\n|---|---|\n| 1 | 2 |\n"
        joined = "\n".join(check("A very " + "long " * 20 + "title.", bad))
        for needle in ("Title is", "ends with a period", "Missing section", "has 7 lines", "table",
                       "AI assistance line"):
            self.assertIn(needle, joined)

    def test_long_description(self):
        long = GOOD.replace("## Evidence\n", "## Evidence\n" + "x" * 1500 + "\n")
        self.assertTrue(any(p.startswith("Description is") for p in check(TITLE, long)))

    def test_a_details_block_is_reported(self):
        folded = GOOD + "\n<details><summary>Process report</summary>\n" + "x" * 50 + "\n</details>\n"
        self.assertTrue(any("<details> block" in p for p in check(TITLE, folded)))

    def test_details_quoted_in_a_code_span_is_not_a_block(self):
        for quoted in ("`<details>`", "`\n<details>`"):
            text = GOOD.replace("No new token kind;", f"Long material goes in {quoted};")
            self.assertEqual(check(TITLE, text), [])

    def test_trailers_and_a_footer_are_not_section_lines(self):
        tail = GOOD.replace("Fixes #1\n", "Fixes #\n") + "\nGenerated with a tool\n<sub>disclaimer</sub>\n"
        self.assertEqual(check(TITLE, tail), [])

    def test_a_label_with_code_is_reported_as_written(self):
        coded = GOOD.replace("## Key choices\n", "## Key choices\n### `Foo::bar` accessors\n" + "a\n" * 4)
        self.assertIn("`Foo::bar` accessors` has 5 lines", "\n".join(check(TITLE, coded)))

    def test_template_hints_in_html_comments_are_not_counted(self):
        hinted = GOOD.replace("## Approach\n", "## Approach\n<!-- where the change sits\nand why -->\n")
        self.assertEqual(check(TITLE, hinted), [])


if __name__ == "__main__":
    unittest.main()
