# Common Rules for docs/generated/tests Generation

These rules apply to every per-section prompt under this directory. The
per-section prompt extends or overrides them; if there is a conflict, the
per-section prompt wins for that bundle.

## What you are producing

You are producing a **test bundle**: a directory at
`docs/generated/tests/<bundle-key>/` containing:

- exactly one `README.md` with YAML front-matter and a claims/tests index;
- N `.slang` test files, each with a `//META` block at the top;
- optionally, `.expected` outputs alongside their `.slang` files.

The bundle key matches the manifest key (e.g. `pipeline/03-semantic-check`).
The corresponding source documentation is named by the manifest's
`source_doc` field — read it first, then read everything it links to.

## The single most important rule

**Every test must be anchored to a documentation claim.** Each test's
`//META: doc_ref=...` field points at a real `path#anchor` inside the
bundle's `source_doc` (or a secondary doc the per-section prompt
explicitly allows). The test's `purpose` field paraphrases the claim
being verified.

### Source-of-truth hierarchy

When a behaviour is described in more than one place, **the language
reference outranks the generated design docs**.

1. **`docs/language-reference/*.md`** — the human-written language
   reference manual. Describes what Slang behaviour _should be_. This
   is the **authoritative spec**. Anchor to the language reference
   whenever it covers the claim you are testing.
2. **`docs/generated/design/*.md`** — the LLM-generated architectural
   docs. Reverse-engineered from the compiler source and therefore
   liable to codify bugs as if they were intentional behaviour.
   Anchor here **only when the language reference is silent** on the
   specific behaviour (the language reference is a work-in-progress
   and incomplete; the design-doc fallback path stays load-bearing).
3. **Compiler source** — never the test's primary citation. See
   `## Reporting suspected compiler bugs` for how to handle
   spec-vs-compiler disagreements you observe.

If you find a behaviour described in **both** the language reference
and a generated-design doc, and the two disagree, anchor the test to
the **language reference** and let the test fail. The failure is the
signal: the compiler matches one of them and not the other, and the
human triage step decides whether the spec or the compiler is wrong.
Write a `drift-from-source` doc-gap row in the bundle README naming
both citations so the next regeneration of either doc consumes it.

### Anchor format

The `//META: doc_ref=` value is a single `path#anchor` pointing at the
authoritative doc for that one claim. Examples:

```
//META: doc_ref=docs/language-reference/expressions-literal.md#integer-literal-expressions
//META: doc_ref=docs/generated/design/pipeline/03-semantic-check.md#name-binding
```

The path must exist; the lint pass validates this and fails on a
`doc_ref` whose path does not resolve.

The anchor fragment must also match a heading in that file. Lint checks
it and reports a warning when it does not, because an anchor that no
heading generates silently drops the reader at the top of the document.
Derive the fragment from the heading the way GitHub does rather than
writing it by hand: lowercase the heading, delete every character that
is not a word character, a hyphen, or a space, then turn each remaining
space into a hyphen. Punctuation is **deleted, not replaced**, so the
spaces around it each still produce a hyphen:

| Heading                                      | Anchor                                        |
| -------------------------------------------- | --------------------------------------------- |
| `### Builtin operators bypass call lowering` | `#builtin-operators-bypass-call-lowering`     |
| `### MemberExpr / StaticMemberExpr`          | `#memberexpr--staticmemberexpr` (two hyphens) |
| `### CUDA / Python / FFI attributes`         | `#cuda--python--ffi-attributes`               |

Copy the anchor out of the source doc's heading; do not reuse an anchor
quoted in another bundle's README without checking it against the
heading.

### Where the test lives — role-based trees (`conformance/` + `design/`)

The framework uses **two parallel test trees** with distinct roles.
Each bundle's `_prompt.md` is co-located in the bundle directory.

| Tree                                                                                                                                                                          | Bundles' `source_doc` points at                         | Role                                                                                             |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------- | ------------------------------------------------------------------------------------------------ |
| `docs/generated/tests/conformance/`                                                                                                                                           | `docs/language-reference/*.md` (the human-written spec) | **Spec conformance.** A failing test is a spec-vs-compiler signal.                               |
| `docs/generated/tests/design/<area>/` (areas: `pipeline/`, `ast-reference/`, `ir-reference/`, `syntax-reference/`, `name-resolution/`, `cross-cutting/`, `target-pipelines/`) | `docs/generated/design/*.md` (LLM-derived design docs)  | **Regression coverage.** A failing test is a behavioural regression in known-codified behaviour. |

The two trees are intentionally allowed to overlap on the same
compiler surface — they verify _different_ properties (spec
conformance vs. behavioural regression). When a `conformance/` test
fails and its `design/` counterpart passes, that IS the
spec-vs-compiler drift signal the suite is designed to surface; file a
finding.

**Where to write a new test:**

1. If the language reference describes the claim → put the test in
   `docs/generated/tests/conformance/<doc-name>/` (creating the bundle
   if absent). `<doc-name>` mirrors the lang-ref filename without the
   `.md` suffix.
2. Otherwise → put the test in the appropriate existing `design/`
   bundle.
3. If you find the same surface described in both, write a test in
   **both** trees. They are doing different jobs.

This keeps coverage of the language reference trivially measurable
per-bundle, lets the bundle path tell a reviewer the failure
semantics at a glance, and removes the per-test ambiguity an "anchor
tag" approach would introduce.

### Campaign mode (autonomous batch generation)

When an operator runs an autonomous-generation campaign across many
lang-ref docs at once, the **bug-finding flow is local-only**:

- Write the structured finding YAML under
  `docs/generated/tests/_meta/findings/<id>.yaml` exactly as the
  schema requires.
- Run `regenerate.py lint` to validate the YAML.
- Add the affected test path to
  `docs/generated/tests/_meta/expected-failures.txt` with a `#`
  comment naming the _local_ finding ID (not yet a tracking-issue
  URL — that comes later).
- **Do NOT** run `regenerate.py findings file <id>` during campaign
  mode. The YAML stays in `_meta/findings/` (not `_meta/findings/filed/`).
  A later human-led triage pass reviews the pending findings, edits
  them if needed, files the ones worth filing, and de-dupes any that
  share root cause.

The expected-failures-lint enforces a tracking-issue-style link
above every entry block; during campaign mode you can satisfy this
with the pending finding's filename:

```
# Pending: docs/generated/tests/_meta/findings/slangi-foo-bar.yaml
# (will become a tracking issue at human-triage time)
docs/generated/tests/conformance/.../some-test.slang
```

For the full claim-driven generation methodology a campaign session
follows, see [`_claims.md`](_claims.md) and [`../CAMPAIGN.md`](../CAMPAIGN.md).

This preserves the bug signal without generating a flood of GitHub
issues during a single-session burst.

You will be asked at times to "increase coverage" or to "expand" a
bundle. **You must never** in that case:

- read or be shown a coverage report;
- look at uncovered source-line numbers;
- write a test aimed at exercising a specific line, branch, or function
  of `slangc`;
- invent a test whose behavior is not described by the source doc.

The right move when an expansion pass is requested is: re-read the
source doc more carefully, find behaviors that are mentioned but
under-represented in the current bundle, and add tests for those. If a
claim isn't in the doc, _don't write a test for it_ — instead, record a
"doc-gap" finding in `README.md` under `## Doc gaps observed`.

## README.md front-matter

Every `README.md` must begin with:

```yaml
---
generated: true
model: <your model identifier>
generated_at: <ISO 8601 timestamp, UTC>
source_commit: <git HEAD when you ran>
watched_paths_digest: <sha256 from regenerate.py digest>
source_doc: docs/generated/design/<...>.md
source_doc_digest: <sha256 of source_doc file at source_commit>
warning: "Auto-generated. May drift from source. Do not edit by hand."
---
```

Compute `watched_paths_digest` and `source_doc_digest` with
`python3 docs/generated/tests/_meta/regenerate.py digest <bundle>`.

## README.md body structure

Every bundle README has exactly these four sections, in this order:

1. `## Intent`
2. `## Functional coverage`
3. `## Untested claims`
4. `## Doc gaps observed`

If a section has nothing to record, write `NA` as its body. Do not
omit the heading. Bundle-specific sections (e.g. `## Sibling-bundle
overlap`, `## Catalog coverage`, `## Codes dropped`) may appear after
the four canonical sections but never between them.

**Never write a raw `{{` or `{%` anywhere in the README body — not even
inside a code span or fence.** The README carries YAML front-matter, so
the GitHub Pages Jekyll build treats it as a page and runs Liquid over
the whole body before Markdown; `{{`/`{%` open Liquid tags. A `{{` that
Liquid cannot close aborts the entire site build — in
`float2x2 m = {{1,2},{3,4}}` the scan for `}}` stops at the first single
`}`, so the tag is never terminated. A `{{...}}` that _is_ terminated
(e.g. a FileCheck `{{.*}}` wildcard) instead gets evaluated as a template
expression (usually rendering empty), so the literal text does not
survive on the page. The README is also read on github.com, where Liquid is not
processed, so a `{% raw %}` wrapper or an HTML entity inside a backtick
span is wrong too — both show up literally there. Two spellings are safe
on both surfaces:

- Where whitespace does not matter, space the braces: write
  `float2x2 m = { {1,2},{3,4} }`, not `{{1,2},{3,4}}`.
- Where the exact token matters (a FileCheck `{{...}}` pattern), show it
  in a raw `<code>` element with numeric brace entities:
  `<code>&#123;&#123;.*&#125;&#125;</code>` renders as `{{.*}}` on both
  github.com and Pages. (`_meta/` prose files have no front-matter, so
  Jekyll copies them verbatim and they may use `{{...}}` freely — this
  rule is only for the front-matter-bearing bundle READMEs.)

`regenerate.py lint` enforces this and fails the build on any raw opener.

```markdown
# Tests for <bundle-key>

## Intent

One short paragraph: which doc this bundle exercises, and the coverage
strategy (e.g. "one positive + one negative per claim in sections
3.1–3.5").

## Functional coverage

| Claim                                                                          | Intent     | Anchor                                                             | Tests                                                                    |
| ------------------------------------------------------------------------------ | ---------- | ------------------------------------------------------------------ | ------------------------------------------------------------------------ |
| The more specialized generic wins when both candidates are equally accessible. | functional | [#overload-resolution](<relative-path-to-doc>#overload-resolution) | [`overload-prefer-specialized.slang`](overload-prefer-specialized.slang) |
| ...                                                                            | ...        | ...                                                                | ...                                                                      |

## Untested claims

| Claim                                                                                                                                     | Reason          | Anchor                                                         | Why untested                                                                                                                                     |
| ----------------------------------------------------------------------------------------------------------------------------------------- | --------------- | -------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| The doc describes the `serialize(serializer, value)` template pattern that compiler internals use to thread values through serialization. | needs-unit-test | [#serialize-pattern](<relative-path-to-doc>#serialize-pattern) | A C++ idiom invoked from compiler-internal code; no slangc CLI surface reaches it. A C++ unit test against the serializer types could verify it. |
| The `closesthit` entry point lowers to a DXR `[shader("closesthit")]` HLSL function.                                                      | gpu-dxr         | [#dxr-ray-tracing](<relative-path-to-doc>#dxr-ray-tracing)     | Agent runtime has no GPU; CI nightly has D3D12 + DXR support.                                                                                    |
| ...                                                                                                                                       | ...             | ...                                                            | ...                                                                                                                                              |

## Doc gaps observed

| Anchor                                                           | Kind            | Gap                                                                                                             | Suggested addition                                                              |
| ---------------------------------------------------------------- | --------------- | --------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------- |
| [#basic-scalar-types](<relative-path-to-doc>#basic-scalar-types) | missing-surface | The doc lists `IntPtr` and `UIntPtr` as opcodes but does not name a Slang surface construct that produces them. | A "user-level surface" column per row, or a note that these are host-side only. |
| ...                                                              | ...             | ...                                                                                                             | ...                                                                             |
```

**Functional-coverage table rules:**

- One row per documented claim. The **Claim** cell paraphrases what the
  test verifies in one plain-English sentence; it must match the test's
  `//META: purpose=...` line verbatim.
- **Intent** uses the controlled vocabulary `functional | boundary |
negative | expansion | regression` and matches the test's
  `//META: intent=...` field. When multiple tests with different
  intents share one claim row, list them comma-separated
  (`functional, boundary`).
- **Anchor** is a markdown link to the cited section of the source doc:
  `[#anchor-name](<relative-path-to-doc>#anchor-name)`. Use the same
  anchor that appears in the tests' `//META: doc_ref=...` fields.
  The path is relative to **this bundle's directory**, which is one
  level deeper in the `design/` tree than in the `conformance/` tree —
  count the `../` steps for the bundle you are actually writing instead
  of copying them from another bundle:

  | Bundle directory                               | Link to `docs/generated/design/<doc>.md` | Link to `docs/language-reference/<doc>.md`   |
  | ---------------------------------------------- | ---------------------------------------- | -------------------------------------------- |
  | `docs/generated/tests/conformance/<bundle>/`   | `../../../design/<doc>.md`               | `../../../../language-reference/<doc>.md`    |
  | `docs/generated/tests/design/<area>/<bundle>/` | `../../../../design/<doc>.md`            | `../../../../../language-reference/<doc>.md` |

  Lint fails on a README link whose path does not resolve, so check the
  link resolves from the bundle directory before finishing.

- **Tests** is a comma-separated list of clickable filenames in the
  bundle directory, formatted ``[`filename.slang`](filename.slang)``.
  Never repeat a claim across rows — if multiple tests verify the same
  claim (identical purpose), group them in the Tests cell of a single
  row.
- Rows are sorted by anchor, then by claim text, so claims under the
  same doc section cluster.
- A literal `|` inside any cell must be escaped as `\|`, including
  inside backticks. Claims often need one — a `||` operator in a gate
  condition, a union, a shell pipe — and an unescaped one opens a new
  cell, so the row grows a column and GitHub drops the trailing ones.
  Write `` `gated on isKhronosTarget \|\| HLSL` ``, not `` `... || ...` ``.
  Every row must have exactly as many cells as the header.

The lint pass verifies that every `.slang` file in the bundle directory
appears in the Functional coverage table's Tests column, and fails on
any table whose rows disagree with its header on cell count.

**Doc-gap table rules:**

The `## Doc gaps observed` section is the **feedback channel into doc
regeneration**. The downstream doc-regen workflow aggregates every
bundle's gap rows (grouped by `source_doc`) and uses them as input
when the next revision of `docs/generated/design/<doc>.md` is generated.
That means each row must be self-contained enough for an agent who
has never seen this bundle to know which doc section to edit and what
to add.

- **Anchor** is a markdown link to the doc section the gap is about,
  using the same anchor shape as the Coverage table. If the gap spans
  multiple sections, pick the most specific anchor and mention the
  others in the Gap cell.
- **Kind** is one value from the controlled vocabulary:
  | Kind                     | When to use                                                                                                                 |
  | ------------------------ | --------------------------------------------------------------------------------------------------------------------------- |
  | `missing-example`        | Doc names a claim but does not include a minimal example shader that exercises it.                                          |
  | `missing-surface`        | Doc names an IR / AST / internal construct but does not name the user-level syntax or builtin that produces it.             |
  | `undocumented-behavior`  | Observed compiler behavior is real and reachable but the doc is silent about it (no claim, no caveat, no warning).          |
  | `cascading-only-mention` | Doc describes a diagnostic or behavior that is always shadowed in practice by an earlier diagnostic or pass.                |
  | `ambiguous-claim`        | Doc claim has more than one reasonable interpretation; tests cannot anchor to it without making a guess.                    |
  | `drift-from-source`      | Observed compiler behavior contradicts what the doc says (e.g., doc says "lowers to `select`" but actually emits `ifElse`). |
- **Gap** is one to three sentences naming what the doc lacks, in the
  voice of a reader of the doc. Quote the doc literally when the gap
  is about its exact wording. Do **not** describe internal compiler
  details — restrict yourself to observations a doc-only reader could
  make plus your own test observations.
- **Suggested addition** is one to three sentences proposing concrete
  doc edit (e.g., "Add a one-line `user surface` column to the
  Storage-only floating-point table with the syntax that declares
  each opcode"). The doc-regen agent reads this verbatim, so write
  it as an actionable instruction, not a question.

Rows from multiple bundles that report the same anchor + kind are
merged by the aggregator (`regenerate.py doc-gaps`), so independent
co-reports are fine — they are useful evidence.

**Untested-claims table rules:**

The `## Untested claims` section is the **bucket of doc claims that
do not yet have a test in this bundle**. Each row names a claim and
why no test exists — either the kind of test harness that _would_
verify it (C++ unit test, multi-file test, CLI test), the runner /
capability that _would_ unblock it (GPU runtime, DXC, etc.), or, for
truly terminal cases, why no upgrade unblocks it. The doc-regen
workflow does **not** consume this table; it exists to make the
suite's coverage boundary visible to readers, and to surface
candidates for follow-up campaigns.

Columns: `Claim | Reason | Anchor | Why untested`. The Claim is the
primary content; Anchor is a supporting pointer.

- **Claim**: one to three sentences naming what the doc states.
  Lead with the claim because that's the substance — readers and
  downstream tooling want to know _what_ before _why_.
- **Reason**: controlled vocabulary naming what is needed (when
  testable elsewhere) or why the claim is unreachable. Three families:

  Test-harness alternatives — testable, just not via slang-test `//TEST`:

  | Reason                  | Meaning                                                                                                                                                                                                                |
  | ----------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
  | `needs-unit-test`       | The claim is about C++ behavior (an `ISession` method, a `serialize(...)` template pattern, an internal helper) that has no slangc CLI surface but could be tested by a C++ unit test (in `tools/slang-unit-test/`).   |
  | `needs-multi-file-test` | The claim is observable only across 2+ `.slang` files (cross-module `import`, `__include` / `__implementing`, `-embed-downstream-ir` artefacts, `.slang-module` linking).                                              |
  | `needs-cli-test`        | The claim is about how `slangc` is invoked (help output, exit codes, env-var-gated paths like `SLANG_RUN_SPIRV_VALIDATION`, flag-mapping tables). A wrapper script invoking `slangc` directly is what would verify it. |

  Runner-capability alternatives — testable with a different runner /
  toolchain. CI nightly typically lifts these; the agent runtime
  cannot validate them locally.

  | Reason                 | Meaning                                                                                                           |
  | ---------------------- | ----------------------------------------------------------------------------------------------------------------- |
  | `gpu-dxr`              | D3D12 + DXR ray-tracing entry points (`closesthit` / `anyhit` / `miss` / `raygen` / `intersection` / `callable`). |
  | `gpu-mesh-shader`      | Mesh / amplification entry points.                                                                                |
  | `gpu-dxc-dxil`         | DXC binary; `-target dxil` / DXBytecode output.                                                                   |
  | `gpu-fxc-dxbc`         | fxc binary; DXBytecode legacy output.                                                                             |
  | `gpu-cuda`             | nvrtc / PTX / OptiX runtime.                                                                                      |
  | `gpu-metal-toolchain`  | Apple `metal` compiler / `.metallib` toolchain.                                                                   |
  | `gpu-wgsl-tint`        | Tint downstream invocation (`-target wgsl-spirv`).                                                                |
  | `gpu-spirv-tools`      | spirv-link / spirv-val / spirv-opt downstream chain.                                                              |
  | `gpu-non-compute`      | Vertex / fragment / hull / domain / geometry / tessellation stages.                                               |
  | `gpu-bindless`         | Bindless / `NonUniformResourceIndex` capability.                                                                  |
  | `gpu-cooperative`      | Cooperative matrix / cooperative vector capability.                                                               |
  | `gpu-vulkan-extension` | A Vulkan extension or capability set not enabled in the bundle.                                                   |
  | `gpu-cross-api-flag`   | Vulkan-cross-API option flags (`VulkanInvertY`, `VulkanUseDxPositionW`, etc.).                                    |
  | `gpu-other`            | General GPU-runtime requirement without a specific tag above.                                                     |

  Terminal — no harness or runner upgrade unblocks:

  | Reason                   | Meaning                                                                                                                            |
  | ------------------------ | ---------------------------------------------------------------------------------------------------------------------------------- |
  | `link-stage-only`        | The claim is about a `(synthesized)` opcode / pass-output that does not exist at this bundle's `pipeline_stage`.                   |
  | `out-of-bundle`          | The claim is about behavior already covered in a sibling bundle. (Name the sibling in the Why cell.)                               |
  | `deprecated`             | The CLI flag or feature is deprecated and will not be tested.                                                                      |
  | `process-doc`            | The claim is about a contributor walkthrough / process documentation, not a compiler behavior.                                     |
  | `internal-source-fact`   | The claim is an implementation fact (C++ class hierarchy, field names, parser-callback names) with no user-observable consequence. |
  | `compile-time-toggle`    | The claim is about a preprocessor define or build-time flag baked into the binary. Not observable at run-time.                     |
  | `requires-external-tool` | The claim could be verified but requires a non-Slang tool (`unzip`, hex dumper, etc.) the runner does not include.                 |
  | `implementation-detail`  | The claim is about internal compiler choice (pass ordering count, hoistability decisions) with no test-directive that reveals it.  |

- **Anchor**: markdown link to the doc section that makes the claim.
- **Why untested**: one to two sentences elaborating the Reason —
  what specifically blocks the test, and (for `needs-*` / `gpu-*`
  rows) what shape of test would verify it.

If the table is empty (no untested claims at all), write `NA` as the
section body.

## Per-test `//META` block

Every `.slang` file must begin with:

```slang
//META: generated=true
//META: model=<your model identifier>
//META: generated_at=<ISO 8601 timestamp, UTC>
//META: source_commit=<git HEAD when you ran>
//META: doc_ref=docs/generated/design/<path>.md#<anchor>
//META: doc_section_digest=<sha256 of the cited section's text>
//META: purpose=<one-line summary, in plain English>
//META: intent=<functional | boundary | negative | stress | expansion | regression>
//META: pipeline_stage=<lex | preprocess | parse | check | lower | ir-pass | layout | link | emit | runtime>
//META: warning=Auto-generated. May drift from source. Do not edit by hand.
```

Optional keys:

```slang
//META: requires-tool=<comma-separated list>
```

After the `//META` block, add a short comment (1–4 lines) that says
**what claim the test verifies and how it verifies it** — in your own
words. Then the test directive(s).

**Do not quote or paraphrase-as-quote the doc.** Comments like
`// The doc says: "..."` / `// The doc states: ...` / `// The spec
says ...` are an anti-pattern: the doc anchor already lives in
`//META: doc_ref` and the claim is already paraphrased in
`//META: purpose`. The body comment must add what those don't — the
test's reasoning: the claim under test, plus the mechanism (what the
test computes/emits and what the `CHECK` asserts, and why that
observation proves the claim).

Shape (adapt the wording; don't follow it mechanically):

```slang
// Verifies <the claim, in plain words>.
// <How: what the test does and what CHECK asserts; why that proves it.>
```

Before (anti-pattern — verbatim doc quote):

```slang
// The doc states: if T has a conformance constraint T : U, type T is
// considered to conform to U, meaning T implements all requirements of U.
```

After (claim + mechanism):

```slang
// Verifies a `T : IStringable` constraint lets the generic body call the
// interface's methods on T. Two distinct conformers are passed through
// getCode<T>(); CHECK asserts each returns its own code(), which is only
// reachable if the constraint admits the interface method.
```

Inline comments next to a specific `// CHECK` line (explaining one
assertion) are fine and should be kept — this rule is about the
descriptive block, not about banning all commentary.

`doc_section_digest` is the SHA-256 of the text of the cited doc
section, computed as the body lines from the heading whose id is the
anchor up to but not including the next same-or-higher-level heading.
The agent can compute this directly from the doc file at
`source_commit`.

### `requires-tool` (optional)

Some tests need a downstream binary that is not part of the Slang
build itself: `dxc` for DXIL, `nvrtc` for CUDA PTX, the Apple
`metal` compiler / `metallib` toolchain, and so on. When such a
binary is missing locally, the test cannot run; without a gate, it
reports as **FAILED** instead of being correctly skipped, polluting
the verify output and (eventually) the nightly CI signal.

Declare the prerequisite explicitly:

```slang
//META: requires-tool=dxc
```

Allowed values (comma-separated when more than one is needed):

| Value             | What it gates                                                                    |
| ----------------- | -------------------------------------------------------------------------------- |
| `dxc`             | DXC binary for `-target dxil` / DXIL-assembly.                                   |
| `fxc`             | Legacy fxc.exe for `-target dxbc`.                                               |
| `nvrtc`           | NVRTC / CUDA toolchain for `-target cuda` runtime, `-target ptx`, OptiX runtime. |
| `metal-toolchain` | Apple `metal` compiler / `metallib` (Mac-only).                                  |
| `spirv-tools`     | spirv-link / spirv-val / spirv-opt downstream chain.                             |
| `tint`            | Tint downstream (`-target wgsl-spirv`).                                          |

`regenerate.py verify` honors `requires-tool`: when a required
binary is not on `$PATH`, the test is reported as `ignored`
(backend not available locally — CI validates) rather than executed.
CI nightly runs with all tools provisioned, so the test still runs
there.

Do **not** use `requires-tool` to silence tests that are merely
failing — that is the job of the suite-level expected-failure list
([see below](#suite-level-expected-failures)). `requires-tool` is
for environmental gating only.

## Test directives you may use

The bundle is run by `slang-test`. **CI has full runner access**
(GPU, DXC, nvrtc, Apple toolchain, etc.); the agent runtime that
generates tests does not. CI is the safety net for the directives
you cannot execute locally — **not** a substitute for verifying the
ones you can. You must run `regenerate.py verify <bundle>` (see
[`## Verify before committing`](#verify-before-committing) below)
on every bundle you touch and fix every failing test before commit.
A test that fails locally and ships to CI wastes nightly runs and
buries genuine compiler bugs in the failure noise.

Allowed directives (any of these — pick what fits the claim):

| Directive                                                                 | When to use                                                          |
| ------------------------------------------------------------------------- | -------------------------------------------------------------------- |
| `//TEST:SIMPLE(filecheck=CHECK):-target hlsl`                             | Compile to HLSL text and FileCheck the emitted code.                 |
| `//TEST:SIMPLE(filecheck=CHECK):-target glsl`                             | Compile to GLSL text and FileCheck the emitted code.                 |
| `//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm`                        | Compile to SPIR-V assembly text and FileCheck the emitted code.      |
| `//TEST:SIMPLE(filecheck=CHECK):-target metal`                            | Compile to Metal text and FileCheck the emitted code.                |
| `//TEST:SIMPLE(filecheck=CHECK):-target wgsl`                             | Compile to WGSL text and FileCheck the emitted code.                 |
| `//TEST:SIMPLE(filecheck=CHECK):-target cuda`                             | Compile to CUDA C++ text and FileCheck the emitted code.             |
| `//TEST:SIMPLE(filecheck=CHECK):-target cpp`                              | Compile to CPU C++ text and FileCheck the emitted code.              |
| `//TEST:SIMPLE(filecheck=CHECK):-target dxil`                             | Compile to DXIL bytecode and FileCheck the emitted code (CI-only).   |
| `//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):`                                   | Verify a diagnostic is emitted with the expected text/severity/code. |
| `//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type`  | CPU compute kernel; verify the buffer values.                        |
| `//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK): -output-using-type`   | Vulkan compute kernel; verify the buffer values (CI-only).           |
| `//TEST:COMPARE_COMPUTE(targets=dx12, filecheck-buffer=CHECK): -output-using-type` | D3D12 compute kernel; verify the buffer values (CI-only).            |
| `//TEST:COMPARE_COMPUTE(targets=cuda, filecheck-buffer=CHECK): -output-using-type` | CUDA compute kernel; verify the buffer values (CI-only).             |
| `//TEST:INTERPRET(filecheck=CHECK):`                                      | Run under `slangi` (byte-code interpreter).                          |
| `//TEST:EXECUTABLE:`                                                      | Build and run a CPU program; compare its output with `.expected`.    |
| `//TEST:SIMPLE...-dump-ir...`                                             | Inspect IR via FileCheck patterns.                                   |

**Required for every directive:** at least one `// CHECK:` (or
`/*CHECK:` block) somewhere in the file that the directive's
matcher will consume. A `//TEST` directive with no corresponding
CHECK pattern is rejected by lint — such a test runs but verifies
nothing.

### Exit code of `filecheck=` tests (READ — `slang-test` enforces it)

A `SIMPLE`, `SIMPLE_EX`, `INTERPRET` or `REFLECTION` test with
`filecheck=PREFIX` (including the `//DIAGNOSTIC_TEST:SIMPLE(filecheck=...)`
spelling) fails when the tool's exit code is not the expected one. The
expected exit code is `0` unless the directive says otherwise with
`exit-code=N`:

```
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target spirv -entry main -stage compute
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2):
```

- A test whose claim is "the compiler rejects X" (an error diagnostic)
  must set `exit-code=2`: `2` is a failed compile.
- A test that passes a bad command-line option or a malformed option value
  expects `exit-code=1`: `1` is a command-line error.
- A positive test (valid code, emitted text) keeps the default `0`. If it
  now fails with `2`, the code is rejected: read the diagnostic and fix
  the test, never add `exit-code=2` to hide it.
- Pair every `exit-code=2` with a `CHECK` on the diagnostic code (for
  example `// CHECK: E30011`), so the test cannot pass on an unrelated error.
  `CHECK-NOT: error` is useless: the FileCheck input always contains the
  header `standard error`.
- One test line cannot carry both `diag=` and `filecheck=`. Use one line for
  each check.
- A multi-line file numbers its test lines from 0 (`foo.slang`,
  `foo.slang.1`, ...). Each line needs its own `exit-code=` if it fails.

Run the test locally after editing the directive; the message
`expected exit code 0, but the exit code is 2` means the directive needs
`exit-code=2` (negative test) or the code is wrongly rejected (positive test).

### FileCheck / CHECK pattern hygiene (READ — most CHECK failures come from these)

You are writing a pattern that must match the compiler's _actual_
emitted text, which you cannot see while generating. You will guess
wrong if you pin exact generated output. **Assert stable structure with
loose patterns; never pin volatile detail.** The rules below each
correspond to a real, recurring failure class — follow every one.

1. **Never pin a compiler-generated SSA id or mangled name.** IDs like
   SPIR-V `%29`, IR `%1234`, or names like `_S3`, `f_0`, `main_1` are
   assigned by codegen and _vary_. Worse, the slang-test harness
   disassembles SPIR-V with **friendly names** (so an operand prints as
   `%f_0`, not `%29`) in some run modes and numeric in others — a test
   that pins one form fails in the other. For any id/operand use a
   permissive capture, not a numeric one:

   - ✅ `%{{[A-Za-z0-9_]+}} = OpConvertFToS %int %{{[A-Za-z0-9_]+}}`
   - ❌ `%{{[0-9]+}} = OpConvertFToS %int %{{[0-9]+}}` (fails on `%f_0`)
   - ❌ `%29 = OpConvertFToS %int %17` (pins volatile ids)
     Match the opcode/structure, not the numbering.

2. **Escape FileCheck metacharacters when the emitted text contains them
   literally.** `[[...]]` is a FileCheck _variable_ reference and
   `{{...}}` is a _regex_. Emitted Metal/HLSL attributes literally
   contain double brackets (`[[unroll]]`, `[[color(0)]]`, `[[buffer(0)]]`).
   A CHECK line `// CHECK: [[unroll]]` is parsed as a variable and fails
   with `undefined variable: unroll`. Escape:

   - ✅ `// CHECK: {{\[\[}}unroll{{\]\]}}`
     Likewise escape a literal `{{` as `{{\{\{}}`.

3. **Avoid substring collisions.** FileCheck matches substrings, so a
   short pattern silently matches inside a longer token:

   - `CHECK-NOT: OpFunction` fires on `OpFunctionEnd` (present in every
     module) — use the specific token you mean, e.g. `CHECK-NOT: OpFunctionCall`.
   - unanchored `StructuredBuffer` matches inside `RWStructuredBuffer` —
     anchor the read-only spelling: `CHECK-DAG: {{^}}StructuredBuffer`.
     Prefer the most specific token, anchor with `{{^}}`, or include enough
     surrounding context to disambiguate.

4. **Plain `CHECK`/`CHECK-DAG` order must equal emission order.** Sequential
   `CHECK` lines must appear in the order the compiler emits them. Metal
   and C-family targets emit **callees before the entry point**; IR dumps
   emit passes top-to-bottom. If you are not certain of the order, use
   `CHECK-DAG` (order-independent) instead of guessing a sequence.

5. **Match the harness's default `-O0`.** slang-test compiles at `-O0`
   unless the directive says otherwise. Behavior that only happens with
   optimization — force-inlining folding a helper away, dead-code
   elimination, aggressive constant folding — does **not** occur at `-O0`.
   If the claim is "the helper is inlined / the call disappears", add
   `-O1` (or higher) to that directive; otherwise assert the un-optimized
   shape.

6. **Only assert a feature on a target that supports it.** Picking the
   wrong target makes the feature diagnose instead of emit, so the CHECK
   never matches. E.g. `String` is unsupported on the `cpp` (kernel)
   target (emits `E55213`) but works on `host-cpp`. If a target genuinely
   cannot express the claim, write a negative/diagnostic directive that
   pins the diagnostic, or record it in `## Untested claims` — **never**
   weaken the CHECK to force green.

7. **`DIAGNOSTIC_TEST`: annotate the compiler's _actual_ message, and use
   `non-exhaustive` deliberately.** Do not invent diagnostic wording —
   most diagnostics emit a **short + long message pair** at the same caret
   span, plus secondary notes (`candidate: ...`, `argument N does not
match: ...`, `see declaration of ...`). Rules:
   - Annotate the _actual_ text the compiler emits (a substring is fine),
     not a plausible-sounding guess. If you cannot be sure of the wording,
     assert the **error code** (`//CHECK: E39999`) which is stable.
   - Align the caret (`^`) to the reported column; a multi-caret span
     (`^^^^`) must cover the reported range.
   - Add `non-exhaustive` **only when** the compiler emits secondary
     diagnostics you are intentionally not annotating (candidate notes,
     etc.). Do **not** add it when every emitted diagnostic is already
     annotated — the harness rejects an unnecessary `non-exhaustive`. Do
     **not** omit it when unannotated diagnostics remain — exhaustive mode
     then fails.

8. **Pin only what the claim depends on.** Rules 1–7 ask whether a token
   is _volatile_. This one asks whether it is _relevant_. A token can be
   perfectly stable and still not belong in the CHECK, and pinning it
   makes the test fail on unrelated compiler changes that leave the claim
   true. Before pinning a token, ask: **if this token changed, would the
   anchored claim be false?** If no, wildcard it or leave it out.

   The recurring offenders are declaration specifiers and qualifiers
   sitting next to the thing under test — `__device__`, `__global__`,
   `__noinline__`, `inline`, `static`, `precise` — and decorations the
   claim never mentions.

   For a claim that `in` parameters are passed **by value**, the CUDA
   signature line is about the parameter list, not the specifiers:

   - ✅ `// CUDA: void readImplicit_{{[0-9]+}}(int val_{{[0-9]+}})`
   - ❌ `// CUDA: __device__ void readImplicit_{{[0-9]+}}(int val_{{[0-9]+}})`

   The second broke when `[noinline]` started emitting `__noinline__`
   between `__device__` and `void`. Every parameter was still passed by
   value, so the claim was untouched and only the scaffolding moved.

   This is not licence to loosen the token that _carries_ the claim. In
   that same test the `(int val_...)` shape — no `*`, no `&` — **is** the
   assertion and must stay tight. Loosen the scaffolding, never the
   subject. (Rule 6 forbids weakening a CHECK to force green; that is
   about the subject. This rule is about everything around it.)

**Bottom line:** keep patterns loose (`{{...}}`, `-DAG`, error codes,
opcodes) and structural. Ask two questions of every token you are tempted
to pin: "will codegen or the harness render this differently?" (rules 1–7)
and "does the anchored claim actually depend on it?" (rule 8). Loosen it
if the answer is yes to the first or no to the second.

If a claim is genuinely unobservable through any `slang-test`
directive even with full runner access (e.g., the claim is about a
C++ template pattern with no CLI surface), record it in the
`## Untested claims` table with the appropriate `Reason` tag. If the
claim is observable but the test would only be validatable in CI
(needs a GPU runner / DXC / nvrtc / etc.), still write the test —
CI validates it. The `gpu-*` Reason tags in `## Untested claims` are
used only when no test has been written for the claim yet; once a
test exists, the claim moves to `## Functional coverage`.

### Exercise every feasible back-end for target-dependent claims

A single test file may carry **multiple `//TEST` directives** (one per
line at the top). `slang-test` runs each independently; any failure
fails the file. Use a **distinct FileCheck prefix per target** so each
directive matches its own emitted text:

```slang
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry main -stage compute
//TEST:SIMPLE(filecheck=SPV):-target spirv-asm -entry main -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry main -stage compute
//TEST:SIMPLE(filecheck=WGSL):-target wgsl -entry main -stage compute
//TEST:SIMPLE(filecheck=CUDA):-target cuda -entry main -stage compute
// ...
//HLSL: ...
//SPV: ...
//METAL: ...
```

**Classify the claim first — the classification decides the back-end count:**

- **Target-independent** — resolved _before_ back-end codegen: lexing,
  preprocessing, parsing, name lookup, overload resolution, generic
  specialization _semantics_, constant-folded _values_, most
  diagnostics, AST shape. **One or two directives** (INTERPRET primary,
  or `COMPARE_COMPUTE` with `targets=cpu`). Adding more back-ends here just repeats
  identical pre-backend behavior — don't.

- **Target-dependent** — observable in emitted/generated code or in
  target-specific legalization / capability handling: codegen shape,
  intrinsic lowering, type / struct / matrix layout, resource binding,
  swizzles, capability gates, the emitted form of a construct.
  **Mandatory: add a `//TEST:SIMPLE(filecheck=<PREFIX>):-target <T>`
  directive for _every_ feasible text-emit target the claim is
  observable on** — `hlsl`, `glsl`, `spirv-asm`, `metal`, `wgsl`,
  `cuda`, `cpp`. This is where the suite earns its per-target
  regression coverage; a single-target test silently masks
  Metal / WGSL / CUDA / GLSL codegen bugs. Do **not** stop at HLSL +
  SPIR-V.

Pair with the functional check as usual (see § functional+emission): the
runtime _value_ stays on INTERPRET / `COMPARE_COMPUTE` with `targets=cpu`; the
emission fan-out is the per-target `SIMPLE` directives.

**When a target can't express the claim** (feature unsupported, needs a
capability the target lacks, or only diagnoses): do **not** force a
passing directive or weaken the `CHECK` to make it green. Either add a
negative / `requires-capability` directive that pins the diagnostic, or
record that target in `## Untested claims` with a reason
(`unsupported-on-target` / `gpu-*`).

Targets whose _downstream_ tool is absent locally (DXIL→dxc, CUDA
PTX→nvrtc, Metal→metallib, WGSL→tint) still emit **source** text that
FileCheck matches, so a `-target metal/wgsl/cuda/glsl/spirv-asm/hlsl`
emission directive runs locally without that tool; only genuinely
tool-gated steps are reported `ignored` (CI validates them).

#### Make functional tests back-end-portable (buffer output, not `printf`)

`printf` exists only on slangi (`INTERPRET`) and the CPU target; it is
**not** in the Metal or WGSL compute capability set, so a `printf`-based
shader fails to emit there (E36107) and contributes **zero**
Metal/WGSL coverage. When a target-dependent claim should also be
emitted on every back-end, write the result to an `RWStructuredBuffer`
and observe it with `COMPARE_COMPUTE`, not `printf`:

```slang
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=WGSL):-target wgsl -entry computeMain -stage compute
// ... one SIMPLE directive per feasible target ...
RWStructuredBuffer<int> outputBuffer;
[numthreads(1, 1, 1)]
void computeMain() { outputBuffer[0] = /* result */; }
// CHECK: /* expected value */
```

This single buffer-output shader is functional on CPU **and** emits on
all text targets. Keep a separate `INTERPRET` + `printf` companion only
when you specifically want slangi-VM value coverage (it has surfaced
real VM bugs). For a target-independent value claim, `printf`/INTERPRET
alone is still fine — don't rework it; the buffer form is for claims you
want exercised across back-ends.

### Pressure the compiler — boundary coverage is mandatory

**One smoke test per claim is the floor, not the ceiling.** For
every documented claim, instantiate the relevant boundary axes
below. Boundary tests carry `//META: intent=boundary`; stress
patterns carry `//META: intent=stress`. The lint rejects bundles
where the source doc touches a mandatory axis without at least one
matching test.

#### Mandatory axes

If the source doc claim mentions or implies any of these, the
bundle MUST include boundary tests for them:

**Integer types** (`int`, `uint`, `int8/16/32/64`, `uint8/16/32/64`):

- `0` (lower edge)
- documented `MIN` (e.g. `int(-2147483648)`, `int8(-128)`)
- documented `MAX` (e.g. `uint(0xFFFFFFFF)`, `int(2147483647)`)
- `MAX + 1` (overflow) — assert wrap for unsigned; assert documented
  behavior (UB / saturate / wrap) for signed
- literal too-large-for-type (negative test: documented error fires)

**Float types** (`float`, `double`, `half`):

- `0.0` and `-0.0` (distinct bit patterns)
- smallest positive normal
- smallest positive denormal / subnormal (if doc admits)
- largest finite
- `+inf`, `-inf`
- `NaN`
- a value that exposes documented rounding behavior

**Buffer / array / pointer access** (`RWStructuredBuffer`,
`ByteAddressBuffer`, `ConstantBuffer`, `ParameterBlock`,
`Texture*`, fixed-size array, runtime array, pointer types):

- index `0` (lower edge)
- index `N-1` where `N` is the buffer/array bound
- index `N` (one-past-end) — assert documented behavior (silent
  ignore / clamp / diagnostic / UB)
- index `-1` (negative — where signed; covers underflow)
- runtime-bounded vs static-bounded access
- zero-length buffer (where allowed)
- aliasing two refs to the same storage (write through one, read
  through another)

**Diagnostics** (any documented error / warning):

- one negative test per documented diagnostic code, citing the
  exact code (`E####`) and message text **verbatim** from
  "Suggested annotations".
- if the documented input has multiple shapes (expression-level
  vs declaration-level vs statement-level), test each shape.

#### Encouraged axes

These are not lint-enforced, but skip them only with a
`## Untested claims` rationale:

- **Vector / matrix**: 1-element / smallest documented dim, max
  documented dim, mixed-type construction, swizzle of length 1
  vs full.
- **Arrays**: empty (if allowed), `[1]`, max documented size.
- **Generics / variadics**: 0 type args, 1 arg, "many" args
  (>= 8), recursive instantiation depth `>= 3`, pack of length
  0 / 1 / N.
- **Control flow**: empty body, deeply nested (>= 5 levels),
  fall-through, dead code after return, unreachable, all-paths-
  diverge.

#### Pattern guidance

- **One boundary value per file.** `slang-test` reports failures
  per file; isolating each boundary makes the failure signal
  precise. Don't pack 5 boundaries into one `COMPARE_COMPUTE` test.
- **File naming reflects the boundary**:
  `add-uint32-max-overflow.slang`, `buffer-write-index-zero.slang`,
  `float-divide-by-positive-zero.slang`. Avoid generic names like
  `boundary-1.slang`.
- **`purpose` field names the exact boundary**: "Verifies
  `uint(MAX) + uint(1)` wraps to `0` per documented unsigned wrap
  semantics." Don't repurpose smoke-test purpose strings.
- Boundary tests anchor to the same doc claim as their parent
  smoke test (same `doc_ref`). They are not separate claims —
  they are additional probes of the same claim.

### Lessons captured from earlier bundles

#### `slangi` / INTERPRET quirks

- `slangi` printf does **not** support `%s`. For string-typed claims,
  use `//TEST:SIMPLE(filecheck=CHECK):-target cpp` and FileCheck the
  emitted C++ source for the string literal.
- Slang prefers **constructor-style casts** (`int('A')`) over C-style
  casts (`(int)'A'`) for char-to-int. The C-style form returns 0 in
  the interpreter.
- `static const int x = N;` at file scope, then read in `main`, is the
  cleanest pattern for asserting compile-time-known values without
  buffer plumbing.
- **`slangi` cannot instantiate `class`** — `class C { __init... } new C(...)`
  crashes the interpreter. Classes are also a host-side feature: a GPU
  shader kernel cannot allocate or use one, so never put a `class` in a
  compute shader or compile one for a GPU target (HLSL, GLSL, SPIR-V,
  Metal, WGSL, CUDA), except in a negative test of the diagnostic that
  rejects it. Observe class semantics with a CPU program instead:
  `//TEST:EXECUTABLE:` with an `export __extern_cpp int main()` that
  prints through `printf`, plus a `<test>.slang.expected` file holding
  the expected output (see `tests/cpu-program/class.slang`). For
  ref-accessor observations, use `-target hlsl` (or other text-emit).
- **Lambda direct-invocation fails under INTERPRET.**
  `let f = (int x) => ...; f(7)` does not execute on the interpreter.
  Use the `IFunc`-constrained helper idiom from
  `tests/language-feature/lambda/lambda-in-let.slang` if you need to
  exercise lambdas on `slangi`.
- **`throw` / `catch` are NOT correctly evaluated under INTERPRET**
  — the catch handler appears to fire even on the success path. Use
  `//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type`
  for exception semantics.
- **`slangi` cannot host `cbuffer` or non-const `static` module
  globals.** The interpreter rejects with
  `unsupported global inst for vm bytecode emit`. For module-scope
  values, use `static const` only; for `ConstantBuffer<T>` claims,
  switch to `//TEST:SIMPLE(filecheck=CHECK):-target hlsl`.

#### FileCheck pattern gotchas

- **`[[...]]` is a FileCheck regex-variable reference**, not literal
  text. Metal `[[kernel]]`, HLSL `[[vk::binding(...)]]`, and Vulkan
  semantic annotations in emitted code cannot be checked with a
  literal `[[kernel]]` pattern — FileCheck reports
  `undefined variable: kernel`. Use a bare substring (e.g. `kernel`)
  or escape the brackets.
- **DCE strips locally-unused code before SPIR-V emit** (and most
  other backends). To observe a computed value in emitted text, the
  value must escape — write it to an `RWStructuredBuffer` parameter,
  return it from an entry point, or use it in a side-effecting
  printf/atomic. A pure-internal computation is removed before the
  CHECK can see it.
- **Identifier mangling varies per target.** A Slang local `a` may
  appear as `a_0` in HLSL or `globalParams_0->a_0` after CUDA
  parameter-group lowering. A field loaded from a CUDA read-only
  buffer may instead appear inside `__ldg(&...->a_0)`. Use FileCheck
  wildcards like `a_{{[0-9]+}}` rather than literal `a_0`.
- **WGSL spells the unconditional loop header `loop`.** Structured
  loops lower to an unconditional header with the exit test as an
  early `break`; HLSL, GLSL, Metal, CUDA and C++ spell that header
  `for(;;)`, and WGSL spells it `loop` (only the header token
  differs). Anchor a WGSL header match, either as the whole line
  `{{^ *loop$}}` or as `loop` followed by a `-NEXT: {` check,
  because a bare `loop` also matches identifiers that contain it.
- **CUDA `__ldg` is memory-space-sensitive.** Top-level `uniform`
  values are fields of `SLANG_globalParams`, which CUDA emits in
  `__constant__` memory, so the immutable-load pass must leave those
  reads plain. `__ldg` lowers to `ld.global.nc` and is reserved for
  eligible global-memory reads such as `StructuredBuffer<T>` or
  `ConstantBuffer<T>` contents. Use one of those buffer types when a
  positive test needs to observe `__ldg`; use a top-level `uniform`
  with `CHECK-NOT: __ldg` when testing the exclusion.
- **Metal `[[buffer(N)]]` indices are positional**, not driven by
  `vk::binding(...)` or HLSL `register(uN)`. Two struct fields bound
  via `vk::binding(7)` and `vk::binding(3)` may still emit as
  `[[buffer(0)]]` and `[[buffer(1)]]` on Metal. Don't assert
  binding-driven indices on Metal.
- **`CHECK` directives on the same source line must appear in
  textual order** of the patterns they match. When multiple emit
  markers appear on one line (e.g. Metal
  `[[kernel]] ... [[thread_position_in_grid]] ... [[buffer(N)]]`),
  use `// CHECK-SAME:` for additional matches following the initial
  `// CHECK:`.
- **Default to `CHECK-DAG` for any test with more than one CHECK
  line.** FileCheck's plain `CHECK:` cursor advances monotonically:
  a `CHECK: error` followed by `CHECK: E30011` cannot match
  `error[E30011]: msg` (the second pattern's text is _behind_ the
  cursor after the first match). Use `CHECK-DAG:` for unordered
  matches, `CHECK:` only when source-text order is the property you
  are verifying. This single rule prevents the most common
  agent-generated FileCheck failure: ordered CHECKs against tokens
  the compiler emits on one line.
- **DIAGNOSTIC_TEST CHECK lines** without a caret are also
  unordered substring matches; the same `CHECK-DAG` discipline
  applies if you write multiple of them. With carets, position
  anchors the match — order between caret-anchored CHECKs is not
  enforced by the runner, but mixing caret-anchored and substring
  CHECKs against the same line is fragile; prefer caret-anchored.

#### Pipeline observation points — `-dump-ir` vs target emit vs `-dump-ir-after`

The Slang pipeline lowers a Slang program through several IR phases:
frontend lowering → generic specialization → SSA → optimization → **target
legalization** → final text emit. Different test claims are observable at
different points. Picking the wrong observation point is the single most
common cause of "the doc says X, my CHECK looks for X, the test fails."

**`-dump-ir`** prints the IR snapshot **before target legalization**.
What you see: opcodes that exist in the platform-neutral IR, decorations
attached in the frontend, generic specializations after monomorphization.
What you do **NOT** see: any opcode synthesized inside `slang-ir-legalize-*`
passes. That includes:

- OptiX-specific: `getOptiXPayloadRegister`, `setOptiXPayloadRegister`,
  `getOptiXSbtDataPointer`, `getOptiXRayPayloadPtr`,
  `getOptiXHitAttribute`. (Synthesized in `slang-ir-legalize-varying-params.cpp`.)
- SPIR-V-bindless: `SPIRVLoadDescriptorFromHeap`, `SPIRVResourceHeap`,
  `SPIRVSamplerHeap`, `SPIRVLoadTexelPointerFromHeap`. (Synthesized in
  SPIR-V target legalization.)
- Vulkan-RT: `GetVulkanRayTracingPayloadLocation`. (Synthesized in
  SPIR-V target legalization.)
- HLSL-DXR shape transforms run inside the HLSL legalizer.

When the IR-reference doc lists an opcode under a target-specific
section ("OptiX-side", "SPIR-V bindless", "Vulkan raytracing", etc.),
**do not anchor the test to `-dump-ir`** — the opcode is not in that
snapshot. Anchor it to the final text emit instead:

- For CUDA / OptiX: check `optixGetPayload_N(...)`, `optixSetPayload_N(...)`,
  `optixGetAttribute_N(...)` in the CUDA C++ text.
- For SPIR-V: check `OpCapability RuntimeDescriptorArray`,
  `__slang_resource_heap`, `OpCapability RayTracingKHR`,
  `OpDecorate %p Location N` in the SPIR-V assembly.
- For HLSL DXR: check the actual closesthit/anyhit signature in the
  emitted HLSL text.

**Target text emit** (`-target <text-target>` without `-dump-ir`) is
the right observation point for anything documented as "the compiler
emits …" — HLSL/GLSL/SPIRV-asm/Metal/WGSL/CUDA/CPP/Torch text. This is
also what users see, so it is the most stable contract.

**Combining `-dump-ir` with target emit** requires both
`-target <text-target>` and `-o -`. Without `-target` the compile
stops early, so there is no target-specific IR to observe.

Use `-o -`, never an absolute path. `slang-test` rejects an absolute
output path in a directive because it cannot be reproduced on the
other platforms the suite runs on — `/dev/null` has no Windows
spelling — and a directive that uses one fails to parse at all,
before the compiler runs. A relative path is allowed, but writes a
scratch file next to the test, so prefer `-o -` unless the test is
actually about the written artifact.

`-o -` does not mix the two outputs, because they never share a
stream: the `-dump-ir` dump is written to **stderr** and the target
text to **stdout**, and `slang-test` composes the FileCheck input as

```
result code = <n>
standard error = {
  <the IR dump>
}
standard output = {
  <the emitted target text>
}
```

so the target text always lands in a block *after* the entire IR
dump. An ordered `CHECK` / `CHECK-LABEL` / `CHECK-NEXT` anchored in
the IR dump is therefore unaffected by it. The one thing to keep in
mind: a `CHECK-NOT` or `CHECK-DAG` whose region runs to the end of
the input now also scans the emitted target text, so bound such a
directive with a following `CHECK-LABEL` when it is meant to cover
only the IR.

**Other -dump-ir hazards** that the agent must guard against:

- **Constant folding** collapses literal-arithmetic before IR can be
  observed. To observe `add(%a, %b)` in IR, pass operands as `uniform`
  function parameters (or read them from a buffer) rather than as
  literal integers. The same defense works against an emit-stage test
  for an optimization pass: see [Defeat the optimizer](#defeat-the-optimizer)
  below.
- **Trivial locals are eliminated** during initial lowering. The `var`
  opcode survives in IR when the local is a struct accessed by field
  address, but a plain `int x = a;` is collapsed.
- **Phase names for `-dump-ir-after`** — if you genuinely need a
  later snapshot (e.g. to observe what a specific IR pass produced),
  use `-dump-ir-after <passName>` and name the pass by the function
  name at a `SLANG_PASS` call site in `source/slang/slang-emit.cpp`
  (e.g. `specializeModule`; most pass implementations live under
  `source/slang/ir-passes/`).
  Beware: legalization passes that depend on the active target are
  internal; their snapshots are unstable across compiler revisions
  and tests anchored to them tend to bit-rot. Prefer the final text
  emit when available.

#### Defeat the optimizer

The compiler aggressively folds constants and DCEs unused values.
A test that uses literal inputs to verify an optimization pass or
emit behavior will often fail because the pass had nothing to do.

- **Use `uniform`-fed inputs** when the test is for an optimization
  pass or any IR-pass that operates on runtime values. Example: a
  test for `invertYOfPositionOutput` (negates Y under `-fvk-invert-y`)
  with the literal vertex `float4(0.0, 1.0, 0.0, 1.0)` will not see
  `OpFNegate` in the SPIR-V — the constant folder pre-computes the
  negation. Read the Y component from a `uniform float` instead.
- **Use entry-point parameters or dispatch IDs**, not module-scope
  literals, for any value the pass needs to see at runtime.
- **Sink intermediate values into an `RWStructuredBuffer`** so DCE
  cannot remove them.
- **Defeat compile-time literal recognition** when the value matters.
  Use thread/dispatch IDs or buffer-fed values as operands when the
  CHECK must observe a binary op rather than a folded constant.

#### Tests must compile cleanly first

A test that does not compile is not a CHECK failure — it is a
broken test. `verify` reports the compiler's error message; **fix
the compile failure before tuning any CHECK**. Common invalid-shader
pitfalls observed in earlier bundles:

- **`SV_Position` cannot decorate an array directly.** A geometry-
  shader input `triangle float4 verts[3] : SV_Position` rejects
  with E30701. Wrap each input vertex in a struct that carries the
  semantic, then pass an array of structs:
  ```slang
  struct GsInput { float4 position : SV_Position; }
  void main(triangle GsInput verts[3], ...) { ... }
  ```
  The same rule applies to `point`, `line`, and tessellation input
  patches.
- **`[raypayload]` on the payload struct is required** for HLSL DXR
  legalization passes (`legalizeEmptyRayPayloadsForHLSL`,
  `replaceLocationIntrinsicsWithRaytracingObject`) to fire. Without
  the decoration, the payload parameter is dropped during lowering
  and the closesthit/anyhit signature emits without it.
- **Entry-point stage capabilities are checked at type-check time.**
  If the core module excludes a target from the capability set for
  a given intrinsic (e.g. one declared only
  `[require(cpp_cuda_glsl_hlsl_spirv)]` excludes Metal and WGSL), the test
  rejects with E36107 before any emit happens. This is usually a
  doc-bug; see [Record a doc-gap](#record-a-doc-gap-when-the-doc-claims-a-surface-the-compiler-rejects)
  below.

#### Record a doc-gap when the doc claims a surface the compiler rejects

If `verify` shows the compiler rejecting the **input the doc
proposes** (E00017 "unknown command-line option", E36107
"unavailable features in entry point", and similar), the right
response is **not** to silently commit a failing test or shoehorn a
workaround. The right response is to record a `drift-from-source`
row in `## Doc gaps observed` in the bundle README, classified by
the controlled `Kind` vocabulary in this file. Examples of doc-bugs
we have already surfaced:

- The SPIR-V doc names `-validate-spirv` as the CLI flag enabling
  spirv-val; no such flag exists. Only `SLANG_RUN_SPIRV_VALIDATION`
  (env var) and `-skip-spirv-validation` are real surfaces.

Recording the doc-gap is more valuable than working around the
fabrication: the next doc regeneration consumes the row and fixes
the source-of-truth.

#### Use the real CLI flag spellings, not C++ enum names

The design docs occasionally use internal C++ enum names where the
user-visible surface is different. The agent must use the CLI
spelling — what `slangc -h` accepts — not the internal name.

Observed cases:

- `CUDAHeader` (C++) is `-target cuh` (CLI). Not `cuda-header`,
  which slangc rejects.
- `CUDASource` is `-target cuda`.
- `DXIL` is `-target dxil`; the assembly form is `-target dxil-asm`.
- `SPIRV` is `-target spirv`; the assembly form is `-target spirv-asm`.
- `HostCPP` is `-target host-cpp`; the executable form is
  `-target host-executable`.

When the doc names a target / option using a C++ enum or class
identifier, the test must still use the CLI spelling. If unsure,
run `./build/Release/bin/slangc -h` (or check
`source/slang/slang-options.cpp`).

Similarly, IR opcode names in `-dump-ir` output can differ between
the C++ class (`IRStreamOutputTypeDecoration`) and the dump-printer
name (`streamOutputTypeLayout`); when the test fails because the
expected substring isn't there, check the actual `-dump-ir` output
for the dump-printer spelling.

#### `DIAGNOSTIC_TEST` directive (for negative / "is rejected" claims)

- The `non-exhaustive` flag is an **argument** to the directive's
  argument list, not a directive prefix:
  `//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,non-exhaustive):` — not
  `//DIAGNOSTIC_TEST(non-exhaustive):SIMPLE(diag=CHECK):`.
- **Default to omitting `non-exhaustive`.** The runner errors with
  `Unnecessary 'non-exhaustive': All N diagnostic(s) were matched
by annotations` when the flag is set but every emitted diagnostic
  was matched — and this is the single most common cause of FAILED
  results during `verify`. Write your CHECK annotations, run
  `verify`, and add `non-exhaustive` **only** if the verify output
  shows unmatched diagnostics left over after your CHECKs consume
  the expected ones. Do not add it defensively.
- The runner sometimes emits **two diagnostics for a single
  user-visible error** — a short form and a span form (e.g. the
  span form repeats the same message with full type substitutions
  like `vector<int,3>`). When verify shows this, add `non-exhaustive`
  and match just the short form. Always copy the diagnostic text
  **verbatim** from the "Suggested annotations" output — even a
  single token mismatch (`entry point` vs `entrypoint`) will fail
  the test and waste an iteration round.
- The `//CHECK:` annotation must appear on the source line
  **immediately following** the offending source line — not several
  lines downstream. The matcher is position-based; placement matters.
- Type-mismatch diagnostics span a range (`^^^^`, multi-caret), not
  a single caret. Copy the exact width from "Suggested annotations".
- The runner's "Suggested annotations" output (when a test fails) is
  the **source of truth** for exact line + column positions. Hand-
  counting carets is unreliable; copy from suggested annotations.
- **Caret `^` placement** in `//CHECK:` requires the caret column to
  be `>= 10` (the `//CHECK:` prefix consumes columns 1–9). For tokens
  in columns 1–9, use the block-comment form: `/*CHECK: ... */`.
- **Some diagnostics attach to unexpected lines** (e.g. missing-return
  attaches to the function signature line, not the return statement).
  Look at the actual compiler output before placing annotations.

## Verify before committing

After you finish writing or editing tests, run:

```bash
python3 docs/generated/tests/_meta/regenerate.py lint <bundle>
python3 docs/generated/tests/_meta/regenerate.py verify <bundle>
```

`verify` runs `slang-test -test-dir docs/generated/tests` filtered to
the bundle and reports three buckets:

- **passed** — the directive ran and its CHECK patterns matched. Good.
- **ignored** — the runner doesn't have the backend the directive
  requested (`-target dxil` with no DXC, GPU APIs without a driver,
  Apple toolchain on Linux, etc.). The directive is still committed;
  CI's nightly job has those backends and will validate. Ignored is
  not a failure.
- **FAILED** — the directive ran and the CHECK patterns did not match,
  OR the diagnostic-test runner objected (e.g. `Unnecessary
'non-exhaustive'`, line-count mismatch, message-text mismatch).
  **Every FAILED test must be fixed before commit.**

The two most common causes of a FAILED result on first verify are:

1. **`DIAGNOSTIC_TEST` with `non-exhaustive` set when the compiler
   emits exactly the diagnostics you annotated.** The runner enforces
   "don't say there might be more diagnostics when there aren't" — see
   the [DIAGNOSTIC_TEST](#diagnostic_test-directive-for-negative--is-rejected-claims)
   section. Default to omitting the flag; only add it after a verify
   run shows leftover unmatched diagnostics.
2. **CHECK lines that don't match the actual output.** Often the
   compiler emits the same information in a slightly different form
   than you guessed (extra modifiers, different precision suffix,
   token reordered). Re-read `actual-output` from the verify output,
   then either edit the CHECK line to match what the compiler
   actually says, or rewrite the test to ask a question that has a
   stable answer.

If a test fails for a reason that looks like a real compiler bug (not
a test bug), file a finding (see
[`## Reporting suspected compiler bugs`](#reporting-suspected-compiler-bugs-findings)).
A finding lets you ship the bundle without the broken test; do not
ship a known-failing test just to "let CI flag it" — that pollutes
the failure signal.

For runners that have **none** of the backends a directive targets,
verify-ignored is the right answer; ship the test and CI validates
it. For runners that have **some** of the backends, the test runs
against the subset the runner does have; verify uses that subset.

### Suite-level expected failures

A test that fails because of a **filed compiler bug** (i.e. there is
a finding under `_meta/findings/filed/` and a tracking issue) should
be listed in `docs/generated/tests/_meta/expected-failures.txt` so
the nightly job stays green while the fix is in flight. Format:

```
# One path per line. Comments start with #.
# Always include the tracking issue link as a comment above the path.
# Remove the entry when the underlying bug is fixed.

# https://github.com/shader-slang/slang/issues/11375 — slangi VM constants OOB
docs/generated/tests/design/ast-reference/expressions/logic-and-short-circuit.slang
docs/generated/tests/design/ast-reference/expressions/logic-or-short-circuit.slang
```

`regenerate.py verify` honors this file: matching tests are reported
under a separate `expected-fail` bucket (not `FAILED`) and do not
count against the exit code. The nightly job's pass/fail gate is
**only** the unexpected-failure count.

This list is **only** for failures attributable to a filed compiler
bug (or a comparable cross-component issue with a tracking link).
It is not a place to park flaky tests, test-runner bugs, or
genuinely broken tests — those need real fixes, not silencing. A
line without a tracking-issue comment fails lint.

## Slang command line — quick reminders

- Slang uses **single-dash** multi-char options: `-target spirv`, not
  `--target spirv`. `-stage compute`, `-entry main`, `-o out.spv`.
- For SPIR-V text output use `-target spirv-asm`.
- The output of any test must FileCheck deterministically — avoid
  emitting timestamps, paths, or address-style values in the patterns
  you check against.

## Quality bar

- Every `.slang` file must compile under `slangc` at the target it
  declares. The lint pass cannot run `slangc` itself, but the operator
  spot-checks before `mark-fresh`. A test that fails to compile is
  considered broken and must be regenerated.
- Tests are independent: do not depend on filename ordering or on
  shared state from another file in the same bundle.
- No two tests should exercise the same claim with literally identical
  shader bodies. If two tests are aimed at the same anchor, they should
  differ in some meaningful axis (target, parameter shape, edge value).
- File names are kebab-case and end with `.slang`. They should be
  readable summaries of the test's purpose, e.g.
  `overload-prefer-specialized.slang`, not `test1.slang`.

## Hand-edits

The contract is that this bundle is fully reproducible from the source
doc + this prompt + the watched paths. If a human wants to "fix" a
test, the right move is to either:

1. file a prompt-improvement task against this prompt file, or
2. file a doc-improvement task against the bundle's `source_doc`, or
3. file a manifest-improvement task against
   `docs/generated/tests/_meta/manifest.yaml` (e.g. to add a `watched_path` or
   raise the size cap),

and then re-run regeneration. Hand-edited tests are an anti-pattern;
the lint pass flags any file whose `//META: generated=true` is paired
with a recent commit on the file that the operator cannot justify.

## Reporting suspected compiler bugs (findings)

While writing tests you may observe `slangc` doing something that looks
wrong: a segfault, a missing diagnostic that the doc claims should
fire, codegen that contradicts a cited claim, a regression versus an
older `slangc` revision. **Do not** open GitHub issues, attempt fixes,
or paste these observations into your scratch notes. Record a
structured **finding** instead. A separate triage pass (run by the
operator via `regenerate.py findings file`) reviews findings, edits
them as needed, and files the actionable ones.

When to write a finding:

- `slangc` crashes (SIGSEGV, internal compiler error, abort)
- A documented diagnostic does not fire on input that should trigger it
- A `DIAGNOSTIC_TEST` row in the catalog goes silent
- Generated code is observably wrong against the cited expectation
- A `//TEST` previously passing now fails after a `slangc` update

When **not** to write a finding:

- The doc claim itself seems wrong → record a doc gap in the bundle
  `README.md` under `## Doc gaps observed` instead
- Your test is malformed and `slangc` correctly rejects it → fix the test
- You are merely uncertain about expected behavior → re-read the doc;
  if still uncertain, record a doc gap, not a finding

### Where the finding lives

One YAML file per finding, named after the finding's `id`:

```
docs/generated/tests/_meta/findings/<id>.yaml
```

`<id>` is a kebab-case slug; pick something descriptive and unique,
e.g. `pipeline-04b-defer-lower-sigsegv`. The filename must match the
`id` field exactly (the lint pass enforces this). After the operator
files the finding as an issue, the file is moved to
`docs/generated/tests/_meta/findings/filed/`.

### Required fields

The full schema is at
`docs/generated/tests/_meta/schema/finding.schema.json`. Required:

```yaml
schema_version: 1
id: <kebab-case slug; matches filename>
bundle: <bundle key that surfaced the finding, e.g. pipeline/04b-pre-link-passes>
suspected_kind: sigsegv | wrong-diagnostic | wrong-codegen | regression | catalog-drift | doc-claim-overstated
observed_at: <ISO 8601 timestamp, UTC>
evidence:
  command: <exact slangc/slang-test invocation that triggers the failure>
  source_slang: <workspace-relative path to the .slang you were writing>
  observed_summary: <single line: what happened>
expected:
  claim: <one sentence stating the correct behavior>
  citation_kind: spec | sibling-test | older-slangc | doc
  citation: <path / commit ref / spec section pointing to the source of truth>
provenance:
  agent_model: <your model identifier>
  source_commit: <slangc git HEAD when observed>
  doc_anchor: <docs/generated/design/<file>.md#<section> the test was anchored to>
```

Optional (use when relevant):

```yaml
scope: spirv | hlsl | metal | wgsl | cuda | cpp | diagnostics | parser | ir | core-module
title: <explicit issue title, ≤80 chars; otherwise derived>
evidence:
  exit_code: <process exit code, e.g. 139 for SIGSEGV>
  stderr_tail: <last lines of stderr; single line, may include \n escapes>
agent_self_assessment:
  confidence: low | medium | high
  alternatives_considered:
    - <something you ruled out>
```

### What you must NOT do

- Do **not** call `gh` or otherwise file issues yourself.
- Do **not** attempt to minimize the repro. The operator does this
  during triage. Your `evidence.source_slang` points at the full
  `.slang` you were writing; that is enough — **as long as the command
  you record actually runs that file.**
- If the failure came from a _scratch variant_ rather than the file you
  are committing — a `/tmp` file, a one-off edit you did not keep —
  then `source_slang` alone will not reproduce it, and the scratch path
  will be gone by the time anyone triages. **Inline the exact failing
  source in `evidence.repro_source`.** `lint` warns when a command names
  a scratch path and no `repro_source` is given.

  This is not hypothetical bookkeeping. In one triage pass over 17
  findings, 7 could not be re-run at all for this reason, and 2 of those
  produced convincing _false_ "already fixed" results — substituting
  `source_slang` fed the compiler a different program, which failed for
  an unrelated reason that looked like the bug being gone. A finding that
  cannot be re-run cannot be filed, because nobody can confirm it still
  happens.

  Some inputs cannot ship as a test at all — a compiler crash, for
  instance. `repro_source` is exactly for those.

- Do **not** populate `evidence.minimized_repro` — that field is
  reserved for the operator.
- Do **not** speculate about the root cause. Stick to observation:
  what you ran, what the doc / spec / sibling test says should happen,
  what actually happened. No "this is probably in the specialization
  pass" hand-waving.
- Do **not** cite the design doc (`citation_kind: doc`) when a
  stronger source is available. The design docs are themselves
  LLM-generated; prefer the spec, an existing hand-written test under
  `tests/`, or output from an older `slangc` revision.
- Whatever you cite, **the citation must resolve**. For
  `citation_kind: doc`, the path must exist under `docs/`. For
  `citation_kind: sibling-test`, the path must exist under `tests/`.
  For `citation_kind: spec`, the path must exist under
  `external/spec/`. The lint pass rejects findings whose citation
  path is not present on disk — do not invent paths to support a
  claim. If you cannot ground the expected behavior in a real path,
  cite the bundle's `source_doc` (`citation_kind: doc`) and mark
  `agent_self_assessment.confidence: low`, or skip writing the
  finding entirely.

### Ground rule

A finding is **evidence**, not a conclusion. If you can't fill the
required fields honestly, don't write the finding — file a doc gap
or skip the test.
