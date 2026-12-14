# Review policy

`check-review-policy.yml` comments on each pull request, saying whether the pull
request could merge without a human review, and why not when it could not.
`.github/scripts/review-policy.js` implements the rules,
`.github/review-policy/qualified.txt` records who is qualified for which
component, and `update-review-policy.yml` proposes additions to that list every
week and publishes each committer's [progress](#progress) toward it, together
with [how long pull requests wait](#review-times) for an approval.

By default the workflow only reports. It does not approve a pull request, and it
is not a required check, so it changes nothing about how a pull request merges.
We run it this way first to see how the rules decide on real pull requests. The
workflow can also approve the pull requests that need no review; see
[Approving](#approving).

## Why

Pull requests arrive faster than committers can review them, and a review that
is only a stamp protects nothing. The policy spends review time where it matters:
a committer who knows the code they are changing, and who changes a modest
amount of it, does not need a second pair of eyes, while a newcomer or a change
to unfamiliar code does.

## The rules

A pull request could merge without a review when all four hold.

1. **The author is a committer.** The committers are the members of the `dev`
   team of the organization. Write access does not make a committer, because
   every member of the organization has it. A pull request from anyone else,
   including a bot account, always needs a review.
2. **The author is qualified for every component the pull request modifies.**
   `qualified.txt` lists the qualified committers of each component, and
   [Components](#components) describes the generalists, who are qualified
   beyond the list, and the backend emitters, which only they are qualified
   for.
3. **No always-reviewed path is changed.** These are `include/` (the public
   API), `external/` and `.gitmodules` (the pinned dependencies), and the files
   of this policy, `qualified.txt` among them. Adding, removing or moving a file
   under one of these paths counts as a change.
4. **At most 1000 code lines are added.** Tests, docs, comments and blank lines
   do not count, and neither do removed lines. A larger change can be split into
   pull requests that each pass CI on their own. A pull request with more files
   than GitHub lists (3000) also needs a review, because the rules cannot be
   applied to a file that is not listed.

### A review carries over to later commits

When a committer has approved a pull request by another committer, the
approval also covers the commits that the author pushes afterwards. Such a
pull request needs no new review, even where it fails rule 2 or rule 4. The
branch rule of `master` dismisses an approval when new commits are pushed, and
without the carry-over a committer would have to ask for the same review again
after every fix.

Three things stop the carry-over:

- The pull request changes an always-reviewed path. Each push to such a pull
  request needs a reviewer.
- A reviewer requests changes.
- A person dismissed the approval. An approval that a push dismissed still
  stands.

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

One component asks for more than being listed. Only a generalist is qualified
for `source/slang/emission`, the code that emits each target's output. The
emitters are where a wrong result shows, so they are where a symptom gets
patched while its cause sits in an earlier pass. Such a patch is small and
passes its test, and judging it takes knowledge of the passes before it, so a
change to an emitter by anyone but a generalist gets a reviewer. Being listed
for `source/slang/emission` still counts toward the 8 components.

### The qualified list

`qualified.txt` has one `[component]` section per component, followed by the
GitHub logins qualified for it. The check reads the copy on `master`, and a pull
request that changes the file always needs a review, so nobody can add
themselves unseen.

A committer qualifies for a component once 20 of their own commits on `master`
have touched it. `source/slang` and `source/slang/semantic-checking` hold more
than 50,000 lines each, where 20 commits cover too little, so they ask for 50.

`update-review-policy.yml` runs every Monday and opens a pull request that adds
everyone who has qualified since the last update. The workflow does not write
to `master`: its pull request needs a review like every other change to the
list, and its description names each added login. While such a pull request is
open, the workflow opens no other, so the reviewers decide when the list
changes. `gh workflow run update-review-policy.yml` runs the update at once.

The same update can be made by hand from a full clone of `master`. This command
rewrites `qualified.txt` and prints the description of the pull request. With
`--progress <file>` it also writes the data of the [progress](#progress) page:

```bash
node .github/scripts/review-policy.js --repo shader-slang/slang --update-qualified
```

To keep a committer off a component that their commits qualify them for, give
the component the line `!login`. The update then leaves that login out. The
reviewer of an update can make this edit in the pull request itself.

### Progress

<https://shader-slang.org/approval-bot-sandbox/> lists the committers, and how
each of them stands against the requirements of a generalist. Adding
`#<login>` to that address gives the page of one committer, which has the same
parts for everyone:

- **Generalist Status** says whether the committer has earned the status, with
  the requirements and which of them the committer meets.
- **Trusted Components** has the components in which a pull request of the
  committer is eligible for auto-approval, each with the committer's commits
  next to the number the component needs. They are the components that list the
  committer, without `source/slang/emission` for a committer who is not a
  generalist. For a generalist they are all components but `.github`, which
  counts only when it lists the committer.
- **Review Times** has the [review times](#review-times) of the committer's
  pull requests.
- **Components Not Yet Trusted** has the other components, in the same form.

The page of a generalist therefore shows why the account is one, and with which
commits. The comment on a pull request links the page of its author.

The same workflow writes the data of the page every Monday, as the file
`progress.json` on the branch `review-policy-progress` of the repository
`approval-bot-sandbox`. The page that shows the data, `index.html`, is on that
branch too, and GitHub Pages serves the branch. Neither file is in this
repository, so that its history holds nothing that is not part of Slang.

The data is computed from the same history as the update, so a component whose
commits are enough is in the next update.

The update works as follows:

- A commit counts toward the component its file is in today. Renames are
  followed through the history, so work on `source/slang/slang-ir.cpp` from
  before the compiler was split into directories counts toward
  `source/slang/ir`.
- A commit that touches more than 150 files, such as a mass rename, does not
  count.
- Only committers are added. The list can name an account that is not a
  committer, for example one that left the team; rule 1 decides about it.
- The commits of an account are the ones GitHub attributes to it, which it does
  by the e-mail addresses registered on the account. We do not match by author
  name, because the name on a commit is free text that anyone can set. A commit
  made under an address that is no longer registered therefore does not count.
- The update only adds lines. The list can be edited by hand, for example to
  list someone whose early commits GitHub no longer attributes to them, and the
  edit stays.

### Review times

The policy takes reviews away so that the ones that remain come promptly, and
the same page shows whether they do. For the pull requests that committers
merged into `master` in each of the last 52 weeks, it charts:

- The average time from ready for review to the first approval by another
  committer. This is the number we want to see fall. It is an average and not a
  median, so that a pull request that waited very long shows in it. One week
  has few pull requests, so the line is the average over each week and the 3
  before it, and each week's own average is a dot.
- How many pull requests another committer approved, how many only the policy
  approved, and how many merged without an approval.

The page of one committer has the same charts for the pull requests of that
committer. The first page also compares the authors over the 52 weeks, and
lists the open pull requests of committers that are ready for review and that
nobody has reviewed yet, the longest wait first.

The numbers are defined as follows:

- A pull request is ready from its creation, or from the last time it left the
  draft state before its first review.
- A review counts when a committer other than the author submitted it before
  the merge. An approval that a later push dismissed is still the first
  approval.
- The policy's approval is not a committer's approval. A pull request that
  merged with the policy's approval and no committer's counts as approved by
  the policy only.
- A week starts on Monday at 00:00 UTC, and a pull request belongs to the week
  it merged in. The times are hours on the clock, nights and weekends included.
- The committers are the members of the `dev` team at the time of the update,
  also for the earlier weeks.

The weekly update computes the numbers anew from GitHub's record of the pull
requests, as part of `--progress <file>`. `--approver <login>` names the account
that approves for the policy.

## The GitHub App

The two workflows act as a GitHub App wherever their own token cannot act. The
App's credentials are the secrets `SLANG_REVIEW_POLICY_APP_CLIENT_ID` and
`SLANG_REVIEW_POLICY_APP_PRIVATE_KEY`. They can be secrets of the repository, or
secrets of the organization that this repository may read.

The App is installed on this repository and on `approval-bot-sandbox`, and it
needs three permissions:

- The organization permission "Members: Read-only" lets it read the members of
  the `dev` team, which every run does. The workflow's own token may not read
  the teams of the organization.
- "Pull requests: Read and write" lets it submit the approval, and open the pull
  request of the weekly update. GitHub starts no checks for a pull request that
  a workflow opens with its own token.
- "Contents: Read and write" lets it update the progress file in
  `approval-bot-sandbox`. On this repository the same permission makes GitHub
  treat the App as a reviewer with write access. A rule that requires approvals
  counts only the approvals of such reviewers. Without this permission the pull
  request shows the App's approval and still says that no reviewer with write
  access has approved.

Each step asks for a token that can do only what the step needs, whatever else
the App is allowed to do. The token that approves, for example, can only review
pull requests of this repository, so it cannot push.

## Approving

The workflow approves a pull request that needs no review, or no new review,
when the repository variable `REVIEW_POLICY_APPROVE` is `true`. The approval is
a review by the [App](#the-github-app). It has no text of its own, because the
comment already says why the pull request is approved. The App cannot approve
the pull request of the weekly update, because it opened that pull request
itself.

The comment then says that the pull request is auto-approved based on the review
policy. It does not say that the pull request needs no review: the policy's
approval lets a pull request merge without waiting for a reviewer, and it is no
reason for anyone not to review it.

The approval names the commit that was evaluated. A push to the pull request
makes the workflow evaluate it again, and the branch rule that dismisses stale
approvals removes the approval of the older commit. When a pull request that the
App approved comes to need a review, the workflow dismisses the App's approval.

An approval only gates a merge when the rules of `master` require one. Turning
`REVIEW_POLICY_APPROVE` on while `master` requires no approval changes how a pull
request looks, not whether it can merge.

## When it runs

The workflow runs when a pull request against `master` is opened, reopened,
marked ready for review, or receives new commits. It skips a draft.

It also runs on request for one pull request, in two ways:

- The comment `/review-policy` on the pull request, from someone with write
  access. The result is a new comment below the command.
- In the Actions tab, "Check Review Policy" and "Run workflow" with the number
  of the pull request, or:

  ```bash
  gh workflow run check-review-policy.yml -f pr_number=<number>
  ```

A run on request does the same as an automatic one, the approval included when
it is turned on, and it also evaluates a draft. The rules and the qualified list
describe `master`, so a pull request against another branch is not evaluated,
and the comment says so. The workflow does not run when a review is submitted or
dismissed, so a change request that arrives after the App approved takes effect
at the next push or the next run on request.

## Changing the rules

The thresholds and path lists are the `POLICY` object at the top of
`review-policy.js`. The policy's own files are always-reviewed paths, so a pull
request cannot relax the rules for itself.

## Running it locally

```bash
node .github/scripts/review-policy.js --repo shader-slang/slang --pr <number> --dry-run
```

`--dry-run` prints the comment instead of posting it. The script reads
`qualified.txt` from the checkout it is in, and the members of the `dev` team
with the `gh` login, which a member of the organization can do. The unit tests
run with
`node .github/scripts/review-policy.test.js`.

## Not done yet

- **Enforcement.** The App's approval gates nothing until `master` requires an
  approval, and that requirement is a repository setting, not part of this
  workflow.
- **Who may review.** When a review is needed, the policy does not yet say who
  is a suitable reviewer. The qualified list is the natural source.
- **Re-evaluation on review events.** See [When it runs](#when-it-runs).
