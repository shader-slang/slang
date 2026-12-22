# PR board sync

Slang PRs on the shared **"Slang PR Tracking"** ProjectsV2 board are kept up to
date by a reusable GitHub Actions workflow,
[`pr-board-sync.yml`](pr-board-sync.yml), plus thin **caller** workflows that
declare triggers and pass one org secret. Every `shader-slang` repo can onboard
the same engine; see
[`../pr-board-sync-templates/README.md`](../pr-board-sync-templates/README.md)
for copy-me caller templates.

## What it does

For each open PR the workflow:

1. Adds the PR to the board (idempotent).
2. Classifies and sets **Source** (`Internal` / `Community` / `Bot`) from
   bot-author config and membership in `source_internal_team` (default
   `shader-slang/source-internal`; direct or nested), plus sibling teams whose
   slug starts with that base plus `-` (e.g. `source-internal-slangpy`) when
   their description includes `Scope: [repo1, repo2]` for this repository
   (bare short names or `owner/repo`; matching is by short name). Write
   `Scope: [...]` with no space before the colon; the label is
   case-insensitive and the first `Scope:` wins. Repo write access is **not**
   used for Source.
3. Recomputes **Status** from live PR state (`In Review`, `Revising`, `Snagged`,
   `Approved`, `Done`).
4. Backfills **assignee** and **reviewers** when the PR has no owner yet.
5. Assigns still-unassigned **linked (closing) issues** to the PR owner.
6. Co-assigns the **community author** on Community PRs (best-effort, after the
   owner is set).
7. Unrequests **ignored reviewers** (members of `default_reviewer_team`, plus any
   `ignored_reviewers` logins) on onboarding and when freshly assigning an
   owner — not on every sweep pass for already-assigned PRs.

Repo-scoped writes use the run's `GITHUB_TOKEN`, so assignee changes, review
requests, and comments appear as `github-actions[bot]`. Calling jobs grant
`issues: write` and `pull-requests: write`. The org-level
`SLANG_PR_BOT_TOKEN` PAT remains mandatory for org-team reads and ProjectsV2
writes, which `GITHUB_TOKEN` cannot do, and is a compatibility fallback for
assignment/reviewer writes while existing cross-repo callers adopt the grants.
Comments never fall back to the PAT; see
[below](#the-comment-does-not-leave-a-human-watching-the-pr).

## Architecture

```mermaid
flowchart TB
  subgraph callers [Caller workflows per repo]
    maint[pr-maintenance.yml]
    ci[pr-ci-complete.yml]
    status[pr-commit-status.yml]
    sweep[nightly-pr-sweep.yml]
    forkBridge[pr-review-fork-bridge.yml]
    forkApply[pr-review-fork-apply.yml]
  end

  engine[pr-board-sync.yml reusable]

  maint --> engine
  ci --> engine
  status --> engine
  sweep --> engine
  forkApply --> engine
  forkBridge -->|workflow_run| forkApply

  engine --> board[(Slang PR Tracking board)]
  engine --> repo[Repo writes via GITHUB_TOKEN]
  engine --> org[Org teams + ProjectsV2 via SLANG_PR_BOT_TOKEN]
```

### Callers in `shader-slang/slang`

| Workflow                    | Trigger                                                            | Mode       | Notes                                                  |
| --------------------------- | ------------------------------------------------------------------ | ---------- | ------------------------------------------------------ |
| `pr-maintenance.yml`        | `pull_request_target`, origin `pull_request_review`, `check_suite` | event      | Fork reviews are skipped here and relayed below.       |
| `pr-ci-complete.yml`        | `workflow_run` (gating checks completed)                           | event      | Actions CI does not emit usable `check_suite`.         |
| `pr-commit-status.yml`      | `status` (non-pending)                                             | event      | External statuses (`SlangPy Tests`, `license/cla`, …). |
| `nightly-pr-sweep.yml`      | `schedule`, `workflow_dispatch`                                    | **sweep**  | Reconciles every open PR in the repo.                  |
| `pr-review-fork-bridge.yml` | fork `pull_request_review`                                         | relay only | No secrets; completes to trigger apply.                |
| `pr-review-fork-apply.yml`  | `workflow_run` (bridge completed)                                  | event      | Privileged path for fork reviews.                      |

**Event mode** reconciles the single PR (or PRs for a commit SHA) that triggered
the run. **Sweep mode** lists every open PR in the repo and runs the same per-PR
engine on each — the periodic backstop for missed webhooks, failed runs, post-hoc
issue links, and board drift.

## Board semantics

This file documents the automation that updates the board. Maintainer-facing
semantics for the **Source** and **Status** fields live in
[`../../docs/maintainers/pr-review-board.md`](../../docs/maintainers/pr-review-board.md).

In implementation terms:

- The board's Source value is authoritative once set; automation only backfills
  Source when the board has none.
- Because that written value is never re-derived, an unreadable team roster
  yields no Source at all (`classifyAuthorSource` returns null and the write is
  skipped, as is assignment, which needs Source) rather than a guessed
  `Community`.
- Team reads use bounded exponential backoff before returning: by default each
  org-team listing or roster gets three attempts, delayed by 1 then 2 seconds.
  The settled success or failure is cached in memory for the rest of that
  workflow run, so a sweep enumerates each team at most once after retries and
  rebuilds the source-internal family in memory per PR. The next workflow run
  starts with a fresh cache and retries previously failed reads.
- GraphQL calls retry a temporary GitHub error (the generic "Something went
  wrong" error or an HTTP 5xx) up to four attempts, delayed by 5, 10 and 20
  seconds. Other errors are thrown at once.
- In sweep mode, a PR that still fails after the retries is skipped with a
  warning, and the next sweep reconciles it. Five PRs in a row that fail stop
  the sweep and fail the run.
- `computeTarget()` maps observed PR state to Status for event and sweep mode.
- `Done` is terminal: once the board Status is `Done`, later events leave it
  unchanged.

## Assignment and reviewers

`reconcileAssignment()` runs only when the PR has **no assignee yet** (plus
linked-issue sync when already assigned). Skips human drafts (except Bot PRs) and
merge-queued PRs.

| Source              | Assignee             | Auto-requested reviewer                                | Comment                                                                                                                    |
| ------------------- | -------------------- | ------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------- |
| **Internal**        | PR author            | none                                                   | none                                                                                                                       |
| **Community / Bot** | see pick order below | shepherd if they are not the PR author; otherwise none | one-shot automated notice naming the assignee (explicitly: do not reply); may FYI a higher-signal collaborator without `@` |

**Pick order** (Community/Bot assignee / shepherd):

1. Linked-issue assignee who is **source-internal for this repository** (member
   of `source_internal_team`, or of a sibling `source-internal-*` team whose
   `Scope:` includes this repo — the same criteria used for Source Internal).
2. Top **committer-signal** owner from changed files (still gated by the owners
   team: `pr-owners` for Community, `bot-pr-owners` for Bot).
3. Maintainer team member, else `default_reviewer_team` member, else
   `fallback_assignee` (empty by default).

Linked-issue inheritance and committer-signal use different allowlists on
purpose: an Internal person who owns the issue should shepherd the PR even when
they are not on `pr-owners` / `bot-pr-owners`. Auto-request is that shepherd only
when they are not the PR author, not on the ignored-reviewers list, and no real
reviewer is already requested. A collaborator with stronger committer signal than
the auto-requested reviewer (or the top other collaborator when nobody was
auto-requested) may be named in the assignment comment as an optional additional
reviewer for a human to consider, but is never `requestReviewers`'d — so they are
not notified unless someone follows up. The comment is labeled as an automated
notice and asks recipients not to reply.

### The comment does not leave a human watching the PR

GitHub auto-subscribes whoever comments on a thread. The workflow still needs
`SLANG_PR_BOT_TOKEN` for org-team and ProjectsV2 access, but commenting with
that PAT would make its human owner watch every PR the workflow greets. There
is no comment-API flag to skip that subscription.

Repo-scoped writes therefore go through `actionsWrite`, which `fetch`es the
assignee, review-request, and comment endpoints with the run's `GITHUB_TOKEN`.
Their visible actor is `github-actions[bot]`. This is a raw `fetch` rather than
the `github` client because `actions/github-script` provides exactly one
authenticated Octokit and it is bound to the PAT.

Consequences worth knowing:

- Calling jobs grant `permissions: issues: write` for assignee/comment endpoints
  and `pull-requests: write` for review-request endpoints. A called workflow can
  never hold more permission than its caller granted.
- During the cross-repo rollout, a 403 from an assignment or review-request
  write falls back to the PAT, preserving existing behavior. A comment never
  falls back because doing so would recreate the human-watcher bug; it is
  skipped with a warning naming the missing permission.
- For the same reason this workflow deliberately declares **no** `permissions:`
  block of its own. Declaring write permissions here would make GitHub reject
  the run at startup for every caller that had not added the grants, taking down
  its board sync completely. Inheriting keeps the rollout incremental.
- Comments made with `GITHUB_TOKEN` do not trigger further workflow runs, which
  removes any recursion risk from this greeting.

**Community PRs** also co-assign the external author (separate API call, best-effort).

**Ignored reviewers** are the members of `default_reviewer_team`
(`shader-slang/default-reviewer`, whom GitHub auto-requests on new PRs) plus any
explicit `ignored_reviewers` logins. Changing the default reviewer is a team
membership change; no workflow edit is needed. They are unrequested when a new
owner is assigned and on `opened`/`reopened` onboarding, and never count as a
real existing reviewer, so the shepherd is requested instead. Already-assigned
PRs are not re-scanned for ignored reviewers on sweep. Reading the team uses
`SLANG_PR_BOT_TOKEN`; the unrequest itself is made as `github-actions[bot]`.

## Committer signal

Changed files are weighted by path (`source/slang/**` highest, `docs/**` lowest).
For each top file, recent default-branch history attributes LOC to committers
(bots and the PR author are never credited; bot-authored commits fall back to the
last approver of the introducing PR). A cheap total-LOC pass ranks candidates; a
per-file LOC tiebreak runs only when the top two are close.

The ranking/selection logic is inlined in `pr-board-sync.yml` (between
`extract-js:assignment:begin/end` markers); Source classification helpers live
in `extract-js:classify:begin/end`; the GITHUB_TOKEN write/fallback adapter lives
in `extract-js:actions-write:begin/end`. Unit tests extract those blocks at run
time. The call-site wiring in `reconcileAssignment` and
`postAssignmentComment` is verified manually / after merge.

```bash
node .github/scripts/pr-signal.test.js
node .github/scripts/pr-assign.test.js
node .github/scripts/pr-classify.test.js
node .github/scripts/pr-write-identity.test.js
```

## CI rollup

`prInfo()` reads the head commit's check rollup (Actions check runs + external
`StatusContext`). Summarized to `none` / `pending` / `failed` / `passed` /
`action_required`.

Because GitHub does not deliver `check_suite` for Actions-created suites:

- **Actions gating workflows** → `pr-ci-complete.yml` relays `workflow_run`.
- **External commit statuses** → `pr-commit-status.yml` relays `status`.
- **Non-Actions check suites** (if any) → `check_suite` in `pr-maintenance.yml`.

Commit-scoped events serialize on head SHA in the reusable workflow's concurrency
group.

## Fork PRs on public repos

| Event                                | Secret for fork PR? | Path                                                                      |
| ------------------------------------ | ------------------- | ------------------------------------------------------------------------- |
| `pull_request_target`                | yes                 | `pr-maintenance.yml` → direct                                             |
| `pull_request_review`                | **no**              | `pr-review-fork-bridge.yml` → `pr-review-fork-apply.yml` (`workflow_run`) |
| `workflow_run`, `status`, `schedule` | yes                 | respective callers → direct                                               |

When `SLANG_PR_BOT_TOKEN` is unavailable, privileged steps skip cleanly (`HAS_TOKEN`).

## Required secret

**`SLANG_PR_BOT_TOKEN`** (org-level): Projects read+write, Members read; repo
Contents read, Pull requests write, Issues write, Metadata read. The repo write
permissions support the temporary compatibility fallback; org-team and
ProjectsV2 access are why this token remains mandatory.

## Safety

No checkout, no execution of PR code — metadata-only API calls. Safe under
`pull_request_target` and privileged `workflow_run` for fork PRs.
