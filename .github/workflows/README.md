# GitHub Actions workflows

A map of the workflows in this directory, grouped by **when they run** and
**what they do**, so you can find the right file without opening each one.

Each `.yml` is the source of truth for its own behavior. This README records
only the shape of the system: what triggers a workflow, which workflows call
which, and why a group exists. Deliberately omitted are cron minutes, runner
pools, path filters, timeouts, and required-check names — those change often,
and the file (or repo settings) already states them.

## Naming

A workflow file is named `<subsystem>-<what-it-does>.yml`, so `ls` groups
related workflows together and the prefix tells you which section below to look
in. Every prefix currently in use:

| Prefix           | Covers                                                              |
| ---------------- | ------------------------------------------------------------------- |
| `ci-`            | CI infrastructure: reusable build/test blocks, monitors, and tools. |
| `check-`         | A focused PR gate or lint.                                          |
| `pr-`            | The PR board-sync engine and the thin callers that drive it.        |
| `nightly-`       | A scheduled suite too slow or noisy to gate a PR.                   |
| `release-`       | A tagged release build.                                             |
| `regenerate-`    | A slash-command auto-fix that rewrites a generated file.            |
| `cmake-options-` | The non-default CMake option matrix and its builds.                 |
| `claude-`        | Claude-driven review and CI-failure automation.                     |
| `perf-`          | Performance measurement and its published results.                  |
| `container-`     | The CI container images.                                            |
| `scaler-`        | The GCP runner scaler binary and auto-deployment artifact.          |
| `sccache-`       | The shared compiler cache.                                          |
| `issue-`         | Issue-triggered automation.                                         |
| `reuse-`         | REUSE/SPDX license compliance.                                      |
| `slash-command-` | The PR-comment command dispatcher.                                  |

Where a subsystem has an entry point as well as members, the entry point drops
the suffix and is named for the subsystem alone: `ci.yml` is the umbrella the
`ci-*` blocks serve, and likewise `release.yml`, `weekly-cmake-options.yml`, and
`claude.yml`. Name a new workflow for the subsystem it belongs to rather than
adding a prefix of one.

## How the pieces fit

Most workflows are thin: a **caller** declares the trigger, and a **reusable**
workflow (`workflow_call`) holds the actual build/test logic, so one edit
changes every caller at once.

```mermaid
flowchart LR
  ci["ci.yml"] --> build & test & suites & san
  sccache["sccache-populate.yml"] --> build
  ncov["nightly-slang-coverage-test.yml"] --> cov
  nsan["nightly-slang-sanitizer-test.yml"] --> san
  copts["weekly-cmake-options.yml"] --> coptbuild

  build["ci-slang-build.yml<br>ci-slang-build-container.yml"]
  test["ci-slang-test.yml / -container<br>ci-rhi-test.yml / -container"]
  suites["ci-falcor-test.yml<br>ci-falcor-perf-test.yml<br>ci-slang-regression-test.yml<br>ci-mdl-benchmark-test.yml<br>ci-materialx-regression-test.yml"]
  san["ci-slang-sanitizer.yml"]
  cov["ci-slang-coverage-test.yml"]
  coptbuild["weekly-cmake-options-build.yml / -container"]
```

The other structural pattern is a **relay**: an event that cannot do the work
itself hands off to a second workflow that can. Either the first event lacks
permissions (a fork's code must never hold a write token), or the needed event
is not delivered at all, so a `workflow_run` on a completed workflow stands in
for it.

```mermaid
flowchart LR
  subgraph board["PR board sync"]
    ev["PR / review / status events"] --> callers
    fork["fork PR review"] --> bridge["pr-review-fork-bridge.yml"]
    bridge -->|workflow_run| apply["pr-review-fork-apply.yml"]
    cidone["gating workflow finished"] --> callers
    apply --> callers
    callers["pr-maintenance.yml<br>pr-ci-complete.yml<br>pr-commit-status.yml<br>nightly-pr-sweep.yml"] --> engine["pr-board-sync.yml"]
  end

  subgraph cmd["Slash commands"]
    comment["/format · /regenerate-toc<br>/regenerate-cmdline-ref"] --> disp["slash-command-dispatch.yml"]
    disp -->|repository_dispatch| regen["regenerate-*.yml"]
  end

  subgraph after["After CI"]
    cirun["ci.yml"] -->|workflow_run| post["check-ir-version.yml<br>ci-retry-yielded-bot.yml"]
    perfnight["nightly-mdl-perf-test.yml"] -->|workflow_run| bisect["claude-perf-bisect.yml"]
  end
```

## Trigger vocabulary

| Trigger               | Meaning                                                                                                                                                                                           |
| --------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `pull_request`        | Runs on an open PR, against a preview merge into the base branch.                                                                                                                                 |
| `merge_group`         | Re-runs in the merge queue, against the queue's tentative merge commit.                                                                                                                           |
| `pull_request_target` | PR events, run in the base repo's privileged context with secrets.                                                                                                                                |
| `workflow_call`       | Reusable: invoked by another workflow, never triggered on its own.                                                                                                                                |
| `workflow_run`        | Runs after a named workflow completes, in the base repo's privileged context. Checking out and running PR code here would expose secrets and write access, so these workflows stay metadata-only. |
| `repository_dispatch` | Triggered by a slash command relayed from a PR comment.                                                                                                                                           |
| `schedule`            | Cron-driven.                                                                                                                                                                                      |
| `workflow_dispatch`   | Run manually from the Actions tab.                                                                                                                                                                |

`claude-perf-bisect.yml` is the one `workflow_run` workflow that builds code: it
builds merged master commits after a scheduled nightly, never PR code.

## 1. PR gates

`ci.yml` is the build/test umbrella; it fans out into the reusable workflows
above and collapses the result into one aggregate job. The `check-*` workflows
are cheap, focused gates that run independently of it. Most are path-filtered so
they stay off PRs they cannot apply to.

**Per-PR versus merge queue.** A change is validated at two different commits.
`pull_request` tests your branch previewed against the base branch as it looked
then; `merge_group` re-tests after approval against the queue's tentative merge
commit — your change stacked on everything ahead of it in the queue — which is
what catches a conflict between two independently-green PRs.

**Running is not gating.** Only _required status checks_ block a merge, and the
required list is branch-protection configuration in repo settings, not something
this directory declares. A workflow with a `merge_group` trigger that is not
required will still run on a queue entry, but a failure there does not stop the
merge, and the run is left on the temporary `gh-readonly-queue/...` branch that
is deleted right after — so check the workflow's own run list, not the PR.

| Workflow                          | Per-PR | Merge queue | Purpose                                                                                               |
| --------------------------------- | ------ | ----------- | ----------------------------------------------------------------------------------------------------- |
| `ci.yml`                          | yes    | yes         | Build + test umbrella; aggregates into one gate job.                                                  |
| `check-formatting.yml`            | yes    | yes         | Checks formatting; comment `/format` to auto-fix.                                                     |
| `check-python-core.yml`           | yes    | yes         | Compile-checks the repo's Python scripts.                                                             |
| `check-generated-tests.yml`       | yes    | yes         | Verifies the tests in `tests/generated` match their generators in `extras/test-generators`.           |
| `check-workflow-scripts.yml`      | yes    | yes         | Unit-tests the JavaScript the workflows use.                                                          |
| `ci-slangpy-trigger-test.yml`     | yes    | yes         | Runs SlangPy's CI against this change.                                                                |
| `check-actionlint.yml`            | yes    | no          | Lints the workflow YAML in this directory.                                                            |
| `check-submodules.yml`            | yes    | no          | Verifies `external/**` submodule pins are reachable.                                                  |
| `check-cmake-binary-dir.yml`      | yes    | no          | Rejects `CMAKE_BINARY_DIR` in first-party CMake (use `slang_BINARY_DIR`).                             |
| `nightly-check-doc-gaps.yml`      | yes    | no          | Hard-gates the generated-doc structural lint; reports the doc-gap queue as advisory. Also runs daily. |
| `check-pr-label.yml`              | yes    | no          | Requires exactly one `pr:` classification label.                                                      |
| `check-toc.yml`                   | yes    | no          | Checks the user-guide TOC; `/regenerate-toc` auto-fixes.                                              |
| `check-spirv-generated.yml`       | yes    | no          | Verifies committed SPIR-V generated files are current.                                                |
| `check-container-consistency.yml` | yes    | no          | Verifies the container workflows pin the same image.                                                  |
| `reuse-compliance.yml`            | yes    | no          | REUSE/SPDX license-header check.                                                                      |
| `claude-pr-review.yml`            | yes    | no          | Automated review of the PR diff. Advisory.                                                            |
| `approve-human-pull-requests.yml` | yes    | no          | Approves a PR a person opened: the first of two approvals, and a committer's sticky approval.         |

Two gates live as jobs **inside** `ci.yml` rather than as their own files, so
they can reuse an artifact CI already built: `check-cmdline-ref` and
`check-capability-atoms-ref`, which verify the generated reference docs still
match their sources.

One more file belongs to this group without appearing in the table, because it
has neither a `pull_request` nor a `merge_group` trigger:
`check-ir-version.yml` runs on `workflow_run`, after a CI run completes. It is the relay pattern — the IR-version check itself runs inside
CI, which uploads its result as an artifact, and this workflow then posts the PR
comment, because commenting needs a token the build job (possibly running a
fork's code) must not hold.

### Cherry-picking a SlangPy PR

A Slang change that intentionally breaks SlangPy cannot be landed together with
its SlangPy counterpart, which leaves a chicken-and-egg problem: both fixes for
the SlangPy and Slang must land together.

To disconnect the cyclic dependency, `ci-slangpy-trigger-test.yml` can specify
a SlangPy PR and it will be cherry-picked for SlangPy workflow just in Slang repo.

There are two workflow YML related to this process. Slang uses `ci-slangpy-trigger-test.yml`
and it simply triggers the existing workflow on SlangPy repo, `ci-latest-slang.yml`.
Note that their names are similar:

- `ci-slangpy-trigger-test.yml` is in Slang repo
- `ci-latest-slang.yml` is in SlangPy repo; not Slang repo.

You can specify which PR to cherry-pick by setting the following in `ci-slangpy-trigger-test.yml`:

```yaml
env:
  SLANGPY_CHERRY_PICK_PR: "1135" # "" means no cherry-pick
```

For the security reason, this setting, unfortunately, is not effective unless it is
merged to `master` branch. It means the CI runs showing up as a part of the PR page
will ignore this setting.

In order to workaround the limitation, you need to manually trigger the workflow
with `branch` name and the PR number from "Action" page:

- https://github.com/shader-slang/slang/actions/workflows/ci-slangpy-trigger-test.yml

Click "Run workflow" button on the right side of the page. It will ask two info:

- "Use workflow from" that takes a branch name
- "Slang PR number to test against SlangPy"

The `branch` should be the branch name the PR currently uses. And the branch must be
a branch in the https://github.com/shader-slang/slang/; not a forked repo.

Once the SlangPy workflow is triggered, you need to track the result from the SlangPy
side:

- https://github.com/shader-slang/slangpy/actions/workflows/ci-latest-slang.yml

The manual run reports its result back to the PR, onto the same `SlangPy Tests`
check that the automatic run wrote. A passing manual run therefore replaces the
failure, and the PR page will end up green.

It is worth noting that if you needed this feature of cherry-pick with the backward
compatibility breaking change, you probably need to announce the breaking change to
the community before merging the change.

## 2. Reusable building blocks (`workflow_call`)

No trigger of their own; see the first diagram for who calls them. The
`*-container` variants run inside the Linux CI container images.

| Workflow                                                                     | Purpose                                  |
| ---------------------------------------------------------------------------- | ---------------------------------------- |
| `ci-slang-build.yml`, `ci-slang-build-container.yml`                         | Build Slang for one matrix entry.        |
| `ci-slang-test.yml`, `ci-slang-test-container.yml`                           | Run `slang-test` for one platform.       |
| `ci-rhi-test.yml`, `ci-rhi-test-container.yml`                               | Run the slang-rhi test suite.            |
| `ci-slang-sanitizer.yml`                                                     | Sanitizer-instrumented build and test.   |
| `ci-slang-coverage-test.yml`                                                 | Instrumented build plus coverage report. |
| `ci-falcor-test.yml`                                                         | Compile Falcor's shaders.                |
| `ci-falcor-perf-test.yml`                                                    | Falcor compiler perf test.               |
| `ci-slang-regression-test.yml`                                               | Compile-regression suite.                |
| `ci-mdl-benchmark-test.yml`                                                  | MDL benchmark run.                       |
| `ci-materialx-regression-test.yml`                                           | MaterialX integration test.              |
| `weekly-cmake-options-build.yml`, `weekly-cmake-options-build-container.yml` | Build one CMake-option combination.      |
| `pr-board-sync.yml`                                                          | The PR-board reconciliation engine.      |
| `issue-board-onboard.yml`                                                    | Onboard a new issue onto Slang-All.      |

## 3. Scheduled

Work too slow, too noisy, or too repetitive to gate a PR. Cadences are in each
file's `schedule:` block, except for the nightly workflows that `nightly.yml`
calls and the weekly workflows that `weekly.yml` calls, one after another from a
single cron each. Each of those still has `workflow_dispatch`, so it can run
alone.

| Workflow                           | Cadence                            | Purpose                                                              |
| ---------------------------------- | ---------------------------------- | -------------------------------------------------------------------- |
| `ci-health.yml`                    | sub-hourly                         | Samples runner-cap saturation and publishes a health signal.         |
| `sccache-populate.yml`             | 4-hourly, on recipe change, manual | Populates missing LLVM prebuilts, then warms Slang's shared sccache. |
| `ci-retry-yielded-bot.yml`         | hourly                             | Reruns bot CI runs that yielded their runner slot.                   |
| `nightly.yml`                      | nightly                            | Calls the nightly workflows below, one after another.                |
| `nightly-slang-coverage-test.yml`  | nightly                            | Full coverage run; publishes the report.                             |
| `nightly-slang-sanitizer-test.yml` | nightly                            | Sanitizer run over the full test suite.                              |
| `nightly-slang-static.yml`         | nightly                            | Static-library unit tests on the ci.yml platforms.                   |
| `nightly-slang-build.yml`          | nightly                            | Builds with CMake options or platforms that ci.yml does not cover.   |
| `nightly-remix-test.yml`           | nightly                            | Compiles all RTX Remix shaders.                                      |
| `nightly-slang-test.yml`           | nightly                            | Runs the generated, doc-anchored suite under `docs/`.                |
| `nightly-slang-sascha-test.yml`    | nightly                            | Compiles the Sascha Willems Vulkan sample shaders.                   |
| `nightly-slang-vkglcts-test.yml`   | nightly                            | Runs the Vulkan CTS with Slang as the shader compiler.               |
| `nightly-mdl-perf-test.yml`        | nightly                            | Compile-performance suite for the MDL workloads.                     |
| `claude-perf-bisect.yml`           | after a red perf nightly           | Shadow bisect of a confirmed compile-perf change.                    |
| `nightly-ci-analytics.yml`         | daily                              | Collects CI run statistics and publishes them.                       |
| `nightly-pr-sweep.yml`             | nightly                            | Board-sync backstop over every open PR.                              |
| `weekly.yml`                       | weekly (Saturday)                  | Calls the weekly workflows below, one after another.                 |
| `weekly-cmake-options.yml`         | weekly                             | Builds the matrix of non-default CMake option combinations.          |
| `weekly-slang-options.yml`         | weekly                             | Runs the slang-test jobs of ci.yml for advanced slangc options.      |

## 4. PR board sync and bots

Two unrelated things share this section: the board sync, and the assorted
event-driven bots.

The `pr-*` files — the first four rows — are thin callers around
`pr-board-sync.yml`; each exists because a different event is the only one
carrying a particular signal, or the only one carrying secrets for a fork PR.
See the second diagram, and read [`pr-board-sync.md`](pr-board-sync.md) before
changing any of them. `issue-onboard.yml` is the same thin-caller pattern around
`issue-board-onboard.yml` for newly opened issues. The remaining rows are
standalone bots that call nothing and are grouped here because they react to
issue, comment, and review events rather than to a PR's code.

| Workflow                                                | Purpose                                                                                                            |
| ------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------ |
| `pr-maintenance.yml`                                    | Board sync for PR and review events on origin PRs.                                                                 |
| `pr-ci-complete.yml`                                    | Board sync when a gating workflow finishes.                                                                        |
| `pr-commit-status.yml`                                  | Board sync when an external commit status settles.                                                                 |
| `pr-review-fork-bridge.yml`, `pr-review-fork-apply.yml` | Two-stage relay for fork-PR reviews.                                                                               |
| `issue-onboard.yml` / `issue-board-onboard.yml`         | Adds a new issue to Slang-All; sets Source; Internal authors are assigned and moved to In Triage / current Sprint. |
| `claude.yml`                                            | The `@claude` assistant on issues and PRs.                                                                         |
| `claude-ci-analysis.yml`                                | On demand: analyzes a CI failure and pushes a fix to the PR.                                                       |

## 5. Slash-command regenerators

`slash-command-dispatch.yml` turns an allow-listed comment into a
`repository_dispatch`. Each regenerator rebuilds its file in a job that has no
secrets and uploads the change as the `regen-patch` artifact. The shared
`slash-regenerate-publish.yml` then pushes `<command>/pr-<N>` to this repository with the
`GITHUB_TOKEN` and comments on the PR with a compare link. A maintainer opens
the PR from that link, because `GITHUB_TOKEN` cannot push to a contributor's
fork. If the PR changes `.github/workflows/`, the branch is not pushed, because
`GITHUB_TOKEN` cannot push workflow files, and the comment points to the patch
instead.
`slash-cleanup.yml` deletes the pushed branches when the PR closes.

| Workflow                           | Command                   | Regenerates                        |
| ---------------------------------- | ------------------------- | ---------------------------------- |
| `slash-regenerate-format.yml`      | `/format`                 | Formatting across the tree.        |
| `slash-regenerate-toc.yml`         | `/regenerate-toc`         | The user-guide table of contents.  |
| `slash-regenerate-cmdline-ref.yml` | `/regenerate-cmdline-ref` | The slangc command-line reference. |

## 6. Release, tag, and publishing

| Workflow                                                                       | Trigger                | Purpose                                                                                                                                                                |
| ------------------------------------------------------------------------------ | ---------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `release.yml`                                                                  | version tag            | Builds and publishes the release binaries.                                                                                                                             |
| `nightly-release-linux-glibc-2-27.yml`, `nightly-release-linux-glibc-2-28.yml` | version tag, nightly   | Extra Linux builds against older glibc.                                                                                                                                |
| `container-publish-images.yml`                                                 | push/PR on `docker/**` | Publishes the Linux CI container images. A PR validates the version contract only; it never builds a Dockerfile, since that would run PR code on a self-hosted runner. |
| `scaler-release.yml`                                                           | push/PR on scaler code | Validates scaler PRs, then uploads the merged scaler binary as a GitHub artifact for host-side auto-deployment from `gpu-scaler-host`.                                 |
| `perf-push-benchmark-results.yml`                                              | push to master         | Publishes MDL benchmark numbers.                                                                                                                                       |

## 7. Manual only

| Workflow                           | Purpose                                                     |
| ---------------------------------- | ----------------------------------------------------------- |
| `ci-falcor2-perf-bridge-smoke.yml` | Manual smoke test for the Falcor 2 perf bridge prototype.   |
| `perf-compile-release-sweep.yml`   | Backfills compile-performance history across past releases. |
| `check-spirv-tools.yml`            | Placeholder for a SPIRV-Tools tip-of-tree check.            |

## 8. Composite actions

Shared step bundles in [`../actions/`](../actions/), used as
`uses: ./.github/actions/<name>`. Not workflows; they cannot be triggered.

| Action                 | Purpose                                                    |
| ---------------------- | ---------------------------------------------------------- |
| `common-setup`         | Setup shared by every build job.                           |
| `common-test-setup`    | Setup shared by every test job.                            |
| `check-supported-apis` | Fails a test job early when a backend or API is missing.   |
| `setup-llvm-from-gcs`  | Fetches prebuilt LLVM, building only on a cache miss.      |
| `setup-sccache`        | Installs sccache and sets its size limit per key.          |
| `sccache-report`       | Prints the sccache size and hit rate of a build.           |
| `setup-vulkan-icd`     | Works around a driver-specific Vulkan ICD failure.         |
| `format-setup`         | Installs the formatting tools.                             |
| `check-disk-space`     | Fails a job early when free disk space is low.             |
| `claude-code-runner`   | Auth, setup, and result handling for the Claude workflows. |

## 9. Other files here

`pr-board-sync.md` is the design document for the board sync. `ci-examples.sh`
is a helper script the CI jobs call, not a workflow. Related configuration sits
one level up in `.github/`: `actionlint.yaml`, `cmake-options-matrix.json`,
`scripts/`, and `pr-board-sync-templates/`.
