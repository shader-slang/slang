# Compiler measurement sequences

This document describes the current Windows harness and separates its implemented
measurement boundaries from pending diagnostic controls. See the [suite README](README.md)
for configuration, authored workloads, runtime quality gates and report generation.

## The same loader call, different compiler pipelines

All three paths in [native/compile.cpp](native/compile.cpp) explicitly call
`LoadLibraryA` with the selected compiler DLL path. The harness does not link one
compiler implicitly while dynamically loading another. `GetProcAddress` resolves
the required compiler entry points after loading.

| Step                    | Slang                                                                            | Direct CUDA / NVRTC                                                  | Direct HLSL / DXC                                             |
| ----------------------- | -------------------------------------------------------------------------------- | -------------------------------------------------------------------- | ------------------------------------------------------------- |
| Initial `dll_load`      | Load `slang-compiler.dll` and its normal dependencies                            | Load selected NVRTC DLL and its normal dependencies                  | Load selected `dxcompiler.dll` and its normal dependencies    |
| Explicit initialization | Create Slang global session; select downstream compiler paths                    | Resolve NVRTC entry points; no separate global-context creation call | Create `IDxcCompiler3`                                        |
| Fresh request           | Create session, load module, find entry point, compose and link                  | Create an NVRTC program from the authored CUDA source                | Create compile arguments and source buffer from authored HLSL |
| `code_generation`       | Call `getEntryPointCode`, including Slang output work and downstream compilation | Call `nvrtcCompileProgram`                                           | Call DXC `Compile`                                            |
| Finish                  | Copy output and release request objects                                          | Retrieve PTX and destroy program                                     | Retrieve DXIL and release request objects                     |

Slang's downstream compiler is loaded when first needed. Loading or lazy
initialization inside `getEntryPointCode` belongs to `code_generation`, not the
initial `dll_load` slice. Direct-reference compilation can also include lazy
initialization. These labels describe API intervals, not equivalent internal
operations: Slang global-session creation is not the same operation as constructing
a DXC compiler object.

CI pins DXC v1.10.2611. Its
[`ValidateAndAssembleToContainer`](https://github.com/microsoft/DirectXShaderCompiler/blob/v1.10.2611/tools/clang/tools/dxcompiler/dxcutil.cpp#L133)
calls the internal validator; compilation does not require the separate
`dxil.dll` shipped in the archive. Both Slang and direct HLSL compilation use
this same selected DXC library. An absent external validator mapping is therefore
expected for this version, not evidence that validation was skipped.

The separate profiling executable records loaded NVRTC-builtins and DXIL modules
after the API timer stops. CI requires the selected NVRTC-builtins DLL, and an
empty companion list for the pinned DXC. An empty configured list rejects
unexpected modules; an omitted configuration preserves legacy local behavior.
This is a post-call snapshot, not a trace of transient DLL loads. Requalify the
contract when changing the pinned compiler version. The lean executable contains
neither module enumeration nor the profiling clocks.

Loading a DLL maps an image and can involve dependencies, runtime initialization
and static constructors. It is not a simple measurement of file size divided by
disk bandwidth. A larger DLL can load faster. See Microsoft's
[LoadLibrary documentation](https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibrarya)
and [CRT initialization description](https://learn.microsoft.com/en-us/cpp/build/run-time-library-behavior?view=msvc-170).

## Multi-file source and binary modules

The `material_32` entry points use an authored library and shared helper file in
each language. Slang imports `material_library.slang`, which includes
`material_transforms.slangh`. CUDA and HLSL include the equivalent `.cuh` and
`.hlsli` files. Every staged file is hashed into the measurement contract;
changing a helper starts a separate history cohort.

The main source file is read before the API timer in all three paths. Loading
imports/includes happens inside the compiler request and therefore inside API
time. Slang receives the real source path and search directory, NVRTC receives
an include directory, and DXC receives an include directory and a fresh default
include handler on every request. DXC's resident context includes `IDxcUtils`
as well as `IDxcCompiler3`; its `request_create` phase covers the include handler.
Warm runs retain the compiler context, not a loaded user module or include handler.

CLI phase profiling copies the declared authored file inventory byte for byte,
including headers and nested imports, then uses compile-perf's prepared-input
mode. Compiler outputs and logs are not copied back into the input corpus.

Two additional Slang operations are measured separately:

| Operation       | Input                                         | Timed work                                                                                                     | Output          |
| --------------- | --------------------------------------------- | -------------------------------------------------------------------------------------------------------------- | --------------- |
| Library build   | Authored library and helper source            | Session creation, source-module load, `IModule::serialize`, output copy and request cleanup                    | `.slang-module` |
| Binary consumer | Authored entry point and the prebuilt library | Fresh session, binary-module import, entry-point composition/link, backend compilation and output copy/cleanup | PTX or DXIL     |

Both have process-cold and resident-context warm measurements, with fresh
requests and two untimed warmups. API time remains contained in command/service
time. Artifact writing and staging are outside API time. Library creation is
excluded from consumer time; no CUDA/HLSL ratio is assigned to these operations.
Separate instrumented runs report lifecycle slices, including `module_serialize`.

The consumer directory contains only the authored entry point and the binary
library, not the library source or helper. The producer's source files remain
available for compiler dependency validation. Untimed negative controls require
both a missing and a corrupt binary to produce module diagnostics rather than
falling back to source or crashing. Each artifact records its source and compiler
hashes; different releases or branches build their own artifacts. The suite
requires identical consumer/full-source target bytes before applying the existing
GPU validation to the consumer. A mismatch fails this stage and remains visible
in the raw record instead of being treated as an equivalent runtime measurement.

## Cold process and cold command

The following diagram illustrates one Slang-first pair. Each compiler invocation
has its own child process. PID A and PID B are illustrative, not captured IDs.

![Cold Compile measurement sequence](diagrams/cold-compile.png)

[Vector diagram](diagrams/cold-compile.svg) · [Editable Mermaid source](diagrams/cold-compile.mmd)

Cold command time encloses process startup, source-file reading, the API interval,
artifact/response writing, global-context teardown and process exit. Source-file
reading and artifact writing are outside the API clock. API time is contained in
command time: **never add API and command times together**.

Cold means a fresh process and compiler context. It does not mean cold Windows
file, image-trust or security caches. Separate PIDs prevent reuse of the previous
process's compiler objects, but do not reset system-wide cache state.

## Warm process and warm service

![Warm Compile measurement sequence](diagrams/warm-compile.png)

[Vector diagram](diagrams/warm-compile.svg) · [Editable Mermaid source](diagrams/warm-compile.mmd)

Slang retains the global session, DXC retains its compiler object, and NVRTC
retains its loaded library and process state. Each request creates fresh request
objects; Slang creates a fresh session and NVRTC a fresh program. Intentional
resident optimizations, such as a candidate's PCH reuse, can remain active.
Warm service time includes IPC and file I/O around the contained warm API time.

## Collection order and separate profiling

[measure.py](measure.py) alternates Slang/reference order across rounds and samples
for lean cold measurements. Warm services are initialized in alternating order,
receive two warmups each, and measured requests alternate between services.

The current lifecycle profiling order differs. For each workload/backend pair,
[suite.py](suite.py) collects Slang's cold samples and warm service samples first,
then the reference's cold samples and warm service samples. Each cold lifecycle
sample still launches a fresh process. Windows activity caused by earlier workers
can affect loading times. The default lifecycle collection still uses this fixed
order; the separate reversed-order diagnostic results below do not change those
historical samples.

`compare-profile.exe` uses separate instrumented runs. Its exclusive phase means
tile its own API mean; they are not rescaled to lean medians. Slang CLI phase
profiling uses additional fresh processes and explains `compileInner`, excluding
global-session creation outside that interval. Its detailed slices are not a
decomposition of the warm API samples. GPU execution is measured separately.

## Cache controls and their limits

| State                                 | Current behavior or available control                                                                                             |
| ------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| Process-local compiler state          | Fresh child for cold; deliberately retained child for warm                                                                        |
| NVRTC persistent backend output cache | `CUDA_CACHE_DISABLE=1` in lean and profiling compile children                                                                     |
| NVRTC PCH                             | Separate mechanism; output-cache disabling does not disable PCH. Record creation/reuse for PCH experiments                        |
| DXC result caching                    | Fresh requests; harness does not cache compilation results. CUDA settings do not control DXC internals                            |
| Windows caches                        | Not flushed by the suite; pre-run provenance reads can also warm file caches                                                      |
| GPU JIT/pipeline setup                | Outside compiler API timings and outside GPU dispatch timings; runtime children retain their separate inherited cache environment |

NVRTC also supports `--no-cache` for its backend cache and `NVRTC_DISABLE_PCH` for
PCH. These are different controls; disabling PCH would remove the warm reuse that
the PCH candidate is intended to measure. See the
[NVRTC 13.0 guide](https://docs.nvidia.com/cuda/archive/13.0.0/nvrtc/index.html).

Windows offers a privileged [file-cache flush API](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-setsystemfilecachesize)
and [RAMMap memory-list controls](https://learn.microsoft.com/en-us/shows/defrag-tools/6-rammap).
Neither establishes that all image-trust, security and persistent system state is
empty. No all-cache reset is implemented or claimed. A first-run-after-reboot
experiment must be labelled separately and alternate which compiler runs first
across reboots; it must not be presented as a guarantee that every cache is empty.

## Process-isolation and order controls

The separate 2026-12-06 diagnostic experiment completed 288 cold processes and
24 service processes across both backends and all six workloads. It records,
before the API timer:

- Child PID and process creation time, checked against the parent process handle.
- Request index and whether the child is in once or service mode.
- Whether initialization has occurred and the compiler library handle is populated.
- Whether the selected compiler, downstream compiler and Slang DLL are already mapped.

Cold samples must have request index zero, no initialized context and no relevant
DLL already mapped. Warm service controls must show the expected same-process
reuse. Deliberately preloaded-DLL controls must be rejected as cold. Reversing
Slang-first/reference-first order and comparing the existing profiling driver with
the diagnostic driver exposes both order effects and possible diagnostic effects.

The independent audit verified 312 distinct PID/creation-time pairs. All 168
diagnostic first requests had absent DLLs and uninitialized contexts, including
reference workers launched after Slang. All 48 later service requests showed
expected reuse. Four real preloaded-DLL controls and eight mislabeled warm
responses were rejected as cold. All generated targets matched the audited
baseline. This found no accidental in-process reuse in the tested paths.

A smaller cross-process effect remains. DXC DLL-load medians were 7.428 ms after
a Slang worker (54 samples) and 5.785 ms after another DXC worker (17 samples).
NVRTC medians were 8.363 and 8.407 ms respectively after Slang and NVRTC workers.
Thus reversing paired order also changes the immediately preceding worker. The
driver/order aggregates cannot be treated as pure diagnostic overhead. This is
evidence of an order-dependent loading effect, not proof of a particular Windows
cache or security mechanism. The much larger Slang load cost persisted in both
orders. Evidence, thin reference bars and the process diagram are in
`results/progress/cold-order.html` and `cold-order-audit.json`.

Explicitly matched DLL preconditioning is a separate control: precondition both
compiler paths in a fixed sequence before each fresh measured child, test both
conditioning sequences, and compare the existing and diagnostic drivers under
the same predecessor. It has not yet been added to the daily suite. Reversal
alone does not reset Windows caches. A conditioned run remains a fresh-process,
warm-OS experiment and must not be relabeled boot-cold.

That matched diagnostic control also completed on 2026-12-06. Each measured
child had two fresh conditioning workers using the same workload/backend:
Slang then reference, or reference then Slang. Both sequences were applied to
both measured compilers and to both profiling drivers over three rounds. The
audit verified all 864 process identities and outputs, including 576 conditioners
and 288 measured children. All 144 measured diagnostic children started with
absent DLLs and uninitialized contexts.

With the existing profiling driver, the mean of six workload DLL-load medians
was 5.786 ms for DXC when conditioning ended with DXC and 7.522 ms when it ended
with Slang. Corresponding Slang D3D DLL loads were 151.344 and 152.664 ms. NVRTC
loads were 8.233 and 8.363 ms. Matching the preceding sequence therefore confirms
a smaller order effect without removing the large Slang loading gap. The
diagnostic-driver controls show the same direction for DXC; they are reported
separately rather than assumed to have zero overhead. This diagnostic policy has
not replaced daily collection or rewritten historical samples. See
`results/progress/matched-preconditioning.html` and
`matched-preconditioning-audit.json` for both drivers and workload-level ranges.

## DLL trust investigation and signing

The local 2026-12-06 investigation found approximately 96–104 ms for Slang file
opens requesting execute access. In separate vendor-file controls:

| Execute-access file open             |      NVRTC |       DXC |
| ------------------------------------ | ---------: | --------: |
| Original valid signature             |   0.016 ms |  0.027 ms |
| Certificate-directory fields cleared | 108.789 ms | 80.250 ms |

These are **file-open diagnostics, not full `LoadLibrary` or compilation timings**.
Code/data sections were unchanged; modified copies were never mapped, loaded or
executed. Checksum-only controls retained valid signatures and stayed fast.
Additional controls retained certificate metadata but invalidated the signature
by changing one image byte; those opens also became slower. Local evidence is
recorded in `results/progress/native-loader-audit.json`,
`certificate-opens-audit.json` and `signature-integrity-audit.json`.

The results support image validity/trust affecting Windows file-open cost. They
do not identify the responsible Windows component, prove boot-cold behavior, or
show that signing Slang removes the delay. NVRTC/DXC are not using a different
loader API in this harness.

Authenticode signing is the relevant signing mechanism, not an image-trust header
flag. It requires a code-signing credential and a certificate chain accepted by
Windows. A self-signed certificate without an accepted trust chain does not supply
the same condition as the vendor signatures. See Microsoft's
[signing instructions](https://learn.microsoft.com/en-us/windows/win32/seccrypto/using-signtool-to-sign-a-file)
and [signature verification policy](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool).

The proposed Slang control uses an isolated copy of the exact measured DLL, signs
it through an authorized signing service/certificate, verifies the signature and
unchanged executable sections, and compares file-open, full DLL-load and complete
cold API times in both orders. Record distinct whole-file hashes because signing
changes the artifact. A different signed Slang build would be useful evidence but
would not isolate signing as the only changed variable. A valid signature is not
a promise of a particular loader speedup.

For a machine-local diagnostic, an explicitly authorized alternative is a
short-lived self-signed code-signing certificate whose public certificate is
trusted in the current user's root store. Verify that Windows actually reports
the signed DLL as valid; creating signature bytes alone is insufficient. Keep the
private key non-exportable, preserve the original compiler, and remove only the
experiment's certificate and key after measurement. This changes local trust
state, so it must run outside other measurement windows. It does not disable
security checks or establish trust on another machine. A locally valid signature
may still receive different treatment from an established vendor's signature.

The 2026-12-06 local signing control completed six alternating rounds on the
same pinned `e58bf3be4` DLL: 168 fresh processes, including 144 cold API compiles.
Windows reported `Valid` before and after timing; signing changed only PE signing
metadata and all compiled outputs matched the unsigned baseline. Results:

| Boundary                                                |   Unsigned | Locally signed |
| ------------------------------------------------------- | ---------: | -------------: |
| Native execute-access open, median first open per child | 107.488 ms |      68.800 ms |
| Full `LoadLibrary`, median                              | 151.314 ms |     106.563 ms |
| CUDA cold API, mean of six workload medians             | 364.685 ms |     318.966 ms |
| D3D12 cold API, mean of six workload medians            | 279.808 ms |     240.316 ms |

All 72 paired cold API comparisons favored the signed copy. This is a partial
loading improvement, not elimination of the vendor loading gap or proof of its
responsible Windows component. OS caches were not flushed; verification and
provenance hashing occurred before timing. These instrumented samples remain
separate from lean comparison histories. No warm-compile or GPU-runtime benefit
was measured. The temporary root trust and private key were removed afterward;
the retained signed artifact is no longer trusted by that temporary root.
Evidence and stacked phase graphs: `results/progress/local-signing.html` and
`results/progress/local-signing-audit.json`.
