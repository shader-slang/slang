#!/usr/bin/env python3
"""Check a pull-request title and description against the four-section format.

The description becomes the squash commit message, so AGENTS.md ("Commit & Pull
Request Guidelines") asks for four sections (Motivation, Approach, Key choices,
Evidence) of at most three lines each, under 1,500 characters in total, then a
``Fixes #N`` line and one ``AI assistance:`` line, with no Markdown table and no
``<details>`` block. HTML comments, the trailer lines and a final ``<sub>``
disclaimer are not counted.

Usage::

    pr_text_lint.py --title "..." --body-file body.md [--format github] [--enforce]

Prints one line per problem, each ending with the fix. The exit status is 1 only
with ``--enforce`` and a problem found.
"""

from __future__ import annotations

import argparse
import re
import sys

REQUIRED_SECTIONS = ("Motivation", "Approach", "Key choices", "Evidence")
MAX_CHARS, MAX_SECTION_LINES, MAX_TITLE = 1500, 3, 72

HTML_COMMENT_RE = re.compile(r"<!--.*?-->", re.DOTALL)
# Block-level only: a `<details>` quoted in prose does not open a block.
DETAILS_RE = re.compile(r"^[ \t]*<details\b.*?^[ \t]*</details>[ \t]*$", re.DOTALL | re.IGNORECASE | re.MULTILINE)
DETAILS_MARKER = "\x00details\x00"
CODE_SPAN_RE = re.compile(r"`[^`]*`")
HEADING_RE = re.compile(r"^\s{0,3}#{1,6}\s+(?P<label>.+?)\s*#*\s*$")
BOLD_LABEL_RE = re.compile(r"^\s*(\*\*|__)\s*(?P<label>[^*_\n]{1,80}?)\s*[.:]?\s*\1[.:]?(\s|$)")
ISSUE_REF = r"(?:(?:[\w.-]+/[\w.-]+)?#\d+|https://github\.com/[\w.-]+/[\w.-]+/(?:issues|pull)/\d+)"
CLOSING_WORD = r"(?:fix(?:es|ed)?|close[sd]?|resolve[sd]?)"
CLOSING_RE = re.compile(
    rf"^\s*{CLOSING_WORD}\s*:?\s+{ISSUE_REF}(?:\s*(?:,|and)\s*(?:{CLOSING_WORD}\s*:?\s+)?{ISSUE_REF})*\s*\.?\s*$",
    re.IGNORECASE,
)
# The template's unfilled `Fixes #` placeholder.
CLOSING_PLACEHOLDER_RE = re.compile(rf"^\s*{CLOSING_WORD}\s*:?\s*#?\s*$", re.IGNORECASE)
AI_LINE_RE = re.compile(
    r"^\s*(\*\*|__)?\s*AI assistance\s*(\*\*|__)?\s*[:.]\s*(None|Editorial|Substantive)\b", re.IGNORECASE
)
DISCLAIMER_RE = re.compile(r"^\s*<sub>.*</sub>\s*$", re.IGNORECASE)
TABLE_SEP_RE = re.compile(r"^\s*\|?\s*:?-+:?\s*(\|\s*:?-+:?\s*)*\|?\s*$")


def keep_breaks(text: str, fill: str = "") -> str:
    """Return `text` with every character but its line breaks replaced by `fill`."""
    return re.sub(r"[^\n]", fill, text)


def parse(body: str) -> tuple[list[tuple[str, str]], int, bool]:
    """Return the section lines as (shape, text) pairs, the counted characters, and
    whether the description has a ``<details>`` block.

    In the shape of a line its code spans are blanked, so a heading, a table bar or a
    ``<details>`` quoted in code is not structure; the text keeps the code for labels.
    Blanking keeps line breaks, so shape and text stay aligned. The lines after a
    ``<details>`` block are a footer: they count toward the character total but belong
    to no section. Trailer lines (``Fixes #N``, the AI assistance line, a final
    ``<sub>`` disclaimer) are not counted at all.
    """
    text = HTML_COMMENT_RE.sub(lambda m: keep_breaks(m.group(0)), body.replace("\r\n", "\n"))
    shape = CODE_SPAN_RE.sub(lambda m: "`" + keep_breaks(m.group(0)[1:-1], "x") + "`", text)
    shape = DETAILS_RE.sub(lambda m: DETAILS_MARKER + keep_breaks(m.group(0)), shape)
    lines = list(zip(shape.split("\n"), text.split("\n")))
    last = max((i for i, (ln, _) in enumerate(lines) if ln.strip()), default=-1)
    if last >= 0 and DISCLAIMER_RE.match(lines[last][0]):
        del lines[last]
    trailers = (CLOSING_RE, CLOSING_PLACEHOLDER_RE, AI_LINE_RE)
    lines = [(ln, t) for ln, t in lines if not any(r.match(ln) for r in trailers)]
    total = len("\n".join(ln for ln, _ in lines if DETAILS_MARKER not in ln).strip())
    footer = next((i for i, (ln, _) in enumerate(lines) if DETAILS_MARKER in ln), len(lines))
    return lines[:footer], total, footer < len(lines)


def has_table(lines: list[tuple[str, str]]) -> bool:
    """Return whether a table separator row follows a line with a column bar."""
    shape = [ln for ln, _ in lines if ln.strip()]
    return any("|" in prev and "|" in ln and TABLE_SEP_RE.match(ln) for prev, ln in zip(shape, shape[1:]))


def sections_of(lines: list[tuple[str, str]]) -> list[tuple[str, int]]:
    """Return (label, content-line count) for every ``## Heading`` or ``**Label**`` section."""
    sections: list[list] = []
    for ln, text in ((ln, t) for ln, t in lines if ln.strip()):
        m = HEADING_RE.match(ln) or BOLD_LABEL_RE.match(ln)
        if m:
            label = (HEADING_RE.match(text) or BOLD_LABEL_RE.match(text) or m).group("label")
            sections.append([label.strip().rstrip(".:"), 0])
        elif sections:
            sections[-1][1] += 1
    return [(label, n) for label, n in sections]


def check(title: str, body: str) -> list[str]:
    """Return every problem as one sentence that ends with the fix; empty when the text is fine."""
    problems: list[str] = []
    title = title.strip()
    if len(title) > MAX_TITLE:
        problems.append(f"Title is {len(title)} characters, max {MAX_TITLE}: "
                        "shorten it to `component: imperative summary`.")
    if title.endswith("."):
        problems.append("Title ends with a period: drop it, the title is a commit subject.")
    lines, total, has_details = parse(body)
    sections = sections_of(lines)
    present = {label.lower() for label, _ in sections}
    missing = [s for s in REQUIRED_SECTIONS if s.lower() not in present]
    if missing:
        problems.append("Missing section(s) " + ", ".join(f"`## {s}`" for s in missing)
                        + ": use the four headings from .github/PULL_REQUEST_TEMPLATE.md.")
    for label, n in sections:
        if n > MAX_SECTION_LINES:
            problems.append(f"`{label}` has {n} lines, max {MAX_SECTION_LINES}: "
                            "keep the point, move the rest into a PR comment.")
    if has_table(lines):
        problems.append("The description contains a Markdown table: move it into a PR comment or drop it.")
    if total > MAX_CHARS:
        problems.append(f"Description is {total:,} characters, max {MAX_CHARS:,}: "
                        "move the process report into a PR comment.")
    if has_details:
        problems.append("The description contains a <details> block: it still lands in the squash commit. "
                        "Put the process report in a PR comment.")
    if not any(AI_LINE_RE.match(ln) for ln in body.split("\n")):
        problems.append("Missing the AI assistance line: add `AI assistance: None`, `Editorial`, "
                        "or `Substantive: <tool>, verified by <tests or checks>`.")
    return problems


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--title", default="")
    ap.add_argument("--body-file", required=True)
    ap.add_argument("--format", choices=("text", "github"), default="text")
    ap.add_argument("--enforce", action="store_true", help="exit 1 when a problem is found")
    args = ap.parse_args(argv)
    with open(args.body_file, encoding="utf-8") as f:
        problems = check(args.title, f.read())
    level = "error" if args.enforce else "warning"
    for p in problems:
        print(f"::{level}::{p}" if args.format == "github" else p)
    if not problems:
        print("PR text OK" if args.format == "text" else "::notice::PR text follows the four-section format")
    return 1 if problems and args.enforce else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
