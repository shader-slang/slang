# Review policy

`check-review-policy.yml` comments on each pull request, saying whether the pull
request could merge without a human review, and why not when it could not.
`.github/scripts/review-policy.js` implements the rules.

The workflow only reports. It does not approve a pull request, and it is not a
required check, so it changes nothing about how a pull request merges. We run it
this way first to see how the rules decide on real pull requests before any of
them is enforced.

## Why

Pull requests arrive faster than committers can review them, and a review that
is only a stamp protects nothing. The policy spends review time where it matters:
a committer who knows the code they are changing, and who changes a modest
amount of it, does not need a second pair of eyes, while a newcomer or a change
to unfamiliar code does.

## The rules

A pull request could merge without a review when all four hold.

1. **The author has write access to the repository.** A pull request from anyone
   else, including a bot account, always needs a review.
2. **The author is familiar with every component the pull request modifies.**
   The author is familiar with a component once 20 of their own commits on
   `master` have touched it.
3. **No always-reviewed path is changed.** These are `include/` (the public
   API), `external/` and `.gitmodules` (the pinned dependencies), and the files
   of this policy.
4. **At most 1000 code lines are added.** Tests, docs, comments and blank lines
   do not count, and neither do removed lines.

### Components

A component is a directory: `source/slang/<dir>`, `source/<dir>` and
`tools/<dir>` are components of their own, and every other path belongs to the
component named by its first directory, such as `tests`, `docs` or `.github`.
Files directly in `source/slang` form the component `source/slang`.

A commit counts toward the component its file is in today. The script follows
renames through the history, so work on `source/slang/slang-ir.cpp` from before
the compiler was split into directories counts toward `source/slang/ir`.

Two details keep rule 2 from asking for reviews that add nothing:

- A file the pull request adds needs no familiarity, because it has no earlier
  state to know.
- An author familiar with 8 of the compiler's components (`source/slang/*`,
  `source/core`, `source/compiler-core`) counts as familiar with every component
  except `.github`. Without this, the people who know the compiler best would
  need a review for a small edit to a tool or an example.

A commit that touches more than 150 files, such as a mass rename, earns no
familiarity.

### Whose commits count

The script asks GitHub for the commits of the author's account. GitHub matches
a commit to an account by the e-mail addresses registered on the account, so a
commit made under an address that is no longer registered does not count. Adding
the old address to the account makes GitHub attribute those commits again.

We do not match commits by author name, because the name on a commit is free
text that anyone can set.

## Changing the rules

The thresholds and path lists are the `POLICY` object at the top of
`review-policy.js`. The policy's own files are always-reviewed paths, so a pull
request cannot relax the rules for itself.

## Running it locally

From a checkout of `master` with full history:

```bash
node .github/scripts/review-policy.js --repo shader-slang/slang --pr <number> --dry-run
```

`--dry-run` prints the comment instead of posting it. The unit tests run with
`node .github/scripts/review-policy.test.js`.

## Not done yet

- **Enforcement.** Nothing is approved or blocked. A later change can turn the
  decision into a required status, or into an approval from a GitHub App.
- **Who may review.** When a review is needed, the policy does not yet say who
  is a suitable reviewer.
- **Re-evaluation on review events.** The workflow runs when a pull request is
  opened or updated, not when a review is submitted.
