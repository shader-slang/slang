---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:20:00Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: cde65665fc7833650e8e6cdc916f23ba7b0dd5d03970a9f0701c449c7449ac38
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Dependency Graph

This document captures the static link dependencies among the major
subsystems of the Slang source tree, derived from the
`slang_add_target(... LINK_WITH_PRIVATE ...)` and
`LINK_WITH_PUBLIC` clauses in the per-directory
[CMakeLists.txt](../../../../source) files. The granularity is
**subsystem level** (one node per `source/<subsystem>/`), not file
level; for the file-level inventory consult
[module-map.md](module-map.md).

The intended reader wants to predict what is at risk when changing a
subsystem.

## Edges (intra-project only)

External dependencies (`miniz`, `lz4_static`, `Threads::Threads`,
`unordered_dense`, `fast_float`, `SPIRV-Headers`, `SPIRV-Tools-opt`,
`SPIRV-Tools-link`, `SPIRV`, `glslang`, `libcmark-gfm`,
`${CMAKE_DL_LIBS}`) are omitted from the diagram to keep it focused on
internal structure. The notes per node below summarize the most
significant ones; they are not exhaustive.

```mermaid
flowchart TB
    coreLib[core]
    compilerCore[compiler-core]
    prelude[prelude]
    coreModule[slang-core-module]
    glslModule[slang-glsl-module]
    standardModules["standard-modules<br/>(no observed link edge)"]
    slangLib[slang]
    slangRecordReplay["slang-record-replay<br/>(folded into slang sources)"]
    slangc[slangc]
    slangDispatcher[slang-dispatcher]
    slangRt[slang-rt]
    slangLlvm["slang-llvm<br/>(no observed link edge)"]
    slangGlslang[slang-glslang]
    slangWasm[slang-wasm]
    monolithicModules["slang-monolithic-standard-module-library<br/>(optional)"]
    unattendedReporting["slang-unattended-error-reporting<br/>(MSVC, SLANG_IGNORE_ABORT_MSG)"]

    compilerCore --> coreLib
    coreModule --> coreLib
    coreModule -->|generated targets| slangLib
    glslModule --> coreLib

    slangLib --> coreLib
    slangLib --> prelude
    slangLib --> compilerCore
    slangLib --> coreModule
    slangLib -.->|source include| slangRecordReplay

    slangc --> coreLib
    slangc --> slangLib
    slangc -.->|REQUIRES, build order| glslModule

    slangDispatcher --> coreLib

    slangWasm --> slangLib
    slangWasm --> coreLib
    slangWasm --> compilerCore

    monolithicModules --> coreLib
```

Inside `source/slang/` the build also defines four generated-code
targets that the diagram deliberately does not show as separate
subsystems: `slang-fiddle-output` (FIDDLE-generated AST/IR support),
`slang-capability-defs` and `slang-capability-lookup` (the generated
capability tables), and `slang-lookup-tables` (generated SPIR-V and
similar lookups). They are declared in
[source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt)
and are consumed by `slang` and `slang-wasm`. They also explain the
`slang-core-module → slang` edge above: `source/slang-core-module/`
links `slang-capability-defs` and `slang-fiddle-output`, so it depends
on generated artefacts owned by `source/slang/` without linking `slang`.

Four subsystems present in [module-map.md](module-map.md) appear
above without ordinary `LINK_WITH_*` edges to the compiler:

- **`source/standard-modules/`** — its
  [CMakeLists.txt](../../../../source/standard-modules/CMakeLists.txt)
  only `configure_file`s a config header and adds subdirectories for the
  `neural`, `experimental`, `numerics`, `functional` and `raytracing`
  modules; it does not declare a link target of its own. The module
  products ship as standalone `.slang-module` files.
- **`source/slang-record-replay/`** — has no `CMakeLists.txt` of
  its own; the sources are pulled directly into `slang` (and into
  `slang-common-objects`) through `EXTRA_SOURCE_DIRS
  ${SLANG_RECORD_REPLAY_SYSTEM}`, set up in
  [source/slang/CMakeLists.txt lines
  198-213](../../../../source/slang/CMakeLists.txt) (dashed edge
  above). The inclusion is conditional on the `SLANG_ENABLE_RECORD_REPLAY`
  option (default `ON`, declared in the root
  [CMakeLists.txt](../../../../CMakeLists.txt) lines 249-253): when it
  is `OFF` the sources are omitted. `slang` also receives a
  `SLANG_ENABLE_RECORD_REPLAY=<0|1>` private compile definition
  (line 306).
- **`source/slang-llvm/`** — has no `CMakeLists.txt` of its own.
  `slang-llvm` is produced out-of-tree (or downloaded as a prebuilt
  binary controlled by `SLANG_SLANG_LLVM_FLAVOR` in the root
  [CMakeLists.txt](../../../../CMakeLists.txt), declared at line 486 and
  handled from line 502); no
  in-source target links against it directly.
- **`source/slang-unattended-error-reporting/`** — an `OBJECT` target
  ([CMakeLists.txt](../../../../source/slang-unattended-error-reporting/CMakeLists.txt))
  that exists only when `SLANG_IGNORE_ABORT_MSG` is on and the compiler
  is MSVC. No `LINK_WITH_*` clause names it: `slang_add_target` in
  [cmake/SlangTarget.cmake](../../../../cmake/SlangTarget.cmake) adds its
  object files to every executable, shared library, and module library
  it builds.

## Edge citations

Each solid edge in the diagram comes from a `LINK_WITH_PUBLIC` or
`LINK_WITH_PRIVATE` clause in the cited file.

| Edge | Cited CMakeLists.txt | Clause |
| --- | --- | --- |
| `compiler-core → core` | [source/compiler-core/CMakeLists.txt](../../../../source/compiler-core/CMakeLists.txt) | `LINK_WITH_PRIVATE core` |
| `core-module → core`, `core-module → slang` (generated targets) | [source/slang-core-module/CMakeLists.txt](../../../../source/slang-core-module/CMakeLists.txt) | `LINK_WITH_PRIVATE core slang-capability-defs slang-fiddle-output` |
| `glsl-module → core` | [source/slang-glsl-module/CMakeLists.txt](../../../../source/slang-glsl-module/CMakeLists.txt) | `LINK_WITH_PRIVATE core` |
| `slang → {core, prelude, compiler-core, core-module}`, plus the generated targets in `source/slang/` | [source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt) | The `slang_add_target(slang ... LINK_WITH_*)` clause near the bottom of the file; `prelude` is an object library of generated embeddings of the prelude headers ([prelude/CMakeLists.txt](../../../../prelude/CMakeLists.txt) lines 9-39), linked privately into the compiler |
| `slangc → core`, `slangc → slang` | [source/slangc/CMakeLists.txt](../../../../source/slangc/CMakeLists.txt) | `LINK_WITH_PRIVATE core slang Threads::Threads` plus the optional `REQUIRES` entries below |
| `monolithic-standard-module-library → core` | [source/slang-monolithic-standard-module-library/CMakeLists.txt](../../../../source/slang-monolithic-standard-module-library/CMakeLists.txt) | `LINK_WITH_PRIVATE core` on the `slang-standard-modules` `MODULE` target, built only with `SLANG_BUILD_MONOLITHIC_STANDARD_MODULE_LIBRARY`; `slang` loads it at run time instead of linking it |
| `slang-dispatcher → core` | [source/slang-dispatcher/CMakeLists.txt](../../../../source/slang-dispatcher/CMakeLists.txt) | `LINK_WITH_PRIVATE core` |
| `slang-wasm → {slang, core, compiler-core}`, plus the generated targets in `source/slang/` | [source/slang-wasm/CMakeLists.txt](../../../../source/slang-wasm/CMakeLists.txt) | `LINK_WITH_PRIVATE miniz lz4_static slang core compiler-core slang-capability-defs slang-capability-lookup slang-fiddle-output slang-lookup-tables` on the wasm target |

The dashed edge `slang -.-> slang-record-replay` is justified by the
source-list inclusion at
[source/slang/CMakeLists.txt lines
198-213](../../../../source/slang/CMakeLists.txt), not by a
`LINK_WITH_*` clause.

The dashed edge `slangc -.-> slang-glsl-module` is a `REQUIRES
slang-glsl-module` build-order dependency, present only when
`TARGET slang-glsl-module` exists; `slangc` likewise adds `REQUIRES
generate_core_module_cache` when that target exists
([source/slangc/CMakeLists.txt](../../../../source/slangc/CMakeLists.txt)
lines 1-11). Neither is a link edge.

External dependencies (visible in
[CMakeLists.txt](../../../../source/core/CMakeLists.txt) and friends but
not shown in the diagram):

- `coreLib` (`core`): `miniz`, `lz4_static`, `Threads::Threads`,
  `unordered_dense`, `${CMAKE_DL_LIBS}`, and — only when
  `SLANG_ENABLE_MIMALLOC` is set — `mimalloc-static`, linked `PUBLIC`
  together with a `PUBLIC SLANG_ENABLE_MIMALLOC=1` compile definition
  so dependents see the same allocator choice
  ([source/core/CMakeLists.txt](../../../../source/core/CMakeLists.txt)).
  Configuration fails if `mimalloc-static` is not available.
- `compilerCore` (`compiler-core`): `fast_float` (fast floating-point
  parsing), in addition to its internal `core` link; see the
  `LINK_WITH_PRIVATE core fast_float` clause in
  [source/compiler-core/CMakeLists.txt](../../../../source/compiler-core/CMakeLists.txt).
- `slangLib` (`slang`): `SPIRV-Headers::SPIRV-Headers` and
  `libcmark-gfm`; `slang-wasm`: `miniz` / `lz4_static`.
- `slang-rt`: `miniz`, `lz4_static`, `Threads`, `unordered_dense`,
  `${CMAKE_DL_LIBS}` — note the absence of any internal Slang library
  dependency. It still shares compiler source: its
  [CMakeLists.txt](../../../../source/slang-rt/CMakeLists.txt) passes
  `EXTRA_SOURCE_DIRS ${slang_SOURCE_DIR}/source/core`, which recompiles
  the `source/core/` sources into the runtime with
  `SLANG_RT_DYNAMIC_EXPORT` defined, and
  `INCLUDE_DIRECTORIES_PRIVATE ${slang_SOURCE_DIR}/source` so those
  sources resolve includes such as `#include "core/slang-basic.h"`.
- `slang-glslang`: `glslang`, `SPIRV`, `SPIRV-Tools-opt`,
  `SPIRV-Tools-link`, and, only when `SLANG_GLSLANG_USES_MIMALLOC` is
  set (computed in the root
  [CMakeLists.txt](../../../../CMakeLists.txt) at lines 740-753, ON only on
  Windows when `SPIRV-Tools-opt` links `mimalloc-static`), `mimalloc-static`
  with a `SLANG_GLSLANG_USES_MIMALLOC=1` definition. It also adds
  `${slang_SOURCE_DIR}/source` to its private include directories and
  uses `SKIP_SANITIZERS`. With `SLANG_USE_SYSTEM_GLSLANG` it locates
  `SPIRV/GlslangToSpv.h` with `find_path` (see
  [source/slang-glslang/CMakeLists.txt](../../../../source/slang-glslang/CMakeLists.txt)).
- `slang-lookup-tables`: `SPIRV-Headers`, in addition to `core`;
  `slang-capability-defs` links `core`, and `slang-capability-lookup`
  links `core` and `slang-capability-defs`.

## Notable invariants

The layering above implies several invariants. Each is justified by a
specific build file.

- **`source/core/` does not depend on any other internal subsystem.**
  Its `slang_add_target(... LINK_WITH_PRIVATE miniz lz4_static
  Threads::Threads ...)` block in
  [source/core/CMakeLists.txt](../../../../source/core/CMakeLists.txt)
  lists only external libraries.
- **`source/compiler-core/` may depend on `source/core/` but not on
  `source/slang/`.** The corresponding block in
  [source/compiler-core/CMakeLists.txt](../../../../source/compiler-core/CMakeLists.txt)
  contains `LINK_WITH_PRIVATE core` only.
- **`source/slang/` is the only subsystem that pulls in the
  AST/IR/emit/check sources.** The concrete source-owning target is
  `slang` itself in a non-embedded build, or `slang-common-objects` when
  `SLANG_EMBED_CORE_MODULE` is on and both library targets are declared
  `NO_SOURCE`
  ([source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt)).
  Every other binary that needs compilation services (such as `slangc`,
  [source/slangc/CMakeLists.txt](../../../../source/slangc/CMakeLists.txt))
  links against `slang`.
- **The capability subsystem is split into two libraries.**
  `slang-capability-defs` is the generated header library and
  `slang-capability-lookup` is the generated source library; the main
  `slang` target consumes both
  ([source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt)).
- **The core module is linked optionally.** The choice between
  `slang-embedded-core-module` and `slang-no-embedded-core-module` is
  controlled by the CMake option `SLANG_EMBED_CORE_MODULE` and
  expressed as a generator expression in
  [source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt).
  When the option is off *and* `SLANG_LIB_TYPE` is `SHARED`, the same
  file adds a `generate_core_module_cache` target that runs the
  `slang-core-module-cache` tool over the freshly linked library and the
  archive produced by `generate_core_module`
  (`core_module_archive_without_timestamp` in
  [source/slang-core-module/CMakeLists.txt](../../../../source/slang-core-module/CMakeLists.txt)),
  writing a `slang-core-module.bin` next to the library. This is a
  build-order dependency on a target under
  [tools/](../../../../tools), not a link edge; the library's on-disk
  timestamp becomes part of the cache's validity.
- **`slang-rt` does not depend on the compiler.** Its
  `LINK_WITH_PRIVATE` list contains no compiler internals.
- **`slang-glslang`'s exported surface is bounded by a file, not by
  the compiler's visibility settings.** `CXX_VISIBILITY_PRESET hidden`
  and `-Wl,--exclude-libs,ALL` hide the shim's own non-exported symbols
  and the statically linked dependencies' symbols respectively, but
  neither bounds the final export list. `slang-glslang.version-script`
  does, and is the single source of truth for the exported names
  ([source/slang-glslang/CMakeLists.txt](../../../../source/slang-glslang/CMakeLists.txt)).
  ELF consumes that file directly. On Apple the same CMake file parses
  the script's `global:` block at configure time and derives an
  `-exported_symbols_list` with the leading underscore ld64 expects, so
  `glslang_compile` becomes `_glslang_compile`; the parse
  `message(FATAL_ERROR)`s if it extracts no names or if anything other
  than the `name;` entries survives, so it cannot silently under-export.
  A new exported entry point must therefore be added to the version
  script as well as to the C++.
- **Public headers in [include/](../../../../include) must not include
  private headers from [source/](../../../../source).** The build
  exposes `${slang_SOURCE_DIR}/include` as the public include directory
  ([source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt)
  line 329), which is the observed public include boundary; the build
  does not enforce the no-private-includes rule itself.

## Cycles and known irregularities

No link-level cycles appear in the per-directory CMake files.

Three irregularities are worth knowing about. The first is that the
`slang` library reaches *upward* into the tools tree for headers:
[source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt)
adds `${slang_SOURCE_DIR}/tools` to `INCLUDE_DIRECTORIES_PRIVATE`, which
is what lets `slang-language-server.cpp` compile
`#include "platform/performance-counter.h"` from
[tools/platform/](../../../../tools/platform). No link edge accompanies
it — the header is used for its inline definitions — but it does mean
`tools/platform/` is not freely movable without touching the library.

The second is the lexeme definitions. `compiler-core` and `core` do not
link `slang-fiddle`, because `slang-fiddle` itself uses the lexer in
`compiler-core`. Instead the generated lexeme headers are checked in
under `generated/source/`, which
[source/core/CMakeLists.txt](../../../../source/core/CMakeLists.txt)
exposes as a public include directory, and the
`regenerate-lexeme-definitions` custom target in
[source/compiler-core/CMakeLists.txt](../../../../source/compiler-core/CMakeLists.txt)
refreshes them by running `slang-fiddle` on the three lexeme headers,
whose templates read
[lexeme-defs.lua](../../../../source/compiler-core/lexeme-defs.lua).
It is a manual step, not a link edge.

The third is the `slang-common-objects`
indirection in
[source/slang/CMakeLists.txt](../../../../source/slang/CMakeLists.txt):
when configured in some modes the same source files are compiled into
an object library and then re-linked into both
`slang-without-embedded-core-module` and the main `slang` library,
which lets the build ship a "compiler with no embedded core module"
generator alongside the user-facing `slang`.

## Where to go next

- For the file-level breakdown of each subsystem, see
  [module-map.md](module-map.md).
- For runtime data flow rather than build dependencies, follow the
  pipeline starting at [../pipeline/overview.md](../pipeline/overview.md).
