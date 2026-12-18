---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:05:00Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 2c89d4ee6cba96d4ad4e0d4782d01f9167a04acd21437b601539b8f07de23bec
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Module Map

This document is the look-up table that complements
[overview.md](overview.md). For each major subsystem in the source
tree it lists the files (or file families, where the family is large)
that constitute its **logical units**, with one-line responsibility
notes. Use it to answer questions of the form *"where is X
implemented?"*.

The intended reader has already read [overview.md](overview.md) and
wants to find a specific subsystem.

## How to read the tables

A row cites the header / source pair of a logical unit. For a family of
files sharing a prefix (typical for the AST and IR), it cites a
representative file and the prefix; the full list belongs in the
corresponding pipeline doc.

If you find a discrepancy, do not hand-edit this file: update the
watched paths in [../_meta/manifest.yaml](../_meta/manifest.yaml) and
regenerate.

## source/core/ — platform-agnostic utilities

Foundational layer. Used by every other subdirectory and itself
depends on nothing else in the project.

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Containers and basic types | [slang-basic.h](../../../../source/core/slang-basic.h), `slang-array.h`, `slang-array-view.h`, `slang-dictionary.h`, `slang-list.h`, `slang-chunked-list.h` | Slang replacements for `std::vector`, `std::array`, hash maps |
| Strings and char encoding | `slang-string.h`, `slang-string-util.h`, `slang-char-encode.h`, `slang-char-util.h` | UTF-8 / UTF-16 strings and helpers |
| Smart pointers and reference counting | `slang-smart-pointer.h`, `slang-com-object.h`, `slang-castable.h` | Intrusive refcounting and COM-style smart pointers |
| File system | `slang-file-system.h`, `slang-archive-file-system.h`, `slang-implicit-directory-collector.h` | Abstract file-system interfaces and archive-backed implementations |
| Hashing and crypto | `slang-hash.h`, `slang-stable-hash.h`, `slang-crypto.h` | Stable hashes used by serialization and deduplication |
| Compression and blobs | `slang-blob.h`, `slang-blob-builder.h`, `slang-deflate-compression-system.h` | In-memory binary buffers shared with the public API |
| Command-line parsing | `slang-command-line.h`, `slang-command-options.h`, `slang-command-options-writer.h` | Generic option parsing reused by `slangc` and tools |
| Allocation | `slang-allocator.h`, `slang-free-list.h`, `slang-memory-arena.h`, `slang-virtual-object-pool.h` | Arena and free-list allocators used by the AST and IR, plus a virtual free-list for index-space pools |
| Built-in module cache | `slang-builtin-module-cache.h`, `slang-builtin-module-cache.cpp` | Reads and writes the timestamp-prefixed on-disk cache of serialized built-in modules, so a non-embedded build can load the core module instead of recompiling it |
| More containers | `slang-linked-list.h`, `slang-internally-linked-list.h`, `slang-short-list.h`, `slang-short-dictionary.h`, `slang-uint-set.h`, `slang-range.h`, `slang-offset-container.h`, `slang-relative-ptr.h` | Bit sets, list and small-vector variants (`slang-short-dictionary.h` is an add-only map with inline storage for its first few entries), and offset-based containers for position-independent data |
| I/O and streams | `slang-io.h`, `slang-stream.h`, `slang-text-io.h`, `slang-writer.h`, `slang-std-writers.h` | Path manipulation, file and memory streams, and the writer interfaces behind redirected stdout/stderr |
| Further file systems | `slang-memory-file-system.h`, `slang-riff-file-system.h`, `slang-zip-file-system.h` | `ISlangMutableFileSystem` implementations backed by memory, RIFF, and zip archives |
| RIFF containers | `slang-riff.h`, `slang-riff.cpp` | Reading and writing the chunked RIFF format used by the serialized containers |
| Compression backends | `slang-compression-system.h`, `slang-lz4-compression-system.h` | Pluggable compression systems; the deflate backend above is one implementation |
| Process and platform | `slang-process.h`, `slang-process-util.h`, `slang-platform.h`, `slang-shared-library.h` | Spawning child processes and capturing their output, platform detection, and dynamic-library loading |
| HTTP packet transport | `slang-http.h`, `slang-http.cpp` | `HTTPHeader` framing over a stream, used to carry JSON-RPC between tool processes |
| Persistent cache | `slang-persistent-cache.h`, `slang-persistent-cache.cpp` | SHA1-keyed, lock-file-guarded LRU cache of blobs on disk |
| Runtime type descriptors | `slang-rtti-info.h`, `slang-rtti-util.h`, `slang-type-traits.h` | Lightweight type descriptors used by the JSON/native conversion layer |
| Text and value utilities | `slang-string-escape-util.h`, `slang-string-slice-pool.h`, `slang-string-slice-index-map.h`, `slang-token-reader.h`, `slang-name-value.h`, `slang-type-text-util.h`, `slang-type-convert-util.h`, `slang-semantic-version.h`, `slang-hex-dump-util.h`, `slang-byte-encode-util.h` | Slice interning, escaping, simple tokenizing, name/value tables, enum-to-text conversion, version parsing, byte encodings |
| Portability and failure handling | `slang-common.h`, `slang-secure-crt.h`, `slang-exception.h`, `slang-signal.h`, `slang-func-ptr.h` | `SLANG_ASSERT` and friends, exception types, and abort/signal handling |
| Profiling | `slang-performance-profiler.h`, `slang-performance-profiler.cpp` | Scoped per-function timing collection |
| Tool support | `slang-test-tool-util.h`, `slang-render-api-util.h`, `slang-random-generator.h`, `slang-math.h` | Shared helpers for the test tools: tool result codes, render-API name parsing, PRNGs, math |
| Integer operations | `slang-math-int-ops.h`, `slang-math-int-ops.cpp` | `MathIntType` (width and signedness) and integer operations for compile-time evaluation |

## source/compiler-core/ — language-agnostic compiler infrastructure

Reusable compiler infrastructure that is independent of Slang as a
language. May depend on `source/core/` but not on `source/slang/`.

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Lexer | [slang-lexer.h](../../../../source/compiler-core/slang-lexer.h), [slang-lexer.cpp](../../../../source/compiler-core/slang-lexer.cpp) | Token producer over a source buffer |
| Lexeme definitions | [lexeme-defs.lua](../../../../source/compiler-core/lexeme-defs.lua), [slang-lexeme-defs.h](../../../../source/compiler-core/slang-lexeme-defs.h), `slang-raw-lexeme-types.h`, `slang-token-types.h` | The Lua schema declares every lexeme class; fiddle expands it into the `LexemeTypeTag` enum and the raw and token structs; `compiler-core/CMakeLists.txt` has a target that regenerates them |
| Tokens | [slang-token.h](../../../../source/compiler-core/slang-token.h), `slang-token.cpp` | `Token`, `Lexeme`, `TokenPool` and `TriviaList`; `TokenType` aliases `LexemeTypeTag`; see [../syntax-reference/tokens.md](../syntax-reference/tokens.md) |
| Source locations | `slang-source-loc.h`, `slang-source-loc.cpp` | Compact integer source-location encoding and `SourceManager` |
| Diagnostic sink | [slang-diagnostic-sink.h](../../../../source/compiler-core/slang-diagnostic-sink.h), `slang-diagnostic-sink.cpp` | Generic interface for emitting diagnostics |
| Diagnostic core catalog | `slang-core-diagnostics.h`, `slang-core-diagnostics.cpp`, `slang-json-diagnostic-defs.h`, `slang-json-diagnostics.cpp`, `slang-lexer-diagnostic-defs.h`, `slang-misc-diagnostic-defs.h` | Diagnostic codes shared across languages |
| Doc extractor | `slang-doc-extractor.h`, `slang-doc-extractor.cpp` | Pulls doc comments out of token streams |
| Artifact model | `slang-artifact.h`, `slang-artifact-impl.cpp`, `slang-artifact-handler-impl.cpp`, `slang-artifact-representation*` | Polymorphic compiled-output containers used by the public API |
| Artifact utilities | `slang-artifact-associated-impl.cpp`, `slang-artifact-container-util.cpp`, `slang-artifact-desc-util.cpp`, `slang-artifact-diagnostic-util.cpp`, `slang-artifact-helper.cpp`, `slang-artifact-util.cpp` | Helpers and metadata accessors for artifacts |
| Downstream-compiler glue | `slang-downstream-compiler.h`, `slang-downstream-compiler-set.h`, `slang-downstream-compiler-util.h` | Abstracts invocation of external compilers |
| Per-vendor compilers | `slang-dxc-compiler.cpp`, `slang-fxc-compiler.cpp`, `slang-glslang-compiler.cpp`, `slang-gcc-compiler-util.cpp`, `slang-nvrtc-compiler.cpp`, `slang-llvm-compiler.cpp`, `slang-metal-compiler.cpp`, `slang-tint-compiler.cpp`, `slang-visual-studio-compiler-util.cpp` | Concrete bridges to DXC, FXC, glslang, GCC, NVRTC, LLVM, the Metal toolchain, Tint, and MSVC |
| Names | `slang-name.h`, `slang-name.cpp`, `slang-name-convention-util.h` | Pooled `Name` objects for AST identifiers, plus conversion between naming conventions |
| Perfect hashing | `slang-perfect-hash.h`, `slang-perfect-hash-codegen.h` | Minimal perfect hashes over string lists and C++ emission of the lookup tables |
| SPIR-V grammar tables | `slang-spirv-core-grammar.h`, `slang-spirv-core-grammar.cpp` | `SPIRVCoreGrammarInfo` loaded from the Khronos grammar description |
| Pretty writer | `slang-pretty-writer.h`, `slang-pretty-writer.cpp` | Indenting writer used for reflection JSON output |
| Slice allocation | `slang-slice-allocator.h`, `slang-slice-allocator.cpp` | `CharSlice` allocation used across the artifact and downstream layers |
| Source embedding | `slang-source-embed-util.h`, `slang-source-embed-util.cpp` | Emits source text as a C/C++ literal for embedding in generated files |
| Test-server protocol | `slang-test-server-protocol.h`, `slang-test-server-protocol.cpp` | Request types for the test-server RPC |
| Target builtin layout facts | `slang-target-builtin-type-layout-info.h` | Per-target size and alignment facts for builtin types |
| Include search | `slang-include-system.h`, `slang-include-system.cpp` | Path resolution for `#include` and `import` |
| JSON tokenizer/parser | `slang-json-lexer.{h,cpp}`, `slang-json-parser.{h,cpp}` | JSON lexer and parser used by some downstream tools |
| JSON value model | `slang-json-value.{h,cpp}`, `slang-json-native.{h,cpp}` | In-memory JSON value tree and native-object reflection bridge |
| JSON-RPC | `slang-json-rpc.{h,cpp}`, `slang-json-rpc-connection.{h,cpp}` | JSON-RPC framing and connection used by the language server |
| Language-server protocol | `slang-language-server-protocol.{h,cpp}` | LSP message and parameter type definitions |
| Rich diagnostic rendering | `slang-rich-diagnostics-render.{h,cpp}` | Source-snippet and caret rendering for diagnostics |
| Source maps | `slang-source-map.{h,cpp}`, `slang-json-source-map-util.{h,cpp}` | Source-map model and JSON (de)serialization |
| Command-line args | `slang-command-line-args.h`, `slang-command-line-args.cpp` | Generic argument extraction shared with frontends |

## source/slang/ — frontend, IR, passes, emit

The bulk of the compiler. Files share consistent prefixes and sit in
topic subdirectories: `preprocessor/`, `parser/`, `ast/` (including
`slang-syntax.*`), `semantic-checking/`, `lower-to-ir/`, `ir/`,
`ir-passes/`, `emission/`, `serialization/`, `layout-and-binding/`, and
`language-server/`. Request, session, module, target, reflection, and
API files sit directly in `source/slang/`. The deep treatment of each subsystem
lives in the [pipeline](../pipeline) and
[cross-cutting](../cross-cutting) docs; this section is the index.

### Compile-request orchestration

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Front-end compile request | [slang-compile-request.h](../../../../source/slang/slang-compile-request.h), `slang-compile-request.cpp` | Drives parsing, checking, lowering for a translation unit |
| End-to-end compile request | `slang-end-to-end-request.cpp` | Backs a single `slangc` / public-API compile invocation |
| Translation unit | `slang-translation-unit.h`, `slang-translation-unit.cpp` | `TranslationUnitRequest`: the group of source files parsed together into one module |
| Back-end code generation | `slang-code-gen.h`, `slang-code-gen.cpp` | `CodeGenContext`: the back-end context that runs IR passes and emit for a set of entry points on one target |
| Target request and program | `slang-target.h`, `slang-target.cpp`, `slang-target-program.h`, `slang-target-program.cpp` | `TargetRequest` (output format plus profile) and `TargetProgram`, a component type bound to one target |
| Repro capture and replay | `slang-repro.h`, `slang-repro.cpp`, `slang-repro-validator.h`, `slang-repro-validator.cpp` | Serializes a compile request for `-extract-repro` / `-load-repro`; the validator checks repro inputs first |
| Module | [slang-module.h](../../../../source/slang/slang-module.h), `slang-module.cpp` | Holds AST + IR for a translation unit; implements `IModule` |
| Module library | `slang-module-library.h`, `slang-module-library.cpp` | Bundles compiled modules into reusable libraries |
| Linkage | `slang-session.h`, `slang-session.cpp` | The class behind the public `slang::ISession` — a per-configuration scope owning search paths, target settings, and the source manager |
| Linkable components | `slang-linkable.h`, `slang-linkable.cpp`, `slang-linkable-impls.h`, `slang-linkable-impls.cpp` | `IComponentType` and its composite / specialized variants — the linkable-program abstraction used by the back-end |
| Session (global) | `slang-global-session.h`, `slang-global-session.cpp` | Global-session-scoped `Session` class behind `slang::IGlobalSession` |
| Name lookup | [slang-lookup.h](../../../../source/slang/semantic-checking/slang-lookup.h), `slang-lookup.cpp` | Scope and member lookup filtered by a `LookupMask` of declaration kinds |
| Name mangling | `slang-mangle.h`, `slang-mangle.cpp` | Mangled linkage names for declarations and their hashed forms |
| Parameter binding and layout | [slang-parameter-binding.h](../../../../source/slang/layout-and-binding/slang-parameter-binding.h), `slang-parameter-binding.cpp`, [slang-type-layout.h](../../../../source/slang/layout-and-binding/slang-type-layout.h), `slang-type-layout.cpp` | Assigns binding locations or registers to shader parameters, using the per-target layout rules for types |
| Bytecode interpreter | `slang-vm.h`, `slang-vm.cpp`, `slang-vm-bytecode.h`, `slang-vm-bytecode.cpp`, `slang-vm-inst-impl.h`, `slang-vm-inst-impl.cpp` | `ByteCodeInterpreter` and the bytecode format that executes the VM emitter's output |

### Frontend (lex / preprocess / parse)

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Preprocessor | [slang-preprocessor.h](../../../../source/slang/preprocessor/slang-preprocessor.h), [slang-preprocessor.cpp](../../../../source/slang/preprocessor/slang-preprocessor.cpp) | `#include`, macros, conditional directives |
| Parser | [slang-parser.h](../../../../source/slang/parser/slang-parser.h), [slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp) | Recursive-descent parser that produces the AST; two-stage model |
| Syntax declarations | `slang-syntax.h`, `slang-syntax.cpp` | Syntax-as-declaration: keyword → parser-callback registry |

### AST

The AST is a strongly-typed C++ class hierarchy with FIDDLE-generated
visitor and serialization support. One logical unit per node family.

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Forward declarations and bases | `slang-ast-forward-declarations.h`, `slang-ast-base.h`, `slang-ast-base.cpp` | Root types for AST nodes |
| All-in-one umbrella | `slang-ast-all.h` | Collected include for users |
| Declarations | `slang-ast-decl.h`, `slang-ast-decl.cpp`, `slang-ast-decl-ref.cpp` | `Decl` hierarchy and `DeclRef` |
| Expressions | `slang-ast-expr.h` | `Expr` hierarchy |
| Statements | `slang-ast-stmt.h` | `Stmt` hierarchy |
| Types | `slang-ast-type.h`, `slang-ast-type.cpp` | `Type` hierarchy |
| Modifiers | `slang-ast-modifier.h`, `slang-ast-modifier.cpp` | Attribute / qualifier nodes attached to decls |
| Vals | `slang-ast-val.h`, `slang-ast-val.cpp` | Compile-time value nodes (used by generics) |
| Builder | `slang-ast-builder.h`, `slang-ast-builder.cpp` | Allocation, hash-consing of types |
| Cloning | `slang-ast-clone.h`, `slang-ast-clone.cpp` | Hygienic AST cloning: `ASTCloneContext` carries the old→new `Decl` map so references inside the clone point at the cloned decls |
| Substitution cache | `slang-ast-substitution.h` | `SubstitutionCache`, which memoizes completed `Val` substitutions |
| Dispatch / iteration | `slang-ast-dispatch.h`, `slang-ast-iterator.h` | Visitor dispatch over the hierarchy |
| Dump and print | `slang-ast-dump.h`, `slang-ast-dump.cpp`, `slang-ast-print.h`, `slang-ast-print.cpp` | Debug rendering |
| Synthesis | `slang-ast-synthesis.h`, `slang-ast-synthesis.cpp` | Generated members, default conformances |
| Natural layout | `slang-ast-natural-layout.h`, `slang-ast-natural-layout.cpp` | Computes and caches natural sizes for AST types |
| Support types | `slang-ast-support-types.h`, `slang-ast-support-types.cpp` | Misc helpers and small types |
| Boilerplate | `slang-ast-boilerplate.cpp` | FIDDLE-driven boilerplate definitions |

### Semantic checking

One file per checking concern; all collaborate through
[slang-check-impl.h](../../../../source/slang/semantic-checking/slang-check-impl.h).

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Top-level driver | [slang-check.h](../../../../source/slang/semantic-checking/slang-check.h), [slang-check.cpp](../../../../source/slang/slang-check.cpp) | Visitor orchestration; entry point for AST checking |
| Internal interface | `slang-check-impl.h` | Shared state passed between check files |
| Declaration checking | `slang-check-decl.cpp` | Resolves and validates `Decl` nodes |
| Expression checking | `slang-check-expr.cpp` | Type-checks `Expr` nodes |
| Statement checking | `slang-check-stmt.cpp` | Type-checks `Stmt` nodes |
| Type checking | `slang-check-type.cpp` | Resolves `Type` references |
| Overload resolution | `slang-check-overload.cpp` | Selects a candidate from an overload set |
| Conformance | `slang-check-conformance.cpp` | Verifies and synthesizes interface conformances |
| Conversions | `slang-check-conversion.cpp` | Implicit-conversion ranking |
| Inheritance | `slang-check-inheritance.cpp` | Inheritance / extension lookup |
| Modifier validation | `slang-check-modifier.cpp` | Verifies modifier combinations |
| Constraint solving | `slang-check-constraint.cpp` | Generic constraints from `where`-clauses |
| Resolved-value checking | `slang-check-resolve-val.cpp` | Validates `Val` nodes after substitution |
| Shader-specific checks | `slang-check-shader.cpp` | Entry-point and stage-specific validation |
| Portable ray tracing | `slang-check-portable-ray-tracing.h`, `slang-check-portable-ray-tracing.cpp` | Stage-implementation restrictions for the portable ray-tracing interfaces, run after conformance checking |

### AST → IR lowering

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Lowering driver | [slang-lower-to-ir.h](../../../../source/slang/lower-to-ir/slang-lower-to-ir.h), [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) | Walks the checked AST and emits IR via `IRBuilder` |

### IR core

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| IR types and instructions | [slang-ir.h](../../../../source/slang/ir/slang-ir.h), [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) | `IRInst`, `IRModule`, `IRBuilder`, traversal helpers |
| Instruction definitions | [slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h), [slang-ir-insts.lua](../../../../source/slang/ir/slang-ir-insts.lua) | Lua-driven catalog of opcodes; see [../cross-cutting/ir-instructions.md](../cross-cutting/ir-instructions.md) |

### IR passes

The `ir-passes/` directory holds 169 `slang-ir-*.cpp` files — 338
files counting their headers — that implement analyses and
transformations on the IR, plus `slang-check-out-of-bound-access.*`
(literal out-of-bound index detection on IR). **Do not enumerate them
here**; the pass categories and per-pass entries belong in
[../pipeline/05-ir-passes.md](../pipeline/05-ir-passes.md). Examples
of the categories visible from filenames:

- Cleanup / canonicalization (`slang-ir-dce`, `slang-ir-simplify-cfg`,
  `slang-ir-cleanup-void`).
- Specialization and generics (`slang-ir-specialize`,
  `slang-ir-defunctionalization`, `slang-ir-bind-existentials`,
  `slang-ir-any-value-marshalling`, `slang-ir-any-value-inference`).
- Differentiation (`slang-ir-autodiff`, `slang-ir-autodiff-fwd`,
  `slang-ir-autodiff-rev`, `slang-ir-autodiff-transpose`,
  `slang-ir-autodiff-unzip`, `slang-ir-check-differentiability`, and
  other `slang-ir-autodiff-*` files).
- Layout / binding (`slang-ir-collect-global-uniforms`,
  `slang-ir-com-interface`, `slang-ir-byte-address-legalize`,
  `slang-ir-legalize-resource-globals`).
- Validation (`slang-ir-check-recursion`,
  `slang-ir-check-shader-parameter-type`,
  `slang-ir-check-unsupported-inst`,
  `slang-ir-check-push-constant-blocks`,
  `slang-ir-detect-uninitialized-resources`, and other
  `slang-ir-check-*` files).
- Coverage instrumentation (`slang-ir-coverage-instrument`).
- Target-specific lowering (`slang-ir-hlsl-legalize`,
  `slang-ir-spirv-legalize`, `slang-ir-metal-legalize`,
  `slang-ir-wgsl-legalize`, `slang-ir-ray-tracing-legalize`), plus
  target-specific helper headers such as `slang-ir-util-hlsl`, which
  holds the HLSL `Barrier` flag-validation helpers rather than a pass.
- Control-flow restructuring (`slang-ir-loop-inversion`,
  `slang-ir-loop-unroll`, `slang-ir-thread-switch-on-constant-phi`,
  which jump-threads a `switch` whose selector is a block parameter
  carrying a distinct constant on every incoming edge).
- Shared utilities (`slang-ir-dominators`, `slang-ir-call-graph`, and,
  in `ir/`, `slang-ir-clone` and `slang-ir-deduplicate`).

### Code emission

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Emit dispatcher | `slang-emit.cpp` | Selects backend per `TargetRequest` |
| Common base | `slang-emit-base.h`, `slang-emit-base.cpp` | Shared state between backends |
| C-like text base | `slang-emit-c-like.h`, `slang-emit-c-like.cpp` | Shared parent for HLSL/GLSL/Metal/WGSL/CPP/CUDA |
| HLSL | `slang-emit-hlsl.cpp`, `slang-emit-hlsl.h`, `slang-emit-hlsl-prelude.cpp` | HLSL text output |
| GLSL | `slang-emit-glsl.cpp`, `slang-emit-glsl.h` | GLSL text output |
| SPIR-V | `slang-emit-spirv.cpp`, `slang-emit-spirv-ops.h`, `slang-emit-spirv-ops-debug-info-ext.h`, `slang-lookup-spirv.h` | Direct SPIR-V binary; the last header looks up `GLSLstd450` instructions by name |
| Metal | `slang-emit-metal.cpp`, `slang-emit-metal.h`, `slang-emit-metal-prelude.cpp` | Metal Shading Language |
| WGSL | `slang-emit-wgsl.cpp`, `slang-emit-wgsl.h` | WGSL output |
| CPP | `slang-emit-cpp.cpp`, `slang-emit-cpp.h` | C++ output |
| CUDA | `slang-emit-cuda.cpp`, `slang-emit-cuda.h` | CUDA output |
| Torch | `slang-emit-torch.cpp`, `slang-emit-torch.h` | PyTorch glue |
| LLVM | `slang-emit-llvm.cpp`, `slang-emit-llvm.h` | LLVM IR / native via `slang-llvm` |
| VM | `slang-emit-vm.cpp`, `slang-emit-vm.h` | Slang interpreter bytecode |
| Slang round-trip | `slang-emit-slang.cpp`, `slang-emit-slang.h` | Re-emit Slang source from IR |
| Source writer | `slang-emit-source-writer.h`, `slang-emit-source-writer.cpp` | Indented text with `#line`-style location tracking |
| Operator precedence | `slang-emit-precedence.h`, `slang-emit-precedence.cpp` | Parenthesization for textual targets |
| Dependency-file output | `slang-emit-dependency-file.h`, `slang-emit-dependency-file.cpp` | Make-style `.d` files |

### Cross-cutting

These prefixes have their own dedicated docs in
[../cross-cutting/](../cross-cutting):

- Diagnostics (`slang-diagnostics*`,
  [diagnostics/](../../../../source/slang/diagnostics)) →
  [../cross-cutting/diagnostics.md](../cross-cutting/diagnostics.md).
- Capability system (`slang-capability*`,
  `slang-capabilities.capdef`) →
  [../cross-cutting/targets.md](../cross-cutting/targets.md).
- Profiles (`slang-profile.h`, `slang-profile.cpp`) →
  [../cross-cutting/targets.md](../cross-cutting/targets.md).
- Serialization (`serialization/`, `slang-serialize*`) →
  [../cross-cutting/serialization.md](../cross-cutting/serialization.md).

### Reflection API

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Reflection conversions | `slang-reflection-api.cpp` | Conversion routines backing the strongly-typed `slang::Reflection*` API |
| Reflection JSON | `slang-reflection-json.h`, `slang-reflection-json.cpp` | Serializes reflection data to JSON |

### Language server

Implements the Language Server Protocol; the entry file dispatches to
per-feature helpers.

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Server core | `slang-language-server.h`, `slang-language-server.cpp` | LSP request loop and dispatcher |
| Per-feature helpers | `slang-language-server-ast-lookup.{h,cpp}`, `slang-language-server-completion.{h,cpp}`, `slang-language-server-document-symbols.{h,cpp}`, `slang-language-server-inlay-hints.{h,cpp}`, `slang-language-server-semantic-tokens.{h,cpp}`, `slang-language-server-auto-format.{h,cpp}` | AST lookup, completion, document symbols, inlay hints, semantic tokens, and auto-format |

### API surface helpers

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Public API entry | `slang-api.cpp` | Implements the C entry points declared in `slang.h` |
| Artifact output | `slang-artifact-output-util.h`, `slang-artifact-output-util.cpp` | Bridges the artifact model to public outputs |
| Allocator override | `slang-mimalloc.cpp` | Compiled only when `SLANG_ENABLE_MIMALLOC` is set; routes global `new` / `delete` in the compiler library to mimalloc |

## source/slang-core-module/ — embedded core module

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Bootstrap source embedding | `slang-embedded-core-module-source.cpp` | The core-module `.slang` source text embedded into `slang-bootstrap`, which is what generates the compiled core module |
| Compiled core-module embedding | `slang-embedded-core-module.cpp` | The generated binary core module, built as the `slang-embedded-core-module` target and linked into the compiler library (`slang-no-embedded-core-module` is the empty alternative) |

The actual core-module source code lives in
[source/slang/core.meta.slang](../../../../source/slang/core.meta.slang),
[source/slang/hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang),
and
[source/slang/diff.meta.slang](../../../../source/slang/diff.meta.slang).
See [../cross-cutting/core-module.md](../cross-cutting/core-module.md).

## source/slang-glsl-module/ — embedded GLSL module

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Embedded source | `slang-embedded-glsl-module.cpp` | Embeds [glsl.meta.slang](../../../../source/slang/glsl.meta.slang) |

## source/standard-modules/ — standard libraries

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Configuration | `slang-standard-module-config.h.in` | CMake-templated configuration header carrying the standard-module directory and file names and the default-disabled note IDs (`SLANG_DISABLE_NOTE_IDS`) |
| Neural module | [neural/](../../../../source/standard-modules/neural) | Standard module for neural / ML workloads |
| Experimental modules | [experimental/](../../../../source/standard-modules/experimental) | Modules not yet promoted to the stable set; currently the work-graph module (`workgraph.slang`) |
| Functional module | [functional/](../../../../source/standard-modules/functional) | Higher-order element operations (`map` and related) added by `extension` to fixed-size arrays, vectors, and matrices in `functional.slang`; marked `[ExperimentalModule]` |
| Portable ray-tracing modules | [raytracing/](../../../../source/standard-modules/raytracing) | Experimental portable ray-tracing API, built from its `portable` subdirectory |
| Numerics module | [numerics/](../../../../source/standard-modules/numerics) | Representation-independent numeric interfaces and generic operations, split across `interfaces.slang`, the `*-conformances.slang` files, `wrappers.slang`, and a parallel `differentiable-*` set; marked `[ExperimentalModule]` |

## source/slang-monolithic-standard-module-library/ — optional packaged standard modules

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Monolithic library | [slang-monolithic-standard-module-library.cpp](../../../../source/slang-monolithic-standard-module-library/slang-monolithic-standard-module-library.cpp) | With `SLANG_BUILD_MONOLITHIC_STANDARD_MODULE_LIBRARY` on, a runtime-loaded library that holds the compressed `*.slang-module` files and replaces the loose install tree |

## source/slang-unattended-error-reporting/ — crash reporting for unattended runs

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Abort-message suppression | [slang-unattended-error-reporting.cpp](../../../../source/slang-unattended-error-reporting/slang-unattended-error-reporting.cpp) | With `SLANG_IGNORE_ABORT_MSG` on (MSVC), a static initializer linked into every executable and shared library that prints CRT failures to stderr instead of opening a modal dialog |

## prelude/ — per-target prelude headers

These headers are shipped alongside emitted text targets so that the
output can be compiled by the downstream toolchain.

| Logical unit | Files | Target |
| --- | --- | --- |
| Host C++ prelude | [slang-cpp-host-prelude.h](../../../../prelude/slang-cpp-host-prelude.h) | C++ host runtime |
| C++ prelude | [slang-cpp-prelude.h](../../../../prelude/slang-cpp-prelude.h), `slang-cpp-types-core.h`, `slang-cpp-types.h` | C++ shader output |
| C++ scalar intrinsics | `slang-cpp-scalar-intrinsics.h` | C++ scalar intrinsic implementations |
| CUDA prelude | [slang-cuda-prelude.h](../../../../prelude/slang-cuda-prelude.h) | CUDA |
| HLSL prelude | `slang-hlsl-prelude.h` | HLSL |
| LLVM helpers | `slang-llvm.h` | `slang-llvm` integration |
| Torch prelude | `slang-torch-prelude.h` | PyTorch glue |

## source/slang-llvm/ — LLVM-based JIT and native compilation

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| LLVM bridge | [slang-llvm.cpp](../../../../source/slang-llvm/slang-llvm.cpp), `slang-llvm-builder.cpp`, `slang-llvm-jit-shared-library.cpp` | LLVM-based JIT / native compilation; built out-of-tree (see [dependency-graph.md](dependency-graph.md)) |

## source/slang-glslang/ — Khronos glslang bridge

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| glslang shim | [slang-glslang.cpp](../../../../source/slang-glslang/slang-glslang.cpp), `slang-glslang.h`, `slang-glslang.version-script` | Bridge to Khronos glslang for SPIR-V via GLSL; the version script is the export list the ELF and macOS builds derive from, so a new entry point must be added there too |

## source/slang-dispatcher/ — command-line dispatcher

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Dispatcher entry | [main.cpp](../../../../source/slang-dispatcher/main.cpp) | Dispatches Slang CLI subcommands: `compile` delegates to `slangc`, `interpret` to `slangi`, plus `help` and `version` |

## source/slang-rt/ — runtime library

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Runtime | `slang-rt.cpp`, `slang-rt.h` | Runtime library linked for host-style CPU outputs, including PyTorch C++ bindings; not used by CUDA output |

## source/slang-record-replay/ — public-API record/replay

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Recorder/replayer | [replay-context.cpp](../../../../source/slang-record-replay/replay-context.cpp), `replay-context-record.cpp`, `replay-handlers.cpp`, `replay-stream.cpp`, `replay-stream-decoder.cpp` | Public-API call recorder/replayer; sources are folded into `slang` (see [dependency-graph.md](dependency-graph.md)) |

## source/slang-wasm/ — WebAssembly bindings

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| WASM bindings | `slang-wasm.cpp`, `slang-wasm-bindings.cpp`, `slang-wasm.h` | WebAssembly bindings for the public API |

## source/slangc/ — command-line driver

| Logical unit | Files | Responsibility |
| --- | --- | --- |
| Driver entry | [main.cpp](../../../../source/slangc/main.cpp) | Command-line driver for the compiler |
