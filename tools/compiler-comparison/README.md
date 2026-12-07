# CUDA/HLSL compiler comparisons

A focused Windows suite for tracking Slang against equivalent CUDA/NVRTC and
HLSL/DXC implementations. Six fixed cases cover indexed local arrays, nested
loops, and material specialization. Each has editable shader entry files under
`shaders/<case>/`: `main.slang`, `reference.cu`, and `reference.hlsl`.
`material_32` imports an authored Slang library with a shared helper header;
its CUDA and HLSL implementations include equivalent library/helper headers.
The suite also measures building and reusing that Slang binary module, separately
from the full-source vendor comparison. No runtime cases are added.
No benchmark shader source is generated. There are no ray-tracing workloads,
Vulkan references, optimized-reference searches, or service dependencies.

## Local run

Build the standalone harness against the Slang package being measured. This does
not build Slang. Use the same RHI source revision for daily and release runs.
Use a separate pinned RHI checkout: ordinary submodule initialization selects the
parent repository's gitlink, which can differ from the comparison revision.
The commands below select the same RHI revision as CI and initialize its dependencies.

```powershell
git clone https://github.com/shader-slang/slang-rhi.git C:/perf-deps/slang-rhi
git -C C:/perf-deps/slang-rhi checkout --detach b856e6350ea09f63a16a6c7497faa1d741fdd735
git -C C:/perf-deps/slang-rhi submodule update --init --recursive
cmake -S tools/compiler-comparison -B tools/compiler-comparison/build -A x64 `
  -DSLANG_ROOT=C:/slang-packages/2026.19 -DDXC_ROOT=C:/VulkanSDK/1.4.357.0 `
  -DSLANG_RHI_SOURCE_DIR=C:/perf-deps/slang-rhi
cmake --build tools/compiler-comparison/build --config Release
```

CUDA headers are read from `CUDA_PATH`, or set `-DCUDA_ROOT=<toolkit>`.
Copy `config.example.json` to `local.json` alongside it and set your package,
compiler-library paths and actual GPU driver version. Paths are relative to the
configuration file, unless absolute. The default architecture is 89 (RTX 4090);
set the appropriate CUDA architecture when using another GPU.

```powershell
python tools/compiler-comparison/suite.py run `
  --config tools/compiler-comparison/local.json --label my-local-run
python tools/compiler-comparison/suite.py report
```

Open `tools/compiler-comparison/results/compiler-comparison/index.html` in a
browser. Its landing page opens on the newest recorded daily ToT run (or a local
ToT baseline when daily data is absent). It shows cold and warm API compilation
together as geometric means against NVRTC and DXC, with paired workload coverage.
Release and previous runs are secondary views. Both cold and warm stacked
API phase bars use separate instrumented arithmetic means so the slices remain
additive; they are not the geometric means in the comparison table.

Each workload has separate `<case>-cuda.html` and `<case>-d3d12.html` pages for
NVRTC and DXC. A page shows the latest recorded ToT's cold/warm compile medians
and conditioned GPU runtime first, then daily and release history, and
the ToT's detailed phase stacks. These are static pages with no selectors or
tabs. Histories with different measurement contracts remain separate. The suite
measures one conditioned GPU runtime, not separate cold/warm GPU timings.

Local fix candidates are excluded from the landing page and workload histories.
Only a local run labeled `tot-baseline-*` or `current-baseline-*` can supply the
ToT fallback when no daily run exists. Keep experimental comparisons in separate
investigation reports.

For `material_32`, workload pages also show cold/warm API library-build and
binary-consumer times, their daily/release histories and separate API phase
profiles. `module.json` names the authored library and its `.slang-module`
artifact. Each selected compiler builds its own artifact; release backfills
never reuse a different compiler version's serialization. Missing/corrupt
module controls must fail, and the consumer target must match the full-source
target byte for byte before its GPU validation is reused. Module metrics are
archived and exported to BenchView with distinct `compile.module.*` IDs; they
do not contribute to the vendor ratios or landing-page geometric means.

Raw JSON links retain samples, dispersion, loaded-library paths and artifact
hashes. Detailed validation tables are not rendered in the normal report;
quality checks still withhold unqualified runtime pairs. API lifecycle phase
means and CLI compileInner median-derived slices are separately labeled because
their measurement boundaries differ. The workload pages work without JavaScript and offline;
the landing page uses JavaScript only to switch between archived runs. The older
`<case>.html` addresses remain link pages to the two compiler comparisons.
Use `--results <directory>` on every command to choose another local results root.

The default workload dimensions are fixed: 2,097,152 elements, with per-case
batches specified in `suite.DEFAULTS`. Both implementations use the same batch.
Each runtime process performs three warmup batches, checks every output against
CPU expectations, and then executes the same kernel batches for at least one
second of accumulated GPU timestamp duration immediately before sampling. The
CPU check can otherwise leave the GPU idle long enough to change timing behavior.
This fixed warmup budget applies equally to Slang and reference binaries; it does
not stop based on favorable timing or discard samples. The final CPU check remains
after all timed samples. Conditioning and its wall-time overhead are excluded from
GPU samples and compiler timings.

Results record `runtime_policy`, actual conditioning GPU/wall duration, and batch
count. Collection rejects an older runner or incomplete conditioning. The policy
forms part of the history comparison contract, so older runtime results stay in
separate cohorts. Existing quality checks still apply; conditioning does not prove
that every GPU or driver will be stable. A three-round, six-case, two-backend suite
has 72 runtime processes and therefore adds at least 72 seconds of GPU warmup.

GPU samples require at least 20 ms for each round's median batch, at most 5%
relative MAD both within every round and across pooled samples, and at most 5%
spread between fresh-process round medians. Configure the latter independently
with `max_round_spread`. Spread is `(max − min) / median` of the round medians.
For example, medians of 45, 45 and 48 µs have zero pooled MAD but 6.7% spread:
the majority must not hide a different process-level result. Raw measurements
retain the round samples needed to inspect spread and each round's median/MAD.

Unstable/short samples remain archived but leave gaps in both runtime series
and no Slang/reference runtime ratio is reported. Compile measurements remain
available. Historical quality is reassessed from the raw round samples under
the recorded configuration limits; archived JSON and original collection flags are unchanged.
Missing round samples cannot establish stability. These quality gates are not
regression thresholds or proof of a performance change. Change dimensions explicitly in the
config when tuning another machine; the report starts a separate comparison
contract instead of joining incompatible points.

## What is compared

- Slang source to PTX versus CUDA C++ source to PTX through NVRTC.
- Slang source to DXIL versus HLSL source to DXIL through DXC.
- Execution of those exact binaries with the same RHI, GPU, input data, bindings,
  dispatch dimensions and timestamp boundaries.

This is an equivalent-algorithm comparison, not identical frontend work. The
material Slang shaders use interfaces/generics; the CUDA/HLSL references flatten
those abstractions into equivalent arithmetic. References are not claimed to be
optimal hardware performance targets. All outputs are independently checked
against CPU expectations before and after runtime sampling. A private one-entry
RHI cache supplies the selected binary, using Slang only for matching reflection;
cache misses fail rather than recompiling silently.

Both paths use FP32, 64-thread groups, maximum optimization, the same CUDA
architecture, and row-major defaults. DXIL uses compute shader model 6.6, HLSL
2021, enabled 16-bit types and suppressed downstream warnings. CUDA uses C++17,
default non-fast-math semantics with FMA contraction enabled, and suppressed
warnings. The direct-reference options were checked against the NVRTC/DXC
downstream drivers in Slang 2026.18 through 2026.23. When adding a release with a different downstream
policy, audit that policy rather than silently treating changed semantics as
comparable. CPU validation uses a relative/absolute floating-point tolerance,
not bit equality between languages.

Slang and references receive pinned NVRTC/DXC paths. The separate profiling
process reports actual loaded modules; collection rejects a different compiler
or downstream DLL. Compiler imports are dynamically loaded in the common harness,
not linked/preloaded selectively. Generated PTX architecture is checked, and
cold/warm output hashes must agree. RHI must report the same Slang version as the
selected package. Hardware, driver, source, reference-library, dimensions, harness
and phase-schema changes split history; Slang version changes do not.

## Compile boundaries and phase attribution

See [measurement sequences](MEASUREMENTS.md) for cold/warm loading diagrams,
collection order, cache boundaries, and the Windows DLL trust investigation.

New runs use result schema 2 and `compiler_cache_policy: "disabled"`. Every
lean compilation, API lifecycle profile and separate CLI phase-profile child
receives `CUDA_CACHE_DISABLE=1`. This disables NVRTC persistent backend caching;
it does not flush OS caches or remove intentional resident compiler state in
warm services. Both Slang and reference paths receive the same environment.
DXC uses fresh compile requests with no application result cache; the CUDA
setting is not claimed to control DXC internals.

GPU runtime children retain the original environment, independently of this
compiler setting. Results record the effective compiler mechanism and inherited
runtime cache setting. Schema 1 results are labelled
`legacy/default-or-unrecorded` and never connected to schema 2 cache-policy
series. Earlier process-cold CUDA measurements may have hit a persistent cache;
they must not be interpreted as uncached compiler throughput.

Lean comparisons use `compare-compile.exe`, without per-phase clocks or optional
compiler performance logging. Successful diagnostic text is not copied/printed.

| Metric       | Boundary                                                                                                                          |
| ------------ | --------------------------------------------------------------------------------------------------------------------------------- |
| Cold API     | Fresh process: DLL load, compiler-context initialization, fresh request, compilation, copied PTX/DXIL output and request cleanup. |
| Warm API     | Resident compiler context after two warmups: fresh session/program/request through output copying and request cleanup.            |
| Cold command | Parent process wall time around one harness invocation, including file I/O, startup and teardown.                                 |
| Warm service | Parent wall time around one resident-harness request, including IPC and file I/O.                                                 |

API time is contained in command/service time; never add them. These are harness
boundaries, not stock `slangc`, `nvcc` or `dxc` executable timings. Cold means
process/context cold. OS caches are not flushed. GPU JIT, pipeline setup and GPU
execution are outside compiler clocks. GPU timing covers a serialized batch of
dispatches divided by batch size; it excludes compilation, uploads and validation.

`compare-profile.exe` is a separate build of the same driver with phase clocks
compiled in. Slang, NVRTC and DXC are profiled separately from lean comparisons.
The API lifecycle stacks show DLL loading, explicit context/session/program
creation, module loading, composition, linking, code generation, output copying,
request cleanup, and a measured residual. Some libraries initialize lazily inside
program creation or compilation; labels name measured API boundaries, not guessed
internal activity. Slang's code-generation call includes downstream compilation.

For direct NVRTC/DXC, the compile-call slice includes the vendor frontend,
optimization and emission, plus any initialization performed inside that call.
It is not a backend-only measurement. Context/program creation and output/cleanup
are still counted even when their bars are too small to see. Slang global-session
creation and DXC compiler-object creation are different internal operations;
compare complete API totals instead of treating those slices as equivalent work.

Each lifecycle sample's exclusive slices tile its measured API interval. Stacks
use arithmetic means so they still tile the mean total; they are not rescaled to
lean medians. `other` includes bookkeeping and profiler overhead. Global-context
teardown is outside the API boundary and inside cold command time.

A third, separate Slang CLI pass requests detailed compiler timers (coarse fallback
is labeled). Its stack reuses compile-perf's exclusive phase buckets and colors.
It explains `compileInner`; initialization outside that interval is not included.
These CLI slices, API lifecycle stacks and lean totals are different observations;
they must not be added together. API lifecycle profiling binaries must hash identically to the
corresponding lean outputs. The CLI timer pass uses a separate compilation path.

Every CLI timer sample starts a new process and measures its first compilation.
The CLI warmup runs in another process; it does not retain a global session or
downstream compiler for the measured samples. Consequently, `compileInner` can
exceed the complete warm API time even though it excludes DLL loading and global
session creation. Compare it with the first-compilation portion of cold API.
It is not a detailed decomposition of a warm API sample.

## Daily tracking and release backfills

For a daily job, build Slang and both harnesses for the desired commit, record the
actual 40-character compiler commit in `slang_revision` in the machine config,
and invoke:

```powershell
python tools/compiler-comparison/suite.py run --config machine.json `
  --kind daily --label (Get-Date -AsUTC -Format yyyy-MM-dd) --results C:/perf-local
```

The same command can be called by CI or a host scheduler. Local runs use
`--kind local` and do not masquerade as daily ToT runs.

The integration in `.github/workflows/nightly-mdl-perf-test.yml` runs comparison
collection serially after the existing compile-perf measurements on the same
05:00 UTC schedule. Preparation builds the harness before any timings, pins RHI,
NVRTC 13.0 and DXC v1.10.2611, and records the actual GPU and supported CUDA
architecture. The `compiler-comparison` input can disable it; complexity sweeps
skip it. `suite-ref` checkouts include both suites so main-release backfills can
use the current harness against an older Slang build.

Before enabling this on a runner, qualify it with `publish=false`,
`compiler-comparison=true`, and `notify-slack=false`. This keeps observations,
reports and BenchView staging in run artifacts without pushing results or
creating the host collector's ready marker. Verify CUDA and D3D12 execution and
the unchanged runtime quality gates on that GPU; a runner label or architecture
query alone does not establish those properties. The workflow retains comparison
failures as artifacts and lets existing compile-perf publication finish.

With publication enabled, comparison JSON uses the normal `slang-compile-perf`
push, pages share its `analysis/` tree, and comparison BenchView data is merged
before the existing exporter writes its single ready marker. Local archive and
export commands below still require no remote services.

Release backfills use the same suite and fixed reference tools. Build the harness
in a separate directory for each release package with `-DSLANG_ROOT=<package>`;
keep RHI and GPU settings fixed. Each config names that release's harnesses and
package. Existing `tools/compile-perf/fetch_releases.py` can fetch packages; package
selection/download is deliberately separate from measurement.

Create a matrix such as:

```json
[
  { "release": "v2026.18", "config": "release-2026.18.json" },
  { "release": "v2026.19", "config": "release-2026.19.json" }
]
```

```powershell
python tools/compiler-comparison/suite.py backfill --matrix releases.json --results C:/perf-local
```

Main release tags are required; patch tags are excluded. The reported compiler
version must match the release label. Unsupported old compilers fail explicitly;
other matrix entries still run. Daily and release histories are shown separately,
with the latest 30 daily labels and last five main releases. Every attempt has a
unique directory. Failed latest attempts stay visible instead of falling back to
older successful results.

## Store in slang-compile-perf later

Local archives live under `compiler-comparison/<kind>/<label>/<attempt>/` and
include binaries/logs for investigation. The JSON is self-contained for rendering.
To stage observations in an existing `slang-compile-perf` checkout later:

```powershell
python tools/compiler-comparison/archive.py --source C:/perf-local `
  --destination C:/work/slang-compile-perf `
  --report-directory C:/work/slang-compile-perf/analysis
```

This copies immutable result JSON under `compiler-comparison/` and generates a
self-contained report, including raw JSON links, under
`analysis/compiler-comparison/`. The results repository ignores `analysis/` on
its data branch; its normal Pages publication deploys that directory separately.
Omit `--report-directory` to render beside the JSON for a standalone local archive.
The export excludes local binaries, intermediate files and machine
configuration files. Identical replay is accepted; conflicting attempts are
rejected. It neither commits nor pushes. CI can commit that directory through the
results repository's normal publication workflow when enabled. No credentials or
remote writes are needed for local runs.

## BenchView staging

Use the existing compile-perf host collector to publish comparisons. First stage
one measured attempt into a new JSON path:

```powershell
python tools/compiler-comparison/benchview_export.py --results C:/perf-local/compiler-comparison/daily/2026-12-01/attempt/results.json --os Windows --execution-id comparison-job-1 --output C:/perf-local/benchview-staging/comparison-job-1.json
```

This command performs no network submission and writes no `submissions.ready`
marker. Pass its output to the normal `tools/compile-perf/benchview.py` invocation
with `--comparison-export C:/perf-local/benchview-staging/comparison-job-1.json`.
That exporter combines the payloads before writing its single final ready marker.
Do not append comparisons to a bundle that the host collector can already consume.
Invalid or oversized comparison bundles produce a warning and remain available
for retry; valid compile-perf results still publish. Use a fresh staging filename
for each execution so a failed collection cannot accidentally publish old results.

Large sample configurations are allowed locally. Evidence objects above BenchView's
256 KiB inline limit are represented by their canonical JSON SHA-256 and byte count;
the full evidence stays in the archived `results.json`. Exported metric distributions
retain every raw sample. The host collector's separate 8 MiB total bundle limit still
applies; a bundle exceeding it is rejected explicitly, never truncated or sampled down.

The recorded `config.slang_revision` must be a full compiler commit SHA, including
for releases. Resolve release provenance from the matching release/tag, not the
checkout running the exporter. The attempt's `created` timestamp supplies the
observation time; file modification times and export time are not substituted.
Daily, release and local runs remain separate, as do backend, implementation and
the existing comparison contract. Missing provenance is rejected for measurements.
A preflight failure with no measured rows can emit a collection-only failure without
inventing compiler or machine identity.

Each workload exports cold/warm API and cold-command/warm-service samples. API
time is contained in command/service wall time; these intervals are never added.
Slang's separately instrumented CLI `compileInner` metric gets a stacked phase
breakdown using the existing compile-perf allocation model. These slices are
never attached to lean API measurements. Unaligned phase samples omit the stack
while retaining the separately measured CLI total.

Compile and runtime observations share the workload ID but have distinct
measurement dimensions. If either implementation fails runtime quality, both
GPU series are withheld and reported as failed while valid compile metrics remain
available. Raw evidence is retained in source artifacts. An incomplete collection
also emits a collection failure listing missing cases; it does not invent their
hardware identity or timing values. The adapter itself performs no scheduling
or remote submission; the nightly workflow owns those steps.

## Verification

CI uses 16,777,216 elements and 512 dispatches per batch for `material_8`, so
each dispatch does more GPU work and depends less on repeated host submission.
`material_32` uses 1,024 dispatches to clear the minimum batch duration on RTX 5090.
Local configurations can use `elements_by_case` to override the default element
count for an existing case. Actual element counts and batch sizes are recorded
per result and split incompatible comparison histories. Runtime timestamps include
CUDA parameter copies and gaps between dispatches; they exclude input buffer
uploads, compilation, JIT and CPU validation. The 20 ms batch and 5% quality gates
apply to both implementations.

CI records the compile-perf CPU fingerprint and the NVIDIA GPU UUID in each
comparison result. These form the hardware identity used for history grouping
and BenchView; the observed guest hostname remains available as provenance.
Renaming an otherwise identical CI guest does not start a new history. CPU/GPU,
driver, toolchain and measurement-contract changes remain separate. Historical
results without this identity retain their original grouping; no hardware
identity is inferred for them. One-off CI runs also archive compile-perf metadata
without registering tracking or publishing results.

CUDA architecture selection uses the measured Slang compiler's capability vocabulary.
An untimed discovery process selects the same option for API and CLI profiling:
the named capability when available, otherwise an explicit NVRTC architecture argument.
This supports targets such as RTX 5090 (`compute_120`) before Slang names their
capabilities. It does not enable Slang language features that require a newer
capability. Both Slang and reference PTX must name the requested target before
any GPU measurement. Older releases that cannot honor the downstream override
remain failed, archived attempts; they never fall back to a different target.

```powershell
python -m unittest discover -s tools/compiler-comparison -p 'test_*.py'
```

CPU-only tests cover contract changes, phase/lean protocol separation, failed
attempt publication, release matrices and authored-source coverage. Actual GPU
coverage requires a successful collection on the requested backend.

Collection checkpoints completed compile, runtime and profiling stages separately.
A later failure retains earlier samples and its stage error, and independent stages
and cases continue. The attempt remains incomplete and the command exits nonzero.
Compile comparisons require matching targets; absent or failed GPU qualification
withholds both runtime series. Reaching the finite 10,000-batch conditioning limit
emits a runtime record without timed samples; the 1,000 ms requirement is unchanged.
Partial attempts can display completed compile stages but never substitute an older
successful attempt for the same label.
