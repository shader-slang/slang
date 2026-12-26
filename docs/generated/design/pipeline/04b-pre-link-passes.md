---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:04:47Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 0d707181014ee937044320f3aec5f45a25cb5419d7305cae70833376e5391134
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Pre-link mandatory passes

This page documents the ordered IR-pass sequence that runs inside
`generateIRForTranslationUnit` in
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp)
**before** the per-translation-unit IR module is cached on the
`Module` and pulled into `linkAndOptimizeIR` by `linkIR`. The
intended reader is a compiler developer who needs to find where in
the pre-link pipeline a particular pass runs, why it runs there, and
how it interacts with the mandatory-early-inlining loop. The
pipeline is **target-agnostic**: the same passes run for every
shader target. The post-link, per-target pass sequence is documented
under [../target-pipelines/](../target-pipelines).

The calls in this region are plain function calls of the form
`passName(module)` or `passName(module, sink)` — they do **not**
use the `SLANG_PASS(...)` macro that wraps the post-link passes in
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp).

That has one directly observable consequence, and it is the easiest
way to tell where this region ends. Because these calls are
unwrapped, none of them emits a per-pass IR dump: a `-dump-ir`
listing shows a single `### LOWER-TO-IR:` snapshot covering the whole
region — written by the optional dump block at the end of
`generateIRForTranslationUnit`, described under Phase D below — and
the `### AFTER <pass>:` headings only begin after the link step, once
the `SLANG_PASS(...)`-wrapped post-link passes start running.

## Source

- [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp)
  — `generateIRForTranslationUnit` (line 16198) is the orchestrator.
  The function is invoked once per `TranslationUnitRequest`, from
  `FrontEndCompileRequest::generateIR` (line 733) in
  [slang-compile-request.cpp](../../../../source/slang/slang-compile-request.cpp)
  for the translation units of a front-end request, and from the
  imported-module loading path in
  [slang-session.cpp](../../../../source/slang/slang-session.cpp);
  its result is cached on `Module::m_irModule`.
- [slang-ir-link.h](../../../../source/slang/ir-passes/slang-ir-link.h)
  (line 35) / [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp)
  (line 2680) — declare and define `prelinkIR`, which pulls in the
  `externalSymbolsToPrelink` set — the `[unsafeForceInlineEarly]`
  functions and the interface definitions reached from other modules
  — so the mandatory passes below can simplify them in-place.
- [slang-ir-lower-error-handling.h](../../../../source/slang/ir-passes/slang-ir-lower-error-handling.h)
  / [slang-ir-lower-defer.h](../../../../source/slang/ir-passes/slang-ir-lower-defer.h)
  / [slang-ir-bit-field-accessors.h](../../../../source/slang/ir-passes/slang-ir-bit-field-accessors.h)
  / [slang-ir-lower-expand-type.h](../../../../source/slang/ir-passes/slang-ir-lower-expand-type.h)
  / [slang-ir-insert-debug-value-store.h](../../../../source/slang/ir-passes/slang-ir-insert-debug-value-store.h)
  — the Phase B lowering passes.
- [slang-ir-check-class-reference-initialization.h](../../../../source/slang/ir-passes/slang-ir-check-class-reference-initialization.h)
  — declares `checkClassReferenceInitialization`, the unconditional
  class-reference check that closes Phase B.
- [slang-ir-ssa.h](../../../../source/slang/ir-passes/slang-ir-ssa.h)
  / [slang-ir-simplify-cfg.h](../../../../source/slang/ir-passes/slang-ir-simplify-cfg.h)
  / [slang-ir-peephole.h](../../../../source/slang/ir-passes/slang-ir-peephole.h)
  / [slang-ir-inline.h](../../../../source/slang/ir-passes/slang-ir-inline.h)
  / [slang-ir-strip.h](../../../../source/slang/ir-passes/slang-ir-strip.h)
  — the Phase C / Phase D core analyses, simplifications, and
  stripping passes.
- [slang-compiler-options.h](../../../../source/slang/slang-compiler-options.h)
  — declares the `CompilerOptionName` toggles that gate
  conditional steps below.

## High-level phase diagram

```mermaid
flowchart TD
  entry[generateIRForTranslationUnit]
  entry --> phaseA["Phase A: AST walk and IR emission"]
  phaseA --> phaseB["Phase B: Mandatory pre-optimization transformations"]
  phaseB --> phaseC["Phase C: Mandatory optimization passes"]
  phaseC --> phaseD["Phase D: Non-essential validation, stripping, finalization"]
  phaseD --> cache["cache on Module.m_irModule"]
```

All four `Phase *` nodes live in the body of
`generateIRForTranslationUnit`. The function is called once per
translation unit; the cached `IRModule` returned by Phase D is the
input to `linkIR` (and from there `linkAndOptimizeIR`) later, once
the program is composed for a specific target.

## Phase A: AST walk and IR emission

Spans lines 16220-16337 of
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp).
This phase creates a fresh `IRModule`, optionally attaches
`kIROp_ExperimentalModuleDecoration` and per-source `DebugSource`
instructions, lowers every entry point, walks every member of the
module declaration, attaches the global hashed-string-literal
aggregate, and (when present) the NVAPI slot decoration.

```mermaid
flowchart TD
  mc[IRModule::create]
  setName[module->setName]
  expGate{ExperimentalModuleAttribute?}
  expDec["kIROp_ExperimentalModuleDecoration"]
  diGate{"debugInfoLevel != None?"}
  emitDS["emitDebugSource per source file (contents if Standard+ or -debug-info-include-source)"]
  emitDCU["emitDebugCompilationUnit per non-included source"]
  epLoop["for entryPoint in translationUnit.entryPoints"]
  lfeep[lowerFrontEndEntryPointToIR]
  declLoop["for decl in moduleDecl.directMemberDecls"]
  eadr[ensureAllDeclsRec]
  slGate{stringLiterals != 0?}
  ghsl["emit kIROp_GlobalHashedStringLiterals"]
  nvGate{NVAPISlotModifier?}
  nvDec[addNVAPISlotDecoration]
  vMod[validateIRModuleIfEnabled]

  mc --> setName --> expGate
  expGate -- yes --> expDec --> diGate
  expGate -- no --> diGate
  diGate -- yes --> emitDS --> emitDCU --> epLoop
  diGate -- no --> epLoop
  epLoop --> lfeep --> declLoop
  declLoop --> eadr --> slGate
  slGate -- yes --> ghsl --> nvGate
  slGate -- no --> nvGate
  nvGate -- yes --> nvDec --> vMod
  nvGate -- no --> vMod
```

| # | Pass | File | Gate | Notes |
|---|---|---|---|---|
| A1 | `IRModule::create(session)` (line 16220) | [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) (line 5208) | always | Creates the empty module that the rest of the pipeline mutates. |
| A2 | `module->setName(moduleDecl->getName())` | [slang-ir.h](../../../../source/slang/ir/slang-ir.h) (line 2231, inline) | always | Records the module's source-level name. |
| A3 | `addDecoration(moduleInst, kIROp_ExperimentalModuleDecoration)` | [slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h) (inline) | `moduleDecl->findModifier<ExperimentalModuleAttribute>()` | Marks the module as experimental. Import validation reads the checked AST attribute; the IR marker is derived from it for the packaged-standard-module import path. |
| A4 | `emitDebugSource(...)` per source file (line 16257) | [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) (line 3573) | `debugInfoLevel != None` | Embeds the most-unique-identity path for every source file. The source *text* is carried only when `debugInfoLevel >= Standard` **or** `shouldIncludeSourceInDebugInfo()` is set; see the note below. |
| A5 | `emitDebugCompilationUnit(debugSource)` per non-included source | [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) (line 3591) | `debugInfoLevel != None` and `!source->isIncludedFile()` (line 16268) | Makes the IR the source of truth for which files are compilation units, removing the need for heuristics during SPIR-V emit. It is retained at `Minimal` so that a module serialized at `Minimal` and later compiled at a higher level still has the parent that inline scopes need; the emitter itself still omits extended debug info at `Minimal`. |
| A6 | `lowerFrontEndEntryPointToIR(...)` per entry point (line 16288) | [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) | always | Establishes the entry-point `IRFunc` skeleton before the full decl walk so it can be referenced by later decls. |
| A7 | `ensureAllDeclsRec(context, decl)` per direct module-decl member (line 16296) | [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) | always | Walks the declaration tree and lowers every public/exported symbol. |
| A8 | `emitIntrinsicInst(VoidType, kIROp_GlobalHashedStringLiterals, ...)` (line 16307) | [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) (line 4202) | `sharedContext->m_stringLiterals.getCount() != 0` | Single aggregate inst that holds every hashed string literal observed during lowering. |
| A9 | `addNVAPISlotDecoration(moduleInst, registerName, spaceName)` | [slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h) (line 5413) | `moduleDecl->findModifier<NVAPISlotModifier>()` | Module-level NVAPI register/space binding. |
| A10 | `validateIRModuleIfEnabled(compileRequest, module)` (line 16337) | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) (line 514) | always (no-op unless validation is enabled at the compiler-option level) | Closes Phase A with a structural sanity check on the freshly emitted IR. |

Two details of A4 are worth calling out. First, the debug-source
loop is the only place in the pre-link pipeline that reads the
`DebugInfoIncludeSource` option: line 16250 caches
`linkage->m_optionSet.shouldIncludeSourceInDebugInfo()` into a local
`includeSource`, and line 16260 embeds `source->getContent()` when
either `debugInfoLevel >= DebugInfoLevel::Standard` **or**
`includeSource` holds. That means `-debug-info-include-source` lets a
`Minimal`-level build carry full source text into each
`IRDebugSource` (so the SPIR-V emitter can write it out via core
`OpSource`) without promoting the whole debug-info level. The
accessor is declared in
[slang-compiler-options.h](../../../../source/slang/slang-compiler-options.h)
line 403. Second, every `IRDebugSource` produced here is recorded in
`context->shared->mapSourceFileToDebugSourceInst`, which later
per-decl lowering consults rather than re-emitting.

A3 and A9 attach their decorations to the module instruction itself
rather than to a global symbol, so neither appears in a `-dump-ir`
listing: `dumpIRModule` in
[slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) (line 8620)
walks `module->getGlobalInsts()`, and `IRInst::getFirstChild` (line
9091) starts after the last decoration. The two gates are reached
from source in different ways. A3 fires for a module declaration
carrying the `[ExperimentalModule]` attribute, declared by
`attribute_syntax` at line 164 of
[core.meta.slang](../../../../source/slang/core.meta.slang) and used
by the shipped experimental modules (for example
[workgraph.slang](../../../../source/standard-modules/experimental/workgraph.slang)
line 9). A9 fires when the `NV_SHADER_EXTN_SLOT` preprocessor macro is
defined, in the source or on the command line;
`NV_SHADER_EXTN_REGISTER_SPACE` is optional and overrides the default
`space0`. The front end reads their values
and attaches the `NVAPISlotModifier` to the `ModuleDecl` at lines
315-372 of
[slang-compile-request.h](../../../../source/slang/slang-compile-request.h).

The `#if 0` block at line 16324 (a `dumpIR(module, ..., "GENERATED", ...)`
call) is intentionally disabled in production builds; flip it for
debugging the pre-mandatory IR shape.

## Phase B: Mandatory pre-optimization transformations

Spans lines 16359-16399. The block comment at lines 16339-16349
states the dual purpose: simplify the IR ahead of backend
compilation (and ahead of module serialization, so the effort is
amortized across every entry point that uses the module), **and**
establish the dataflow invariants the non-essential validators in
Phase D rely on.

```mermaid
flowchart TD
  pl[prelinkIR]
  leh[lowerErrorHandling]
  ld[lowerDefer]
  kap[keepAssignedParamVarsAliveUntilReturn]
  sbf[synthesizeBitFieldAccessors]
  let[lowerExpandType]
  diGate{"debugInfoLevel >= Standard?"}
  idvs[insertDebugValueStore]
  ccri[checkClassReferenceInitialization]

  pl --> leh --> ld --> kap --> sbf --> let --> diGate
  diGate -- yes --> idvs --> ccri
  diGate -- no --> ccri
```

| # | Pass | File | Gate | Notes |
|---|---|---|---|---|
| B1 | `prelinkIR(translationUnit->module, module, externalSymbolsToPrelink)` (line 16359) | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) (line 2680) | always | Replaces the placeholder declarations collected in `externalSymbolsToPrelink` -- cross-module `[unsafeForceInlineEarly]` functions and borrowed cross-module interfaces -- with clones of the imported definitions, so later passes can inline and simplify them. Distinct from the post-link `linkIR` driven by `linkAndOptimizeIR`. |
| B2 | `lowerErrorHandling(module, sink)` | [slang-ir-lower-error-handling.cpp](../../../../source/slang/ir-passes/slang-ir-lower-error-handling.cpp) | always | Rewrites throwing functions to return `Result<T,E>`; translates `tryCall` into `call` + `ifElse`. |
| B3 | `lowerDefer(module, sink)` | [slang-ir-lower-defer.cpp](../../../../source/slang/ir-passes/slang-ir-lower-defer.cpp) | always | Lowers the `defer` statement so later passes can assume linear control flow. |
| B4 | `keepAssignedParamVarsAliveUntilReturn(module, paramVarsThatCanHoldClassReference)` (line 16372) | static function in [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) (line 16164) | always | For each local variable that holds a by-value parameter and that the function assigns (`isParamVarAssigned`, line 16142), emits `keepAliveUntilHere` on a load of the variable in front of every `return`. A parameter is in scope until the function returns, so a class reference stored into it must outlive the deferred code that `lowerDefer` just placed in front of the returns; running here, after B3, puts the marker behind that code. The variable list is collected during decl lowering (line 14841). |
| B5 | `synthesizeBitFieldAccessors(module)` | [slang-ir-bit-field-accessors.cpp](../../../../source/slang/ir-passes/slang-ir-bit-field-accessors.cpp) | always | Synthesizes get/set bodies for bit-field accessors. Intentionally placed before the inlining loop in Phase C so those bodies can be inlined and simplified. |
| B6 | `lowerExpandType(module)` | [slang-ir-lower-expand-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-expand-type.cpp) | always | Rewrites `IRExpandType` so the pattern type is nested under `IRExpand`, unifying variadic-generics specialization for both type-level and value-level expansion. |
| B7 | `insertDebugValueStore(debugValueContext, module)` | [slang-ir-insert-debug-value-store.cpp](../../../../source/slang/ir-passes/slang-ir-insert-debug-value-store.cpp) | `debugInfoLevel >= Standard` | Emits `DebugValue` insts that bind locals to their abstract debug variables. |
| B8 | `checkClassReferenceInitialization(module, sink)` (line 16399) | [slang-ir-check-class-reference-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-check-class-reference-initialization.cpp) | always, including when non-essential validation is off | Reports an error wherever a constructor, an `out` parameter or a local variable lets a class reference be observed before it is assigned (E41038-E41044). A class reference is never null in the language, so this is a language rule and not a lint, which is why it is outside the `shouldRunNonEssentialValidation` block. It runs before SSA construction (C1) because it reads the `var`s that lowering emitted, and the SSA and SCCP passes would fold away the shape it looks for. For storage whose type depends on a type parameter it records deferred checks that the post-link `checkSpecializedClassReferenceInitialization` resolves per specialization. |

## Phase C: Mandatory optimization passes

Spans lines 16401-16486. This phase establishes SSA,
constant-propagates with `applySparseConditionalConstantPropagation`,
performs an optional CFG simplification + peephole pair (gated on
`!minimumOptimizations`), runs a per-function DCE sweep, optionally
runs `invertLoops`, and finally enters the
`performMandatoryEarlyInlining` fixed-point loop.

```mermaid
flowchart TD
  cssa[constructSSA]
  sccp[applySparseConditionalConstantPropagation]
  minOptGate{"!minimumOptimizations?"}
  cfg[simplifyCFG]
  peep["peepholeOptimize (PeepholeOptimizationOptions::getPrelinking)"]
  dceLoop["for each IRGlobalValueWithCode in module: eliminateDeadCode"]
  liGate{"CompilerOptionName::LoopInversion?"}
  inv[invertLoops]
  inlineLoop["performMandatoryEarlyInlining fixed-point loop"]

  cssa --> sccp --> minOptGate
  minOptGate -- yes --> cfg --> peep --> dceLoop
  minOptGate -- no --> dceLoop
  dceLoop --> liGate
  liGate -- yes --> inv --> inlineLoop
  liGate -- no --> inlineLoop
```

| # | Pass | File | Gate | Notes |
|---|---|---|---|---|
| C1 | `constructSSA(module)` | [slang-ir-ssa.cpp](../../../../source/slang/ir-passes/slang-ir-ssa.cpp) | always | Promotes addressable locals to SSA temporaries module-wide. Runs after the B8 class-reference check, which needs the unpromoted `var`s. |
| C2 | `applySparseConditionalConstantPropagation(module, nullptr, sink)` | [slang-ir-sccp.cpp](../../../../source/slang/ir-passes/slang-ir-sccp.cpp) | always | SCCP over the freshly constructed SSA. Besides folding, it reports integer results that are target-defined (W30005, for example `1 << 40`) and divisions by zero (E30002) once the lattice has converged, through `reportPendingFoldDiagnostics` (line 721). |
| C3 | `simplifyCFG(module, CFGSimplificationOptions::getDefault())` | [slang-ir-simplify-cfg.cpp](../../../../source/slang/ir-passes/slang-ir-simplify-cfg.cpp) | `!minimumOptimizations` | Removes empty/unreachable blocks. |
| C4 | `peepholeOptimize(nullptr, module, getPrelinking())` | [slang-ir-peephole.cpp](../../../../source/slang/ir-passes/slang-ir-peephole.cpp) | `!minimumOptimizations` | The pre-linking peephole subset; full peephole runs post-link. |
| C5 | per-function `eliminateDeadCode(func, dceOptions)` (lines 16421-16425) | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | always | One pass over every `IRGlobalValueWithCode` in `module->getGlobalInsts()`, with `keepExportsAlive`, `keepLayoutsAlive`, `useFastAnalysis` all set (lines 16416-16419). |
| C6 | `invertLoops(module)` | [slang-ir-loop-inversion.cpp](../../../../source/slang/ir-passes/slang-ir-loop-inversion.cpp) | `CompilerOptionName::LoopInversion` | Moves loop condition checks to the end of the loop and wraps the loop in an outer `if`, so SCCP can recognize loops that always execute at least once. |
| C7 | `performMandatoryEarlyInlining` fixed-point loop (lines 16460-16486) | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) (line 1029) | always (loop body) | Called as `performMandatoryEarlyInlining(module, &modifiedFuncs.getHashSet())`. Documented under [Loops in the pipeline](#loops-in-the-pipeline). Honors `[unsafeForceInlineEarly]` as a hard requirement, not a hint. |

C5 iterates over functions but not over passes; treat it as one
step in the pipeline whose effect happens to be per-function. The
`dceOptions` used here (`keepExportsAlive = true`,
`keepLayoutsAlive = true`, `useFastAnalysis = true`) are the same
options reused inside the Phase D stripping block and inside the
inlining loop.

## Phase D: Non-essential validation, stripping, and finalization

Spans lines 16488-16625. Phase D first runs a block of
optional dataflow validators (gated on
`shouldRunNonEssentialValidation`; when that option is off, only a
language-version-gated missing-return check survives), then strips front-end-only
decorations (with an obfuscation sub-gate that also requests a
source map), runs a final structural validation, and builds the
mangled-name → global-inst map used by the post-link `linkIR`.

```mermaid
flowchart TD
  neGate{"shouldRunNonEssentialValidation?"}
  mrGate{"languageVersion >= 202C?"}
  cmr2["checkForMissingReturns(target=None)"]
  crt[checkForRecursiveTypes]
  errGate{"sink.errorCount != 0?"}
  earlyExit["return module (no further passes)"]
  pce[propagateConstExpr]
  cuv[checkForUsingUninitializedValues]
  cmr["checkForMissingReturns(target=None)"]
  cau[checkAutoDiffUsages]
  cso[checkForOperatorShiftOverflow]
  lv2025{"languageVersion >= 2025?"}
  adge[addDecorationsForGenericsSpecializedWithExistentials]
  cmor[checkForMeshOutputReads]
  strip["IRStripOptions + stripFrontEndOnlyInstructions"]
  siwt[stripImportedWitnessTable]
  dceFinal[eliminateDeadCode]
  obGate{"shouldStripNameHints AND shouldHaveSourceMap?"}
  obfs[obfuscateModuleLocs]
  vMod[validateIRModuleIfEnabled]
  bmn[module.buildMangledNameToGlobalInstMap]

  neGate -- yes --> crt --> errGate
  errGate -- yes --> earlyExit
  errGate -- no --> pce --> cuv --> cmr --> cau --> cso --> lv2025
  lv2025 -- yes --> adge --> cmor
  lv2025 -- no --> cmor
  cmor --> strip
  neGate -- no --> mrGate
  mrGate -- yes --> cmr2 --> strip
  mrGate -- no --> strip
  strip --> siwt --> dceFinal --> obGate
  obGate -- yes --> obfs --> vMod
  obGate -- no --> vMod
  vMod --> bmn
```

| # | Pass | File | Gate | Notes |
|---|---|---|---|---|
| D1 | `checkForRecursiveTypes(module, sink)` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation` | Disallows recursive type definitions. |
| D2 | early return on error (lines 16493-16494) | [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) | `sink->getErrorCount() != 0` | If D1 (or any earlier diagnostic) raised an error, Phase D exits before propagation and the later passes. |
| D3 | `propagateConstExpr(module, sink)` | [slang-ir-constexpr.cpp](../../../../source/slang/ir-passes/slang-ir-constexpr.cpp) | `shouldRunNonEssentialValidation` | Propagates `constexpr`-ness through the dataflow and call graph. A transform as well as a check: every value it proves constant is retyped to the rate-qualified form `@ConstExpr T` by `markConstExpr` ([slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) line 10276). It diagnoses only where a `constexpr` demand cannot be met. |
| D4 | `checkForUsingUninitializedValues(module, sink)` | [slang-ir-use-uninitialized-values.cpp](../../../../source/slang/ir-passes/slang-ir-use-uninitialized-values.cpp) | `shouldRunNonEssentialValidation` | Dataflow check that requires SSA + SCCP from Phase C. |
| D5 | `checkForMissingReturns(module, sink, languageVersion, CodeGenTarget::None, true)` (line 16506) | [slang-ir-missing-return.cpp](../../../../source/slang/ir-passes/slang-ir-missing-return.cpp) | `shouldRunNonEssentialValidation`; also run from the `else` arm (line 16535) when validation is off but `languageVersion >= SLANG_LANGUAGE_VERSION_202C` | Note `target=None`: pre-link this is target-agnostic; later passes may re-run target-aware variants. For `languageVersion >= 202C` a missing return is an unconditional error (`MissingReturnNotAllowedInSlang202c`, [slang-ir-missing-return.cpp](../../../../source/slang/ir-passes/slang-ir-missing-return.cpp) line 38), which is why it is not left to the non-essential gate. |
| D6 | `checkAutoDiffUsages(module, sink)` | [slang-ir-check-differentiability.cpp](../../../../source/slang/ir-passes/slang-ir-check-differentiability.cpp) | `shouldRunNonEssentialValidation` | Validates bodies of `[Differentiable]` functions. |
| D7 | `checkForOperatorShiftOverflow(module, sink)` | [slang-ir-operator-shift-overflow.cpp](../../../../source/slang/ir-passes/slang-ir-operator-shift-overflow.cpp) | `shouldRunNonEssentialValidation` | Flags shift counts that are negative or at least the operand width, on the `kIROp_Lsh` and `kIROp_Rsh` insts that survive Phase C with a non-constant left operand; also flags `<<` on a narrow left operand. See the note below. |
| D8 | `addDecorationsForGenericsSpecializedWithExistentials(module, sink)` | [slang-ir-check-specialize-generic-with-existential.cpp](../../../../source/slang/ir-passes/slang-ir-check-specialize-generic-with-existential.cpp) | `shouldRunNonEssentialValidation` and `languageVersion >= 2025` | Slang 2025+ disallows specializing a generic with an existential type; this pass adds the diagnostic-bearing decoration. |
| D9 | `checkForMeshOutputReads(module, sink)` | [slang-ir-mesh-output-reads.cpp](../../../../source/slang/ir-passes/slang-ir-mesh-output-reads.cpp) | `shouldRunNonEssentialValidation` | Reading from mesh-shader outputs is not allowed. |
| D10 | `stripFrontEndOnlyInstructions(module, stripOptions)` (line 16578) | [slang-ir-strip.cpp](../../../../source/slang/ir-passes/slang-ir-strip.cpp) (line 50) | always | `stripOptions.shouldStripNameHints = shouldObfuscateCode()` (line 16568); `stripSourceLocs = false` (line 16577 — the obfuscation pass below produces new locs). |
| D11 | `stripImportedWitnessTable(module)` | [slang-ir-strip.cpp](../../../../source/slang/ir-passes/slang-ir-strip.cpp) (line 55) | always | For every global witness table (or generic returning one) that carries `IRImportDecoration`, removes the *nested* witness tables held directly as its children; the table's other entries are left in place. |
| D12 | `eliminateDeadCode(module, dceOptions)` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | always | Cleans up everything orphaned by D10/D11, keeping exports and layouts. |
| D13 | `obfuscateModuleLocs(module, sourceManager)` | [slang-ir-obfuscate-loc.cpp](../../../../source/slang/ir-passes/slang-ir-obfuscate-loc.cpp) | `stripOptions.shouldStripNameHints && shouldHaveSourceMap()` | Generates obfuscated source locations and the matching source map. |
| D14 | `validateIRModuleIfEnabled(compileRequest, module)` (line 16609) | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) (line 514) | always | Structural sanity check after stripping. |
| D15 | `module->buildMangledNameToGlobalInstMap()` (line 16625) | [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) (line 5318) | always | Builds the lookup index `linkIR` later needs. |

The diagnostics the validators in this block emit, with a minimal
input that triggers each:

| # | Diagnostic | Minimal trigger |
|---|---|---|
| D1 | `E41001` *type contains cyclic reference* | `struct Bad { Bad next; }` |
| D3 | `E40013` *argument is not a compile-time constant* | passing a `uniform` to a parameter whose type is `constexpr` — this is the call-argument form, reported per argument index at [slang-ir-constexpr.cpp](../../../../source/slang/ir-passes/slang-ir-constexpr.cpp) line 556 |
| D3 | `E40012` *expected a compile-time constant* | the general form: any instruction a `constexpr` context demands be constant and that propagation could not make so (line 675 of the same file, plus the front-end site at [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 7581). A call argument that cannot be marked constexpr immediately reports `E40013` instead; a constexpr demand propagated backwards onto an argument's producing instruction can still end here (see `tests/diagnostics/constexpr-diagnostic-location.slang` lines 36-37) |
| D4 | `W41016` *use of uninitialized variable* | `int x; buf[0] = x;` |
| D5 | `W41010` *non-void function does not return in all cases* | `int f(int x) { if (x > 0) return 1; }` |
| D6 | `E41022` *derivative cannot be propagated through non-differentiable call* | a `[Differentiable]` function calling one that has no derivative |
| D7 | `W41030` *left shift overflow* | `a << 40` where `a` is a `uniform int` |
| D7 | `W41045` *right shift overflow* | `a >> 40` where `a` is a `uniform int` |
| D7 | `W41034` *left shift on narrow integer type* | `s << n` where `s` is a `uniform int16_t` and `n` a `uniform int` — the left operand is narrower than 32 bits and the shift amount is not a literal |
| D9 | `E54005` *cannot read values from mesh shader outputs* | reading `verts[0].pos` back after writing it |
| C2 | `W30005` *target-defined value* | `int one = 1; buf[0] = one << 32;` — both operands are constants after SSA construction, so SCCP reports it instead of D7 |

D7 sees only the shifts whose left operand is not a constant, which
is why the triggers above shift a `uniform` rather than a literal.
`checkForOperatorShiftOverflow` walks `kIROp_Lsh` and `kIROp_Rsh`
instructions and compares a literal right operand against the width
of the left operand's element type, skipping a shift whose left
operand is an `IRIntLit`. A shift of two constants is the business of
C2: SCCP no longer gives such a shift a value when the result is
target-defined (a count that is negative or at least the width of the
shifted type; `evalLsh` at line 1129 of
[slang-ir-sccp.cpp](../../../../source/slang/ir-passes/slang-ir-sccp.cpp)
goes through `genEvalImpl`), and instead reports `W30005` once the
lattice has converged (`reportPendingFoldDiagnostics`, line 721). The
shift therefore stays in the IR, and the left-operand test keeps D7
from reporting it a second time. `W41034` covers the complementary
case: a *non*-literal shift amount whose type is wider than a narrow
(under 32-bit) left operand of a `<<`, where Slang — unlike C — does
not promote before shifting.

Note that the `if (compileRequest->optionSet.shouldDumpIR())` block
between D14 and D15 (lines 16613-16623, tagged `"LOWER-TO-IR"`) is an
optional dump, not a pipeline step; it does not mutate the module.

## Conditional gates

### Option-set toggles

| Toggle | Accessor | Gates |
|---|---|---|
| Minimum optimizations | `linkage->m_optionSet.shouldPerformMinimumOptimizations()` | C3, C4, and the inner per-modified-function simplification cluster inside the Phase C inlining loop. |
| Non-essential validation | `linkage->m_optionSet.shouldRunNonEssentialValidation()` | D1, D3-D9. D5 additionally runs, for `languageVersion >= 202C` only, when this option is off. B8 is not gated: the class-reference rule is a language rule. |
| Obfuscation | `linkage->m_optionSet.shouldObfuscateCode()` | The `shouldStripNameHints` flag in D10 and (with `shouldHaveSourceMap()`) D13. |
| Source map | `linkage->m_optionSet.shouldHaveSourceMap()` | D13 (only when `shouldStripNameHints` is also true). |
| Loop inversion | `linkage->m_optionSet.getBoolOption(CompilerOptionName::LoopInversion)` | C6. |
| Trace coverage (`-trace-coverage`) | `linkage->m_optionSet.getBoolOption(CompilerOptionName::TraceCoverage)` | Sets `context->traceCoverage`; does **not** directly gate a pass in this pipeline, but propagates into per-decl lowering inside A6/A7. |
| Trace function coverage (`-trace-function-coverage`) | `linkage->m_optionSet.getBoolOption(CompilerOptionName::TraceFunctionCoverage)` | Sets `context->traceFunctionCoverage`; like `TraceCoverage`, it influences per-decl lowering (function-entry counters) rather than gating a pass here. |
| Trace branch coverage (`-trace-branch-coverage`) | `linkage->m_optionSet.getBoolOption(CompilerOptionName::TraceBranchCoverage)` | Sets `context->traceBranchCoverage`; influences per-decl lowering (per-branch-arm counters) rather than gating a pass here. |
| Debug info | `linkage->m_optionSet.getDebugInfoLevel()` | A4 and A5 (any level above `None`), B7 (`Standard` or higher). The level is cached once on `context->debugInfoLevel` at line 16228 and every gate below reads that field. |
| Include source in debug info | `linkage->m_optionSet.shouldIncludeSourceInDebugInfo()`, i.e. `getBoolOption(CompilerOptionName::DebugInfoIncludeSource)` | Not a pass gate: it widens A4 so that `IRDebugSource` carries the source *text* even at `Minimal` debug-info level. It does **not** enable A4 on its own — `debugInfoLevel != None` is still required. |

The three trace-coverage fields are read out of the option set at
lines 16229-16233 and consumed during the Phase A decl walk, which
emits `kIROp_IncrementCoverageCounter` before every executable
statement (line 10284), `kIROp_IncrementFunctionCoverageCounter` at
the head of each lowered function body (line 15068), and
`kIROp_IncrementBranchCoverageCounter` on each `if` arm,
loop-condition arm, `switch` arm, and arm of a scalar `?:` or a
short-circuit `&&` / `||` expression, all through
`emitBranchCoverageMarker` (line 4266). Because they come
from lowering rather than from a pass, all three are already present
in the pre-link IR; the pass that turns them into stores through the
synthesized `__slang_coverage` buffer (`instrumentCoverage`, the
`SLANG_PASS` at line 1460 of [slang-emit.cpp](../../../../source/slang/slang-emit.cpp))
runs post-link.

### Context predicates

| Predicate | Effect |
|---|---|
| `sink->getErrorCount() != 0` | D2 — Phase D returns early if any earlier diagnostic raised an error. |
| `moduleDecl->findModifier<ExperimentalModuleAttribute>()` | Adds `kIROp_ExperimentalModuleDecoration` (A3). |
| `moduleDecl->findModifier<NVAPISlotModifier>()` | Adds the NVAPI slot decoration (A9). |

### Per-translation-unit predicates

| Predicate | Effect |
|---|---|
| `moduleDecl->languageVersion >= SlangLanguageVersion::SLANG_LANGUAGE_VERSION_2025` | Gates D8 (`addDecorationsForGenericsSpecializedWithExistentials`). |
| `moduleDecl->languageVersion >= SlangLanguageVersion::SLANG_LANGUAGE_VERSION_202C` | Gates the D5 call in the `else` arm, taken when `shouldRunNonEssentialValidation()` is false (the missing-return error is unconditional from 202C). |

D8 does not diagnose. It only attaches
`IRDisallowSpecializationWithExistentialsDecoration` to the offending
`specialize` instruction (line 69 of
[slang-ir-check-specialize-generic-with-existential.cpp](../../../../source/slang/ir-passes/slang-ir-check-specialize-generic-with-existential.cpp));
the error a user sees, `E33180` *cannot specialize generic with
existential type*, is raised post-link by the typeflow specialization
pass (`emitExistentialSpecializationDiagnostic`, line 8418 of
[slang-ir-typeflow-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-typeflow-specialize.cpp),
covered by [05-ir-passes.md](05-ir-passes.md)). That pass also
recognizes the shape by scanning function bodies when the decoration
is absent (`isInvalidExistentialSpecialization`, line 229), so
turning off non-essential validation — and with it D8 — does not make
the error go away.

## Loops in the pipeline

The pre-link pipeline contains **exactly one** pass-level loop:
the unbounded `for(;;)` `performMandatoryEarlyInlining` fixed point
at lines 16460-16486. There is no iteration count cap; termination
depends entirely on the passes reporting no further change.

```mermaid
flowchart TD
  start["modifiedFuncs.clear()"]
  pmei["changed = performMandatoryEarlyInlining(module, &modifiedFuncs)"]
  changedGate{changed?}
  pogs["changed = peepholeOptimizeGlobalScope(nullptr, module)"]
  minOptGate{"!minimumOptimizations?"}
  funcLoop["for func in modifiedFuncs:"]
  fcssa[constructSSA]
  fsccp[applySparseConditionalConstantPropagation]
  fpeep[peepholeOptimize]
  fcfg["simplifyCFG (getFast)"]
  fdce[eliminateDeadCode]
  endGate{any change this iteration?}
  done([fall through to Phase D])

  start --> pmei --> changedGate
  changedGate -- no --> done
  changedGate -- yes --> pogs --> minOptGate
  minOptGate -- yes --> funcLoop --> fcssa --> fsccp --> fpeep --> fcfg --> fdce --> endGate
  minOptGate -- no --> endGate
  endGate -- yes --> start
  endGate -- no --> done
```

The outer `for(;;)` reuses a single `changed` flag.
`performMandatoryEarlyInlining` sets it first; if inlining reports
`false`, the `if (changed)` block is skipped and the loop breaks
immediately. If inlining reports `true`, `changed` is then
**overwritten** by the `peepholeOptimizeGlobalScope` result — the
inlining `true` is not carried directly into the termination
test — and, when `!minimumOptimizations`, the per-modified-function
cluster (`constructSSA` → `applySparseConditionalConstantPropagation`
→ `peepholeOptimize` → `simplifyCFG` with `getFast()`) OR-assigns
its results into `changed` (the trailing `eliminateDeadCode` call
does not). The loop breaks once this final `changed` value is
`false`.

The per-function DCE sweep at C5 (lines 16421-16425) iterates over
functions but not over passes — it is one pipeline step whose
effect happens to be per-function, not a loop in the pipeline
sense. The same applies to A6 (`lowerFrontEndEntryPointToIR` per
entry point) and A7 (`ensureAllDeclsRec` per module-decl member):
they are per-element iterations of a single pipeline step.

## Notable passes

### `prelinkIR`

Lives at line 2680 of
[slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp).
Despite the name, it is **not** the same as the post-link
`linkIR` (line 2226 of the same file). `prelinkIR` runs once per
translation unit, before optimization, and its entire work list is
the `externalSymbolsToPrelink` list it is handed. That list has
two producers in
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp):

- `lowerFuncDeclInContext` adds the imported `IRFunc` (line 14557)
  whenever it is about to lower a decl that is both in a different
  module and `[__unsafeForceInlineEarly]`, as decided by
  `isDeclInDifferentModule` (line 782) and `isForceInlineEarly`
  (line 787) at line 14537. These are the cross-module
  force-inline-early functions whose bodies the
  mandatory-early-inlining loop in Phase C will need.
- `tryBorrowInterfaceFromOwningModule` (line 12622), called from
  `visitInterfaceDecl`, adds the owning module's interface symbol
  (line 12719) for every interface owned by another module, instead of
  re-deriving that interface from the AST. It declines (and the
  interface is derived as before) when the linkage name would be
  obfuscated, when the decl has no owning module or that module has
  no lowered IR yet, and when no interface is registered under the
  mangled name. It emits a bodiless declaration with the same mangled
  name and, through `reproduceInterfaceDecorationsReadBeforePrelink`
  (line 12569), the `IRComInterfaceDecoration` that
  `visitInheritanceDecl` reads before prelink runs.

So the list is not only force-inline-early functions: it is the set of
cross-module definitions that lowering chose to supply by cloning
rather than by deriving.

For each entry, `prelinkIR` looks up the same mangled name in the
current module, strips that placeholder's `IRLinkageDecoration`,
clones the imported definition in its place, and
`replaceUsesWith`es the placeholder (lines 2729-2752). The
placeholder is deliberately left parented in the module tree until
after `replaceUsesWith` so that insts nested inside it — for
example a `specialize` inside a generic's body that refers to the
generic itself — do not become orphaned mid-clone.

Cloning is shallow by default. `IRPrelinkContext::maybeCloneValue`
(line 2553) overrides the generic spec-context behavior so that a
`kIROp_Func` is cloned *with* its body only when it carries
`IRUnsafeForceInlineEarlyDecoration` (line 2645); a `Generic`,
`GlobalVar`, `GlobalParam`, `GlobalConstant`, `StructKey`,
`InterfaceRequirementEntry`, `GlobalGenericParam` or `InterfaceType`
is cloned in full through `cloneGlobalValueImpl`, and a witness table,
other func, struct, class or enum is cloned as a bodiless declaration
marked `[Import]`. A symbol whose mangled name is already present in
the current module is reused rather than re-cloned, and `[Import]`-origin
clones are registered under their mangled name for the same reason.
That is what keeps prelink from transitively dragging in an imported
module's whole call graph.

`linkIR`, by contrast, runs inside `linkAndOptimizeIR`
(see [../target-pipelines/](../target-pipelines)) once the
program has been composed for a target, and pulls in every
referenced symbol from every imported module.

Before cloning, `prelinkIR` calls `_ensureLinkingInfo()` on every
stable input module (the current module's dependencies plus the
core modules), but **not** on `irModule` itself (lines 2703-2724) —
prelink mutates `irModule` by replacing declarations with cloned
definitions, and the per-module linking-info cache assumes the
module is frozen once built. The linking-info cache (a module-owned
acceleration structure built once per module) lets both `prelinkIR`
and `linkIR` look up exported symbols, global params, known
builtins, and per-target annotations without rescanning the global
instruction list or walking high-fanout use lists. It is a
performance cache only; it does not change which symbols are
imported.

#### Why prelink never prunes auto-diff artifacts

`IRSharedSpecContext` (line 45) carries an `isFinalCodegenLink`
flag (line 67) that is **false** for `prelinkIR` and set to `true`
only by `linkIR` (line 2301). The flag feeds
`canPruneAutodiffLinkArtifacts()` (line 84), which is
`isFinalCodegenLink && !useAutodiff`. Two clone-time decisions read
that predicate:

- `cloneAnnotations` (line 229) returns without cloning any
  module-scope `IRAnnotation` when pruning is allowed. Every
  `AnnotationKind` is differentiability-related, so the skip is
  wholesale; a `static_assert` on `AnnotationKind::CountOf` guards
  against a future non-autodiff kind being dropped silently.
- `shouldDeepCloneWitnessTable` (line 759) returns
  `!canPruneAutodiffLinkArtifacts()` for a witness table whose
  `IRKnownBuiltinDecoration` names a differentiable interface
  (`isDifferentiableInterfaceBuiltin` in
  [slang-ast-support-types.h](../../../../source/slang/ast/slang-ast-support-types.h)
  line 270). Deep-cloning such a table drags the entire derivative
  closure of its concrete type through every downstream pass. The
  differentiable-interface arm is reached only after the
  unconditional keep-alive cases (user `export`, COM interface,
  dynamic-dispatch type conformance), which return `true` first
  because their entries can never be recovered on demand. Even when
  the arm does allow pruning, deferral is partial:
  `cloneWitnessTableImpl` still eagerly clones entries keyed by an
  `IRBuiltinRequirementKey` (`Differential`, `dzero`, `dadd`), which
  have no mangled name to defer on; only the mangled-name-keyed
  derivative methods are held back.

Because `prelinkIR` leaves `isFinalCodegenLink` false, the shared
predicate disables pruning: prelink always clones annotations, and
`shouldDeepCloneWitnessTable` would not defer differentiable-interface
entries. That predicate is not the whole prelink story, though.
`IRPrelinkContext::maybeCloneValue` (line 2635) handles
`kIROp_WitnessTable` itself by creating the table with cloned types and
cloning only its decorations (lines 2669-2675), bypassing
`cloneWitnessTableImpl` and the deep-clone decision; a witness table
reached through that override can therefore stay a declaration without
entries. Keeping the pruning policy off is deliberate. The module `prelinkIR` mutates
is the one cached on `Module::m_irModule`; it stays live past the
link, can be serialized (the core module is), and is reused for
every subsequent target and entry point, so it must remain complete
and self-consistent. Pruning is only sound in `linkIR`, whose output
is a throw-away per-target copy where deferred witness-table entries
can be cloned on demand by mangled name.

Neither policy changes emitted code, so that is the wrong place to
look for the difference. The comment on
`canPruneAutodiffLinkArtifacts` (lines 69-84) states the cost it is
avoiding: in a program that never differentiates, the artifacts are
dragged through specialization, `simplifyIR`, and DCE before DCE
finally removes them — the compile-time regression tracked as issue
#11781 (introduced by PR #9808). What differs is therefore an intermediate module shape, and it
has names to look for: module-scope `IRAnnotation` insts, and the
mangled-name-keyed derivative entries of a differentiable-interface
witness table. No dump isolates them, though. `linkIR` is called
directly at line 1147 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp) rather than
through the `SLANG_PASS` wrapper that gives every post-link pass an
`### AFTER <pass>:` block under `-dump-ir`
([slang-pass-wrapper.cpp](../../../../source/slang/ir-passes/slang-pass-wrapper.cpp)
lines 79-84), so the earliest post-link listing already has a pass of
further transformation applied to it, while the `### LOWER-TO-IR:`
block is the prelinked module.

Note that `prelinkIR` still computes
`sharedContext.useAutodiff = doesModuleUseAutodiff(irModule)` at
line 2686, and `doesModuleUseAutodiff` (line 2190) is a full
recursive walk of the module inst tree via `containsTranslateInst`
(line 2162) rather than a scan of module-scope insts only, because
an `IRTranslateBase` request cannot hoist out of a generic body it
depends on. Since `useAutodiff` is only ever read through
`canPruneAutodiffLinkArtifacts()`, and that predicate is
short-circuited to `false` by `isFinalCodegenLink` inside prelink,
the value prelink computes has no observable effect on prelink's
output.

### `lowerErrorHandling`

Lives at line 242 of
[slang-ir-lower-error-handling.cpp](../../../../source/slang/ir-passes/slang-ir-lower-error-handling.cpp).
Rewrites every throwing function so that it returns a
`Result<T,E>` value, and every `tryCall` so that it becomes an
ordinary `call` followed by an `ifElse` on the result tag. After
B2 the IR is free of `throw` / `tryCall` and downstream passes can
ignore error-handling shape entirely.

### `lowerDefer`

Lives at line 277 of
[slang-ir-lower-defer.cpp](../../../../source/slang/ir-passes/slang-ir-lower-defer.cpp),
and is declared with a precise contract in
[slang-ir-lower-defer.h](../../../../source/slang/ir-passes/slang-ir-lower-defer.h):
for each `IRDefer`, it duplicates the defer's child instructions to
the end of every dominated block whose terminator jumps somewhere the
defer does not dominate — that is, at every point where control
leaves the deferred region — and then removes all `IRDefer` insts.
Because it rewrites blocks, it invalidates cached analyses on each
function it touches. Running it here means no downstream pass has to
know that `IRDefer` exists.

### `synthesizeBitFieldAccessors`

Lives at line 163 of
[slang-ir-bit-field-accessors.cpp](../../../../source/slang/ir-passes/slang-ir-bit-field-accessors.cpp).
The accessor functions are intentionally placed **before** the
mandatory-early-inlining loop so the loop can inline them and the
inner simplification cluster can reduce the resulting shift/mask
sequences.

### `lowerExpandType`

Lives at line 146 of
[slang-ir-lower-expand-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-expand-type.cpp).
Rewrites `IRExpandType` so the pattern type is nested **inside**
`IRExpand` as its child, instead of being a same-level sibling.
This unifies the specialization logic for variadic generics at the
type and value level — only one specialization implementation
needs to understand `IRExpand`.

### `checkClassReferenceInitialization`

Lives at line 1257 of
[slang-ir-check-class-reference-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-check-class-reference-initialization.cpp).
For each function (and each innermost function of a generic) it finds
the *tracked storage* that lowering decorated as holding a class
reference — the object under construction in a constructor, an `out`
parameter, or a local variable — and runs a forward must-analysis over
the control-flow graph: a part of the storage is assigned at the start
of a block only if it is assigned at the end of every predecessor.
Reads and returns of a part that is not assigned on every path are
errors. The pass runs here, on the IR as lowered, because SSA
construction and constant propagation (C1, C2) would fold away the
unassigned path it looks for; for storage whose type depends on a
type parameter it emits a `DeferredClassReferenceCheck` that the
post-link `checkSpecializedClassReferenceInitialization` (same file)
reports per specialization. See [05-ir-passes.md](05-ir-passes.md) for
where that post-link check runs.

### `performMandatoryEarlyInlining` and the surrounding loop

Lives at line 1029 of
[slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp).
Inlines eligible call sites of functions marked
`[unsafeForceInlineEarly]`, with no profitability heuristic. Eligibility
is still checked: `canInline` (line 213 of the same file) rejects some
callees, for example generic-assembly bodies. Only the inlined call is
removed; a tagged function that is exported can survive DCE, because
`keepExportsAlive` is enabled for the pre-link DCE.
The loop exists because inlining one body can expose another
`[unsafeForceInlineEarly]` call inside, and because the inner
simplification cluster can produce new opportunities that further
inlining benefits from.

### `stripFrontEndOnlyInstructions`

Lives at line 50 of
[slang-ir-strip.cpp](../../../../source/slang/ir-passes/slang-ir-strip.cpp);
the decision is made by `_shouldStripInst` (line 11), which walks
the whole module inst tree. "Front-end-only" is a short, explicit
list: `IRHighLevelDeclDecoration` and `IRInParamProxyVarDecoration`
are always removed, and `IRNameHintDecoration` is removed only when
`options.shouldStripNameHints` is set. The pass can also clear every
`sourceLoc` when `options.stripSourceLocs` is set, but the pre-link
caller never asks for that (line 16577 sets it to `false`
unconditionally). The intent is documented by the comment at lines
16544-16558 of
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp):
the mandatory passes use `IRHighLevelDeclDecoration` to point
diagnostics back at AST-level code, but letting that information
reach code generation would blur the layering, so it is dropped at
the phase boundary.

### `obfuscateModuleLocs`

Lives at line 64 of
[slang-ir-obfuscate-loc.cpp](../../../../source/slang/ir-passes/slang-ir-obfuscate-loc.cpp);
called at line 16595. Runs only when both `shouldObfuscateCode()` and
`shouldHaveSourceMap()` are true — that is, the user wants
obfuscated source locations **and** the ability to map them back
to actual source via a side-channel source map. This pre-link
stripping block sets `stripOptions.stripSourceLocs = false`
unconditionally, so locs are never stripped here; if obfuscation is
enabled without a source map, name hints are stripped but
`obfuscateModuleLocs` does not run and the original locs are left in
place.

### `module->buildMangledNameToGlobalInstMap`

Lives at line 5202 of
[slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) and is called
at line 16625, the very last statement before
`generateIRForTranslationUnit` returns the module for caching on
`Module::m_irModule`. The
lookup it builds is the index `linkIR` consumes to resolve cross-
module references during the post-link pipeline.

## Adjacent constructs

### `prelinkIR` and the link step

`prelinkIR` is named for the fact that it runs **before** the
mandatory optimization passes; it does not stand in for the
post-link `linkIR`. The two functions consume different inputs
(`prelinkIR` consumes the current translation unit plus the
`externalSymbolsToPrelink` set of imported force-inline-early functions and borrowed interfaces; `linkIR` consumes the composed
program's full module set) and run at different times in the
overall flow. They also differ in how much of what they touch they
are allowed to discard: `linkIR` announces itself as the final
code-generation link by setting
`IRSharedSpecContext::isFinalCodegenLink`, which licenses it to
prune auto-diff link artifacts from a program that never
differentiates, while `prelinkIR` leaves the flag false because its
output is the long-lived, potentially serialized module IR. See
[`prelinkIR`](#prelinkir) above for the mechanism.

### `SpecializedComponentTypeIRGenContext::process`

Lives at line 16631 of
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp)
(its `process` method begins at line 16639, and the public entry
point `generateIRForSpecializedComponentType` at line 16768). This
routine builds a
small IR module for a
`SpecializedComponentType` that records how specialization
arguments bind to specialization parameters. It does **not** run
the mandatory-optimization passes documented on this page —
specialized-component modules carry only specialization bindings
and witness tables, and are designed to be linked in alongside
the per-translation-unit IR module before `linkAndOptimizeIR`
runs. The only step it shares with Phase D is
`module->buildMangledNameToGlobalInstMap()` (line 16669), which it
needs for the same reason: `linkIR` resolves cross-module references
by mangled name.

### `TargetProgram::createIRModuleForLayout`

Lives at line 17201 of
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp).
It produces a separate, per-target IR module that carries target
layout metadata: import stubs for globals and entry points, the
`IRLayoutDecoration`s on those stubs and on the module instruction
together with the layout instructions they reference, and
capability decorations on the entry-point stubs that need them. It
contains no executable bodies, does **not** copy the executable IR,
and does **not** run the mandatory passes. See [04c-layout-ir.md](04c-layout-ir.md) for
the full deep dive.

## See also

- [03-semantic-check.md](03-semantic-check.md)
- [04-ast-to-ir.md](04-ast-to-ir.md)
- [05-ir-passes.md](05-ir-passes.md)
- [04c-layout-ir.md](04c-layout-ir.md)
- [../ir-reference/index.md](../ir-reference/index.md)
- [../target-pipelines/index.md](../target-pipelines/index.md)
