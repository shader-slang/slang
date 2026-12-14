# Review policy

`check-review-policy.yml` comments on each pull request, saying whether the pull
request could merge without a human review, and why not when it could not.
`.github/scripts/review-policy.js` implements the rules, and
`.github/review-policy/qualified.txt` records who is qualified for which
component.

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
2. **The author is qualified for every component the pull request modifies.**
   `qualified.txt` lists the qualified committers of each component.
3. **No always-reviewed path is changed.** These are `include/` (the public
   API), `external/` and `.gitmodules` (the pinned dependencies), and the files
   of this policy, `qualified.txt` among them. Adding, removing or moving a file
   under one of these paths counts as a change.
4. **At most 1000 code lines are added.** Tests, docs, comments and blank lines
   do not count, and neither do removed lines. A larger change can be split into
   pull requests that each pass CI on their own. A pull request with more files
   than GitHub lists (3000) also needs a review, because the rules cannot be
   applied to a file that is not listed.

### Components

A component is a directory: `source/slang/<dir>`, `source/<dir>` and
`tools/<dir>` are components of their own, and every other path belongs to the
component named by its first directory, such as `tests`, `docs` or `.github`.
Files directly in `source/slang` form the component `source/slang`, and files in
the repository root form `(root)`.

`source/slang/ir-passes` holds too much unrelated code to know as a whole, so
its files are divided into groups by what they do, and each group is a component
of its own:

| Component                                     | Files                                                                                            |
| --------------------------------------------- | ------------------------------------------------------------------------------------------------ |
| `source/slang/ir-passes/autodiff`             | `slang-ir-autodiff*` and the passes that only automatic differentiation uses                     |
| `source/slang/ir-passes/dynamic-dispatch`     | The typeflow and any-value passes, and the binding and checking of existential types             |
| `source/slang/ir-passes/specialization`       | `slang-ir-specialize*`, defunctionalization, and the clean-up of generics                        |
| `source/slang/ir-passes/type-legalization`    | `slang-ir-legalize-types`, buffer element types, and the lowering of optional, tuple, enum types |
| `source/slang/ir-passes/optimization`         | SSA construction, DCE, SCCP, inlining, peephole, CFG simplification and the loop passes          |
| `source/slang/ir-passes/backend-legalization` | The per-target legalization passes, entry-point and varying-parameter handling                   |
| `source/slang/ir-passes/cpu`                  | The passes for host code: COM interfaces, classes and their ownership, `DllImport`/`DllExport`   |
| `source/slang/ir-passes`                      | Every other pass                                                                                 |

The files of each group are listed in `POLICY.groups` in `review-policy.js`. A
new pass belongs to `source/slang/ir-passes` until a group lists it.

Two details keep rule 2 from asking for reviews that add nothing:

- A file the pull request adds needs no qualification, because it has no earlier
  state to know.
- An author qualified for 8 of the compiler's components, with
  `source/slang/semantic-checking` among them, counts as qualified for every
  component except `.github`. The compiler's components are `source/slang` and
  the components below it, without `source/slang/language-server`. Supporting
  code such as `source/core`, the tools and the tests earns no credit toward
  the 8. Semantic checking is required because most of the language's rules live
  there. Without this rule, the people who know the compiler best would need a
  review for a small edit to a tool or an example.

### The qualified list

`qualified.txt` has one `[component]` section per component, followed by the
GitHub logins qualified for it. The check reads the copy on `master`, and a pull
request that changes the file always needs a review, so nobody can add
themselves unseen.

A committer qualifies for a component once 20 of their own commits on `master`
have touched it. `source/slang` and `source/slang/semantic-checking` hold more
than 50,000 lines each, where 20 commits cover too little, so they ask for 50.
Run this from a full clone of `master` to add everyone who has qualified since
the last update, then open a pull request with the result:

```bash
node .github/scripts/review-policy.js --repo shader-slang/slang --update-qualified
```

The update works as follows:

- A commit counts toward the component its file is in today. Renames are
  followed through the history, so work on `source/slang/slang-ir.cpp` from
  before the compiler was split into directories counts toward
  `source/slang/ir`.
- A commit that touches more than 150 files, such as a mass rename, does not
  count.
- Only accounts with write access are listed.
- The commits of an account are the ones GitHub attributes to it, which it does
  by the e-mail addresses registered on the account. We do not match by author
  name, because the name on a commit is free text that anyone can set. A commit
  made under an address that is no longer registered therefore does not count.
- The update only adds lines. The list can be edited by hand, for example to
  list someone whose early commits GitHub no longer attributes to them, and the
  edit stays.

## Changing the rules

The thresholds and path lists are the `POLICY` object at the top of
`review-policy.js`. The policy's own files are always-reviewed paths, so a pull
request cannot relax the rules for itself.

## Running it locally

```bash
node .github/scripts/review-policy.js --repo shader-slang/slang --pr <number> --dry-run
```

`--dry-run` prints the comment instead of posting it. The script reads
`qualified.txt` from the checkout it is in. The unit tests run with
`node .github/scripts/review-policy.test.js`.

## Not done yet

- **Enforcement.** Nothing is approved or blocked. A later change can turn the
  decision into an approval from a GitHub App, or into a required status.
- **Who may review.** When a review is needed, the policy does not yet say who
  is a suitable reviewer. The qualified list is the natural source.
- **Re-evaluation on review events.** The workflow runs when a pull request is
  opened or updated, not when a review is submitted.
- **Scheduled updates.** The qualified list is updated by hand.
