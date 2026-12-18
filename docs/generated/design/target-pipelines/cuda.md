---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:22:53Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 519514e49abc364b5bb91ba1c04d88e67f8874dc77376f4c32e25cd805752b2b
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# CUDA Target Pipeline

This page documents the ordered IR-pass and downstream-binary
sequence executed when Slang compiles for the CUDA target family.
It is written for compiler developers who need to locate the CUDA
pass order, the gate that selects a given pass, and the OptiX
handling within it.
The corresponding `CodeGenTarget` values are `CUDASource`,
`CUDAHeader`, and `PTX` — spelled `-target cuda` (or `cu`),
`-target cuh`, and `-target ptx` on the `slangc` command line
([slang-type-text-util.cpp line 82-84](../../../../source/core/slang-type-text-util.cpp)).
A final `PTX` request does **not** drive
`linkAndOptimizeIR` or the emit pipeline with `CodeGenTarget::PTX`
directly: `emitWithDownstreamForEntryPoints` first maps `PTX` to
its source target via `_getDefaultSourceForTarget`, which returns
`CodeGenTarget::CUDASource`
([slang-code-gen.cpp line 268-269](../../../../source/slang/slang-code-gen.cpp)),
then runs `emitEntryPointsSource` on a `CodeGenContext` built with
that `CUDASource` target
([slang-code-gen.cpp line 521-525](../../../../source/slang/slang-code-gen.cpp)).
The whole IR pipeline described below therefore sees
`CUDASource`, and the resulting CUDA C++ source is handed to nvrtc
(or the runtime CUDA compiler) for PTX generation as a separate
downstream step: `findDownstreamCompiler` picks the compiler, the
source and its extension tracker travel in a `DownstreamCompileInput`,
and `compileSourceWithDownstream` runs the compile without emitting
again. `CUDAHeader` has no such mapping: it keeps its own
target value through `emitEntryPointsSource`
([slang-code-gen.cpp line 1418-1433](../../../../source/slang/slang-code-gen.cpp)),
which explains the `CUDAHeader`-only differences below. The only
switch arm that names `PTX` is `synthesizeActiveMask` (line 2530),
unreachable under the ordinary downstream path. All three targets
share most of the IR pipeline via `isCUDATarget(targetRequest)`.

This page complements
[../pipeline/05-ir-passes.md](../pipeline/05-ir-passes.md), which
is an unordered topical catalog of every IR pass. The pass sequence
below is **not** unconditional: most backend passes are gated on
flags in the `RequiredLoweringPassSet` computed by
`calcRequiredLoweringPassSet` (line 435 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp)), so a
pass runs only when the linked IR contains the construct it handles.
The `Gate` column of each phase table names the flag; see
[Conditional gates](#conditional-gates). Branches gated on a sibling
target (SPIR-V, HLSL, Metal, WGSL, GLSL, CPP / Host) are filtered out
of the diagrams and tables. CUDA shares a few arms with CPU / Metal
(`undoParameterCopy`, `transformByValueParamsToBorrows`,
`introduceExplicitGlobalContext`, `expandAutodiffParameterContexts`);
the other targets in those arms are documented on their own pages.

## Source

- [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) —
  `linkAndOptimizeIR` (line 1112) is the orchestrator;
  `calcRequiredLoweringPassSet` (line 435) computes the
  per-module gate predicate it consults;
  `emitEntryPointsSourceFromIR` (line 3197) constructs the
  `CUDASourceEmitter` and emits CUDA C++ text.
- [slang-emit-cuda.cpp](../../../../source/slang/emission/slang-emit-cuda.cpp)
  — `CUDASourceEmitter` implementation.
- [slang-emit-cpp.cpp](../../../../source/slang/emission/slang-emit-cpp.cpp)
  — `CPPSourceEmitter` base class that `CUDASourceEmitter`
  inherits from.
- [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
  — shared C-like emitter base.
- [slang-ir-cuda-immutable-load.cpp](../../../../source/slang/ir-passes/slang-ir-cuda-immutable-load.cpp)
  — `lowerImmutableOrAlignedBufferLoadForCUDA` (line 569).
- [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp)
  — `legalizeEntryPointVaryingParamsForCUDA` (line 2800) and
  `legalizeOptiXReportIntersectionsForCUDA` (line 2810).
- [slang-ir-optix-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-optix-entry-point-uniforms.cpp)
  — `collectOptiXEntryPointUniformParams` (line 276).
- [slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp)
  — `transformByValueParamsToBorrows` and
  `translateEntryPointInParamToBorrow`.
- [slang-ir-expand-autodiff-parameter-contexts.cpp](../../../../source/slang/ir-passes/slang-ir-expand-autodiff-parameter-contexts.cpp)
  — `expandAutodiffParameterContexts` (line 220).
- [slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp)
  — `removeTorchAndCUDAEntryPoints`, `removeTorchKernels`,
  `lowerBuiltinTypesForKernelEntryPoints`, `handleAutoBindNames`.
- [slang-ir-synthesize-active-mask.cpp](../../../../source/slang/ir-passes/slang-ir-synthesize-active-mask.cpp)
  — `synthesizeActiveMask`.
- [slang-target-program.h](../../../../source/slang/slang-target-program.h)
  / [slang-compiler-options.h](../../../../source/slang/slang-compiler-options.h)
  — gate sources.

## High-level phase diagram

```mermaid
flowchart TD
  entry[emitEntryPointsSourceFromIR]
  entry --> linkOpt[linkAndOptimizeIR]
  linkOpt --> phaseA["Phase A: Link and entry-point prep<br/>(OptiX uniform handling)"]
  phaseA --> phaseB["Phase B: Specialization and type legalization<br/>(some passes skipped via<br/>shouldLegalizeExistentialAndResourceTypes=false)"]
  phaseB --> phaseC["Phase C: CUDA legalization, lowering, phi elimination"]
  phaseC --> phaseD["Phase D: CUDA C++ emit + nvrtc downstream"]
  phaseD --> artifact[CUDA source / header / PTX]
```

A defining feature of the CUDA pipeline: at line 3339 of
`slang-emit.cpp`, `emitEntryPointsSourceFromIR` sets
`shouldLegalizeExistentialAndResourceTypes = false` for the CUDA
source language (the `SourceLanguage::CPP`, `C`, and `CUDA` arm),
which causes several Phase-B passes inside `linkAndOptimizeIR` to
take their `else` branches or be skipped. A second option,
`targetCanEmitGlobalInitializer` (line 3328), comes from
`canTargetEmitGlobalInitializers`, which returns `false` for
`CUDASource`; it keeps global-constant inlining on for CUDA.

## Phase A: Link and entry-point prep

Spans lines 1147-1608 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp) — from the
`linkIR` call to `lowerEnumType`. CUDA has
two arms it hits in this phase that other shader targets do not:

A final `PTX` request runs this pipeline as `CUDASource` (see the
intro); `CUDAHeader` runs it under its own target value.

- `collectOptiXEntryPointUniformParams` runs at line 1509
  (`case CUDASource: case CUDAHeader:` at lines 1507-1508) instead
  of `collectEntryPointUniformParams`. This handles OptiX's
  Shader Binding Table (SBT) entry-point uniform parameters
  through a CUDA/OptiX-specific scheme.
- `moveEntryPointUniformParamsToGlobalScope` is **skipped** for
  `CUDASource` / `CUDAHeader` (they are in the explicit case list
  at lines 1533-1545 whose only statement is `break`; the pass is
  in the `default` arm of the same switch, at line 1530).

`CUDASource` / `CUDAHeader` are also in the explicit case list for
the `removeTorchAndCUDAEntryPoints` switch (lines 1550-1553) and
**skip** that pass too: their entry points are valid CUDA kernels.
The pass is at line 1556 in the `default` arm.

```mermaid
flowchart TD
  linkIRn[linkIR]
  rLM["removeLifetimeMarkers<br/>(!doesTargetSupportClassInstances)"]
  vaaaCuda["validateAndRemoveAssumeAddress<br/>(reqSet.assumeAddress; validate=false for CUDA)"]
  reqSet1[calcRequiredLoweringPassSet]
  stripDI[stripDebugInfo]
  ssbo[lowerGLSLShaderStorageBufferObjectsToStructuredBuffers]
  tEPInBorrow[translateEntryPointInParamToBorrow]
  rGC[replaceGlobalConstants]
  bES[bindExistentialSlots]
  iC[instrumentCoverage]
  cGUP[collectGlobalUniformParameters]
  cEPD[checkEntryPointDecorations]
  aDMD[addDenormalModeDecorations]
  cOEPUP["collectOptiXEntryPointUniformParams<br/>(CUDASource/CUDAHeader)"]
  skip_mEPUP["(skipped for CUDASource/CUDAHeader)<br/>moveEntryPointUniformParamsToGlobalScope"]
  skip_rTCEP["(skipped for CUDASource/CUDAHeader)<br/>removeTorchAndCUDAEntryPoints"]
  fCIM["finalizeCoverageInstrumentationMetadata<br/>(reqSet.coverageTracing)"]
  lLVC["lowerLValueCast<br/>(reqSet.lValueCast)"]
  lGMC["lowerGenerateAndMapComposite<br/>(reqSet.generateOrMapComposite)"]
  sML["specializeMatrixLayout<br/>(reqSet.unresolvedMatrixLayout)"]
  lET["lowerEnumType<br/>(reqSet.enumType)"]

  linkIRn --> rLM --> reqSet1 --> vaaaCuda --> stripDI --> ssbo --> tEPInBorrow --> rGC --> bES --> iC --> cGUP --> cEPD --> aDMD --> cOEPUP
  cOEPUP --> skip_mEPUP --> skip_rTCEP --> fCIM --> lLVC --> lGMC --> sML --> lET
```

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `linkIR` | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) | (always) | Plain call at line 1147, not a `SLANG_PASS`. Its result feeds the first `calcRequiredLoweringPassSet` scan at line 1191. |
| 1a | `removeLifetimeMarkers` | [slang-ir-explicit-ownership.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-ownership.cpp) | `!doesTargetSupportClassInstances(targetRequest)` (line 1185) | Lowering marks where local variables that can hold a class reference go out of scope; only host C++ targets support class instances, so on CUDA every such marker and temp scope is removed before any other pass sees it. |
| 2 | `validateAndRemoveAssumeAddress` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | `reqSet.assumeAddress` (line 1193) | **`validate = false` for CUDA** (line 1194: `!isCPUTarget(targetRequest) && !isCUDATarget(targetRequest)`); contrast with HLSL / Metal / WGSL / SPIR-V which validate. |
| 3 | `stripDebugInfo` | [slang-ir-strip-debug-info.cpp](../../../../source/slang/ir-passes/slang-ir-strip-debug-info.cpp) | `reqSet.debugInfo && (DebugInfoLevel::None \|\| target == HostVM)` (lines 1207-1209) | The `HostVM` disjunct does not apply to CUDA. `kIROp_DebugDeclare` now also sets `reqSet.debugInfo`. |
| 4 | `lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` | [slang-ir-lower-glsl-ssbo-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-glsl-ssbo-types.cpp) | `!isKhronosTarget && reqSet.glslSSBO` | CUDA is non-Khronos. |
| 5 | `translateEntryPointInParamToBorrow` | [slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp) | (always) | |
| 6 | `replaceGlobalConstants` | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) | (always) | |
| 7 | `bindExistentialSlots` | [slang-ir-bind-existentials.cpp](../../../../source/slang/ir-passes/slang-ir-bind-existentials.cpp) | `reqSet.bindExistential` | |
| 8 | `instrumentCoverage` | [slang-ir-coverage-instrument.cpp](../../../../source/slang/ir-passes/slang-ir-coverage-instrument.cpp) | `reqSet.coverageTracing` | The coverage buffer is packed into `GlobalParams` for CUDA. The call (line 1460) forwards `counterByteWidth` (default `kDefaultCoverageCounterByteWidth = 8`) and `coverageBoolean` (default off). |
| 9 | `collectGlobalUniformParameters` | [slang-ir-collect-global-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-collect-global-uniforms.cpp) | (always) | |
| 10 | `checkEntryPointDecorations` | [slang-ir-entry-point-decorations.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-decorations.cpp) | (always) | |
| 11 | `addDenormalModeDecorations` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Line 898. |
| 12 | `collectOptiXEntryPointUniformParams` | [slang-ir-optix-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-optix-entry-point-uniforms.cpp) | `case CUDASource / CUDAHeader` (line 1509) | All CUDA targets (incl. final `PTX`, which runs as `CUDASource`). Replaces `collectEntryPointUniformParams`; `moveEntryPointUniformParamsToGlobalScope` and `removeTorchAndCUDAEntryPoints` are both skipped for these arms. |
| 13 | `finalizeCoverageInstrumentationMetadata` | [slang-ir-coverage-instrument.cpp](../../../../source/slang/ir-passes/slang-ir-coverage-instrument.cpp) | `reqSet.coverageTracing` (line 1562) | **Material on CUDA.** Runs after entry-point uniform packing, where the coverage buffer is folded into the `GlobalParams` struct built by `collectGlobalUniformParameters`, and fills the `uniformOffset` / `uniformStride` fields of the buffer's synthetic-resource record in the post-emit metadata, which the host runtime reads to bind it. In emitted CUDA the buffer is a field of the struct passed as `SLANG_globalParams`, mangled as `_slang_coverage_0`; each entry is an atomic add, or a plain store of `1` under `-trace-coverage-boolean`. CUDA and CPU are the only targets that *diagnose* a missing uniform layout here: `Diagnostics::CoverageUniformLayoutUnavailable` (**`E45105`**, lines 1928-1931 of the pass file). Instrumentation is enabled by `TraceCoverage` / `TraceFunctionCoverage` / `TraceBranchCoverage` (slangc `-trace-coverage`, `-trace-function-coverage`, `-trace-branch-coverage`), read by `CodeGenContext::shouldTraceAnyCoverage`; `reqSet.coverageTracing` is set by the `kIROp_Increment*CoverageCounter` opcodes (slang-emit.cpp lines 641-645). |
| 14 | `lowerLValueCast` | [slang-ir-lower-l-value-cast.cpp](../../../../source/slang/ir-passes/slang-ir-lower-l-value-cast.cpp) | `reqSet.lValueCast` (line 1582) | `kIROp_InOutImplicitCast` / `kIROp_OutImplicitCast` are front-end-only, so the flag cannot be a false negative. |
| 14a | `lowerGenerateAndMapComposite` | [slang-ir-lower-generate-and-map-composite.cpp](../../../../source/slang/ir-passes/slang-ir-lower-generate-and-map-composite.cpp) | `reqSet.generateOrMapComposite` (line 1595) | Turns `kIROp_GenerateComposite` / `kIROp_MapComposite` (front-end-only, from the `slang.functional` intrinsics) into per-element loops before specialization. |
| 15 | `specializeMatrixLayout` | [slang-ir-specialize-matrix-layout.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-matrix-layout.cpp) | `reqSet.unresolvedMatrixLayout` (line 1601) | Runs before the first `simplifyIR`. The flag is set by a `kIROp_MatrixType` whose layout operand is missing or `SLANG_MATRIX_LAYOUT_MODE_UNKNOWN` (lines 697-706). |
| 16 | `lowerEnumType` | [slang-ir-lower-enum-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-enum-type.cpp) | `reqSet.enumType` (line 1607) | The flag is also set by `kIROp_CastEnumToInt` / `kIROp_CastIntToEnum` / `kIROp_EnumCast`, so the pass still runs when constant folding removed the last live `IREnumType` but left a cast behind. |

Filtered out for CUDA in this phase: the Host* arm of the
`collectEntryPointUniformParams` switch and the CPP / LLVM arms
(which run it with `alwaysCreateCollectedParam = true`).

## Phase B: Specialization and type legalization

Spans lines 1621-2351 of `slang-emit.cpp`, from the first
`simplifyIR` to `checkStaticAssert`. The second
`calcRequiredLoweringPassSet` scan runs mid-phase at line 1818,
after specialization has resolved generics. Its flags accumulate on
top of the post-link scan, so later gates read flags set by either
scan.

Where CUDA differs from the other targets:

1. `lowerCooperativeVectors` (line 2028) runs for `CUDASource` (and
   so a final `PTX` request) **only** if the target caps do not imply
   `optix_coopvec`, so OptiX hardware keeps the IR-level instruction.
   Only `CUDAHeader` reaches the `default` arm (line 2033) and runs it
   unconditionally.
2. `expandAutodiffParameterContexts` (line 1988) runs for
   `CUDASource` and Metal only; `CUDAHeader` does not match the
   `target == CodeGenTarget::CUDASource` test. See
   [Notable passes](#expandautodiffparametercontexts).
3. `lowerCombinedTextureSamplers` is **skipped** for CUDA. The
   `default` arm of the switch at line 2122 falls through into the
   named HLSL / Metal / WGSL cases only when
   `ArtifactDescUtil::isCpuLikeTarget(artifactDesc)` (line 2125)
   holds. CUDA is **not** CPU-like: a CUDA artifact is `Kind::Source`
   with payload `CUDA`
   ([slang-artifact-desc-util.cpp](../../../../source/compiler-core/slang-artifact-desc-util.cpp)
   lines 306-309), and for `ArtifactKind::Source` the predicate
   accepts only payload `C` or `Cpp` (line 612). So
   `performTypeInlining` and `checkGetStringHashInsts` **do** run for
   CUDA (rows 42 and 44).
4. `emitEntryPointsSourceFromIR` sets
   `options.shouldLegalizeExistentialAndResourceTypes = false` for the
   CUDA source language at line 3339, so the block at lines 2155-2241
   of `linkAndOptimizeIR` is skipped. That block holds
   `legalizeRayTracingPayloads` (line 2162; CPU and CUDA need no
   artificial payload), `legalizeExistentialTypeLayout`,
   `legalizeResourceTypes`, and the Metal-only `legalizeEmptyTypes`
   arm. The CPU/CUDA fallback `legalizeEmptyTypes` (line 2246, `else`
   arm at line 2242) runs instead.
5. `inlineGlobalConstantsForLegalization` runs for `CUDASource`
   because `!options.targetCanEmitGlobalInitializer` (lines
   2148-2151), although `shouldLegalizeExistentialAndResourceTypes`
   is `false`; `CUDAHeader` does **not** run it (row 58).
6. After empty-type legalization, `translateGlobalVaryingVar`,
   `fixEntryPointCallsites`, `moveGlobalVarInitializationToEntryPoints`
   (which takes `(targetProgram, sink)`) and
   `legalizeResourceGlobalVars` run for every target (lines
   2252-2272). See [The autodiff gate](#the-autodiff-gate) for the
   flag that matters most on CUDA.

```mermaid
flowchart TD
  s1[simplifyIR default]
  vu[validateUniformity]
  fSC[fuseCallsToSaturatedCooperation]
  gDW["generateDerivativeWrappers (CUDA arm)"]
  cAP[checkAutodiffPatterns]
  dCC[diagnoseCircularConformances]
  sM[specializeModule]
  sHOP[specializeHigherOrderParameters]
  adGate{reqSet.autodiff}
  fADP[finalizeAutoDiffPass]
  sADD[stripAutoDiffDecorations]
  lMSS[lowerMatrixSwizzleStores]
  dce1[eliminateDeadCode]
  cUCT[checkUnsupportedClassTypes]
  fS[finalizeSpecialization]
  lDTI["lowerDiffTypeInfoInsts<br/>(reqSet.autodiff)"]
  lCT[lowerConditionalType]
  lRO[lowerReinterpretOptional]
  cSCRI["checkSpecializedClassReferenceInitialization<br/>(reqSet.classReferenceCheck)"]
  cONU[checkForOptionalNoneUsage]
  lOT[lowerOptionalType]
  fFI["foldFieldwiseInitialization<br/>(reqSet.classReferenceCheck)"]
  lRT[lowerResultType]
  reqSet2[calcRequiredLoweringPassSet]
  lBTK["lowerBuiltinTypesForKernelEntryPoints (CUDA arm)"]
  rTK[removeTorchKernels]
  hABN[handleAutoBindNames]
  dUR[detectUninitializedResources]
  rAIDD[removeAvailableInDownstreamModuleDecorations]
  checks["checkForRecursive* checkForOutOfBoundAccess<br/>checkForMissingReturns checkForInvalidShaderParameterType"]
  iAVS[inferAnyValueSizeWhereNecessary]
  uPWT[unpinWitnessTables]
  lSVMI["lowerSumVectorMatrixInsts<br/>(reqSet.sumVectorMatrix)"]
  minOptGateA{"!minimalOptimization"}
  s2a[simplifyIR fast]
  dceGen["eliminateDeadCode<br/>(else if reqSet.generics)"]
  lTUT["lowerTaggedUnionTypes<br/>(reqSet.taggedUnion)"]
  lUUT["lowerUntaggedUnionTypes<br/>(reqSet.untaggedUnion)"]
  lR["lowerReinterpret<br/>(reqSet.reinterpret)"]
  lSIDC[lowerSequentialIDTagCasts]
  lTI["lowerTagInsts<br/>(reqSet.tagOps)"]
  lTT["lowerTagTypes<br/>(reqSet.tagType)"]
  dce3[eliminateDeadCode]
  lE[lowerExistentials]
  rWUI[removeWeakUseInsts]
  pTIN["performTypeInlining<br/>(!isCpuLikeTarget; CUDA is not CPU-like)"]
  dce4[eliminateDeadCode]
  cGSHI["checkGetStringHashInsts<br/>(!isCpuLikeTarget && shouldRunNonEssentialValidation)"]
  lTu[lowerTuples]
  eAPC["expandAutodiffParameterContexts<br/>(target == CUDASource)"]
  gAVMF[generateAnyValueMarshallingFunctions]
  sSS["specializeStageSwitch<br/>(reqSet.specializeStageSwitch)"]
  lCV["lowerCooperativeVectors<br/>(CUDASource if !optix_coopvec; CUDAHeader always)"]
  pFI1[performForceInlining]
  minOptGate{fastIRSimplificationOptions.minimalOptimization}
  sccp[applySparseConditionalConstantPropagation]
  dce_min[eliminateDeadCode]
  s2b[simplifyIR default]
  tSCP[threadSwitchOnConstantPhi]
  lORI["legalizeOptiXReportIntersectionsForCUDA<br/>(CUDASource/CUDAHeader)"]
  cTDC[checkTargetDefinedConstantIntOps]
  cUCE[checkUnevaluableConstExprInsts]
  lACSB["lowerAppendConsumeStructuredBuffers<br/>(reqSet.appendConsumeStructuredBuffer)"]
  lCTS["(skipped) lowerCombinedTextureSamplers<br/>default arm breaks: CUDA is not CPU-like"]
  aUTHD["addUserTypeHintDecorations<br/>(VulkanEmitReflection)"]
  lEA[legalizeEmptyArray]
  lVT[legalizeVectorTypes]
  iGC["inlineGlobalConstantsForLegalization<br/>(CUDASource via !targetCanEmitGlobalInitializer; lines 2148-2151)"]
  lET_cpu["legalizeEmptyTypes<br/>(CPU/CUDA else branch, line 2246; the block above it is skipped)"]
  tGVV["translateGlobalVaryingVar<br/>(reqSet.globalVaryingVar)"]
  fEPC[fixEntryPointCallsites]
  mGVI[moveGlobalVarInitializationToEntryPoints]
  lRGV[legalizeResourceGlobalVars]
  minOptGateB{minimalOptimization}
  s2c[simplifyIR fast]
  dceLegal[eliminateDeadCode]
  lURH["lowerUntypedResourceHandleToUInt<br/>(reqSet.untypedResourceHandle)"]
  lDRH["lowerDynamicResourceHeap<br/>(reqSet.dynamicResourceHeap)"]
  sRU[specializeResourceUsage]
  sFBLA1[specializeFuncsForBufferLoadArgs]
  dBL[deferBufferLoad]
  sAP[specializeArrayParameters]
  cSA[checkStaticAssert]

  s1 --> vu --> fSC --> gDW --> cAP --> dCC --> sM --> sHOP --> adGate
  adGate -->|true| fADP --> lMSS
  adGate -->|false| sADD --> lMSS
  lMSS --> dce1 --> cUCT --> fS --> lDTI --> lCT --> lRO --> cSCRI --> cONU --> lOT --> fFI --> lRT --> reqSet2 --> lBTK --> rTK --> hABN --> dUR --> rAIDD --> checks --> iAVS --> uPWT --> lSVMI --> minOptGateA
  minOptGateA -->|true| s2a --> lTUT
  minOptGateA -->|false| dceGen --> lTUT
  lTUT --> lUUT --> lR --> lSIDC --> lTI --> lTT --> dce3 --> lE --> rWUI --> pTIN --> dce4 --> cGSHI --> lTu --> eAPC --> gAVMF --> sSS --> lCV --> pFI1 --> minOptGate
  minOptGate -->|true| sccp --> dce_min --> tSCP
  minOptGate -->|false| s2b --> tSCP
  tSCP --> lORI --> cTDC --> cUCE --> lACSB --> lCTS --> aUTHD --> lEA --> lVT --> iGC --> lET_cpu --> tGVV --> fEPC --> mGVI --> lRGV --> minOptGateB
  minOptGateB -->|true| dceLegal --> lURH
  minOptGateB -->|false| s2c --> lURH
  lURH --> lDRH --> sRU --> sFBLA1 --> dBL --> sAP --> cSA
```

(Conditional gates omitted from the diagram for readability;
see the conditional-gates table.) `validateMutableGlobalVariableTypes`
(line 1693, a plain call that fails the compile on error), `lowerDiffTypeInfoInsts`,
the interleaved `eliminateDeadCode` at line 1956, and `checkStaticAssert` are
direct calls, not `SLANG_PASS` invocations.

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | Line 1621, `defaultIRSimplificationOptions`. |
| 2 | `validateUniformity` | [slang-ir-uniformity.cpp](../../../../source/slang/ir-passes/slang-ir-uniformity.cpp) | `getBoolOption(ValidateUniformity)` (line 1623) | |
| 3 | `fuseCallsToSaturatedCooperation` | [slang-ir-fuse-satcoop.cpp](../../../../source/slang/ir-passes/slang-ir-fuse-satcoop.cpp) | `!shouldPerformMinimumOptimizations` (line 1633) | |
| 4 | `generateDerivativeWrappers` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `reqSet.derivativePyBindWrapper && case CUDASource / CUDAHeader / PyTorchCppBinding` (lines 1638-1643) | **CUDA/PyTorch only.** |
| 5 | `checkAutodiffPatterns` | [slang-ir-check-differentiability.cpp](../../../../source/slang/ir-passes/slang-ir-check-differentiability.cpp) | `reqSet.autodiff` (line 1651) | |
| 6 | `diagnoseCircularConformances` | [slang-ir-any-value-inference.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-inference.cpp) | (always) | |
| 7 | `specializeModule` | [slang-ir-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-specialize.cpp) | `!isSpecializationDisabled()` (line 1678) | |
| 8 | `specializeHigherOrderParameters` | [slang-ir-defunctionalization.cpp](../../../../source/slang/ir-passes/slang-ir-defunctionalization.cpp) | `reqSet.higherOrderFunc` | |
| 9a | `finalizeAutoDiffPass` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `reqSet.autodiff` (line 1714) | Runs `processPairTypes`, `removeDetachInsts`, and `removeTypeAnnotations`; skipped entirely for modules with no autodiff IR. |
| 9b | `stripAutoDiffDecorations` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `!reqSet.autodiff` (`else` arm, line 1720) | Runs *instead of* row 9a. Removes the `Export` / `HLSLExport` / `KeepAlive` pins on the linked-in `[__AutoDiffBuiltin]` core-module types so row 11's DCE can drop them. |
| 10 | `lowerMatrixSwizzleStores` | [slang-ir-lower-matrix-swizzle-store.cpp](../../../../source/slang/ir-passes/slang-ir-lower-matrix-swizzle-store.cpp) | `reqSet.matrixSwizzleStore` | |
| 11 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | |
| 11a | `checkUnsupportedClassTypes` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always; line 1733) | Only host C++ supports class instances, so any class type still present after DCE is an error on CUDA (`ClassTypeNotSupportedOnTarget`); a backstop for `-ignore-capabilities` and for classes reached only through a struct field. A reported error returns `SLANG_FAIL`. |
| 12 | `finalizeSpecialization` | [slang-ir-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-specialize.cpp) | (always) | |
| 13 | `lowerDiffTypeInfoInsts` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `reqSet.autodiff` (line 1744) | Direct call at line 1745, not a `SLANG_PASS`; same flag as row 9a. |
| 14 | `lowerConditionalType` | [slang-ir-lower-conditional-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-conditional-type.cpp) | `reqSet.conditionalType` | |
| 15 | `lowerReinterpretOptional` | [slang-ir-lower-reinterpret.cpp](../../../../source/slang/ir-passes/slang-ir-lower-reinterpret.cpp) | `reqSet.optionalType` | |
| 15a | `checkSpecializedClassReferenceInitialization` | [slang-ir-check-class-reference-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-check-class-reference-initialization.cpp) | `reqSet.classReferenceCheck` (line 1759) | Set by `kIROp_ClassDataType` / `kIROp_DeferredClassReferenceCheck`, both front-end-only. Generic code that stores a value whose type is a type parameter leaves a `DeferredClassReferenceCheck`; once types are concrete the pass removes each one. Without a class type it has nothing else to inspect. |
| 16 | `checkForOptionalNoneUsage` | [slang-ir-check-optional-none-usage.cpp](../../../../source/slang/ir-passes/slang-ir-check-optional-none-usage.cpp) | `shouldRunNonEssentialValidation()` | |
| 17 | `lowerOptionalType` | [slang-ir-lower-optional-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-optional-type.cpp) | `reqSet.optionalType` | |
| 17a | `foldFieldwiseInitialization` | [slang-ir-fold-fieldwise-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-fold-fieldwise-initialization.cpp) | `reqSet.classReferenceCheck` (line 1782) | Folds field-by-field initialization of a struct variable into one `makeStruct`; runs after `lowerOptionalType` because struct types list their fields only then. |
| 18 | `lowerResultType` | [slang-ir-lower-result-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-result-type.cpp) | `reqSet.resultType` | Runs after specialization, because otherwise incompatible copies of the lowered result struct are generated; it now takes only `sink` (no `targetProgram`). |
| 19 | `lowerBuiltinTypesForKernelEntryPoints` | [slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp) | `case CUDASource / CUDAHeader` (line 1830) | **CUDA-arm + PyTorch arm.** Strips Slang shader types from kernel signatures. |
| 20 | `removeTorchKernels` | [slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp) | `case CUDASource / CUDAHeader` (line 1831) | Removes any PyTorch entry points still present. |
| 21 | `handleAutoBindNames` | [slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp) | `case CUDASource / CUDAHeader` (line 1832) | |
| 22 | `detectUninitializedResources` | [slang-ir-detect-uninitialized-resources.cpp](../../../../source/slang/ir-passes/slang-ir-detect-uninitialized-resources.cpp) | (always) | |
| 23 | `removeAvailableInDownstreamModuleDecorations` | [slang-ir-redundancy-removal.cpp](../../../../source/slang/ir-passes/slang-ir-redundancy-removal.cpp) | `removeAvailableInDownstreamIR` | |
| 24 | `checkForRecursiveTypes` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation()` | |
| 25 | `checkForRecursiveFunctions` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation()` | |
| 26 | `checkForOutOfBoundAccess` | [slang-check-out-of-bound-access.cpp](../../../../source/slang/ir-passes/slang-check-out-of-bound-access.cpp) | `shouldRunNonEssentialValidation()` | |
| 27 | `checkForMissingReturns` | [slang-ir-missing-return.cpp](../../../../source/slang/ir-passes/slang-ir-missing-return.cpp) | `shouldRunNonEssentialValidation() && reqSet.missingReturn` (lines 1845, 1851) | Called with `SLANG_LANGUAGE_VERSION_UNKNOWN` as the language-version argument. |
| 28 | `checkForInvalidShaderParameterType` | [slang-ir-check-shader-parameter-type.cpp](../../../../source/slang/ir-passes/slang-ir-check-shader-parameter-type.cpp) | `shouldRunNonEssentialValidation()` | |
| 29 | `inferAnyValueSizeWhereNecessary` | [slang-ir-any-value-inference.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-inference.cpp) | (always) | |
| 30 | `unpinWitnessTables` | [slang-ir-strip-legalization-insts.cpp](../../../../source/slang/ir-passes/slang-ir-strip-legalization-insts.cpp) | (always) | |
| 31 | `lowerSumVectorMatrixInsts` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `reqSet.sumVectorMatrix` (line 1889) | Defined in `slang-emit.cpp` (line 1021). `kIROp_SumVectorElements` / `kIROp_SumMatrixElements` are produced only by the autodiff transpose pass, which runs before the line-1666 scan. |
| 32a | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!fastIRSimplificationOptions.minimalOptimization` (line 1892) | `minimalOptimization` comes from `MinimumSlangOptimization` (slangc `-minimum-slang-optimization`), read through `shouldPerformMinimumOptimizations()` ([slang-compiler-options.h](../../../../source/slang/slang-compiler-options.h) line 386) and copied onto `fastIRSimplificationOptions` at lines 1615-1616. The same flag selects rows 32b, 51a-51c, 64a/64b, and Phase C row 24. |
| 32b | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `else if (requiredLoweringPassSet.generics)` (line 1896) | Runs *instead of* row 32a in minimal-optimization mode, and only when the module had generics to specialize; otherwise neither row runs. |
| 33 | `lowerTaggedUnionTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.taggedUnion` (line 1909) | When it returns `true` it sets `reqSet.reinterpret`, which selects row 35; skipping the pass therefore also leaves `reinterpret` untouched. |
| 34 | `lowerUntaggedUnionTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.untaggedUnion` (line 1915) | |
| 35 | `lowerReinterpret` | [slang-ir-lower-reinterpret.cpp](../../../../source/slang/ir-passes/slang-ir-lower-reinterpret.cpp) | `reqSet.reinterpret` | |
| 36 | `lowerSequentialIDTagCasts` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | (always) | |
| 37 | `lowerTagInsts` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.tagOps` (line 1922) | |
| 38 | `lowerTagTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.tagType` (line 1924) | |
| 39 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | |
| 40 | `lowerExistentials` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | (always) | |
| 41 | `removeWeakUseInsts` | [slang-ir-redundancy-removal.cpp](../../../../source/slang/ir-passes/slang-ir-redundancy-removal.cpp) | (always) | |
| 42 | `performTypeInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | `!ArtifactDescUtil::isCpuLikeTarget(artifactDesc)` (line 1942) | **Runs for CUDA** (not CPU-like; see item 3 above). Inlines so that string calls/returns reduce to `getStringHash(stringLiteral)`. |
| 43 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always, direct call at line 1956) | |
| 44 | `checkGetStringHashInsts` | [slang-ir-string-hash.cpp](../../../../source/slang/ir-passes/slang-ir-string-hash.cpp) | `!ArtifactDescUtil::isCpuLikeTarget(artifactDesc) && shouldRunNonEssentialValidation()` (lines 1958-1959) | **Runs for CUDA** when non-essential validation is enabled; verifies row 42 left every `getStringHash` operand a string literal. |
| 45 | `lowerTuples` | [slang-ir-lower-tuple-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-tuple-types.cpp) | (always) | |
| 46 | `expandAutodiffParameterContexts` | [slang-ir-expand-autodiff-parameter-contexts.cpp](../../../../source/slang/ir-passes/slang-ir-expand-autodiff-parameter-contexts.cpp) | `target == CodeGenTarget::CUDASource \|\| isMetalTarget(target)` (line 1986) | Exposes captured autodiff parameter contexts as separate arguments of internal derivative functions. Not run for `CUDAHeader`. |
| 47 | `generateAnyValueMarshallingFunctions` | [slang-ir-any-value-marshalling.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-marshalling.cpp) | (always) | |
| 48 | `specializeStageSwitch` | [slang-ir-specialize-stage-switch.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-stage-switch.cpp) | `reqSet.specializeStageSwitch` | |
| 49 | `lowerCooperativeVectors` | [slang-ir-lower-coopvec.cpp](../../../../source/slang/ir-passes/slang-ir-lower-coopvec.cpp) | `case CUDASource && !targetCaps.implies(optix_coopvec)` (lines 2025-2029); **`CUDAHeader` runs it unconditionally via the `default` arm (line 2033)** | See item 1 above. |
| 50 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | (always) | |
| 51a | `applySparseConditionalConstantPropagation` | [slang-ir-sccp.cpp](../../../../source/slang/ir-passes/slang-ir-sccp.cpp) | `fastIRSimplificationOptions.minimalOptimization` (line 2043) | Minimal-optimization arm (call at line 2050): cleans up dead branches revealed by force-inlining so dead `static_assert`s do not falsely fire. |
| 51b | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `fastIRSimplificationOptions.minimalOptimization` (line 2055) | Paired with row 51a. |
| 51c | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!fastIRSimplificationOptions.minimalOptimization` (else arm, line 2059) | The alternative to rows 51a/51b. |
| 52 | `threadSwitchOnConstantPhi` | [slang-ir-thread-switch-on-constant-phi.cpp](../../../../source/slang/ir-passes/slang-ir-thread-switch-on-constant-phi.cpp) | (always) | Line 2068, outside the optimization-level branch, so it runs at every optimization level. |
| 53 | `legalizeOptiXReportIntersectionsForCUDA` | [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) | `target == CUDASource \|\| target == CUDAHeader` (line 2070) | Flattens the `ReportHit` attribute aggregate into scalar OptiX attribute registers; see [Notable passes](#legalizeoptixreportintersectionsforcuda). |
| 53a | `checkTargetDefinedConstantIntOps` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always; line 2087) | Returns immediately unless the target is WGPU or D3D, so it does nothing on CUDA. |
| 53b | `checkUnevaluableConstExprInsts` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always; line 2092) | Reports `NeedCompileTimeConstant` for a `constexpr*TargetDefined` shift, division or remainder instruction (for example an array size of `1 << 32`) that constant folding could not evaluate; later buffer-element-type lowering needs those values, so an error returns `SLANG_FAIL` here. |
| 54 | `lowerAppendConsumeStructuredBuffers` | [slang-ir-lower-append-consume-structured-buffer.cpp](../../../../source/slang/ir-passes/slang-ir-lower-append-consume-structured-buffer.cpp) | `target != HLSL && reqSet.appendConsumeStructuredBuffer` (line 2117) | `HLSLAppendStructuredBuffer` / `HLSLConsumeStructuredBuffer` are front-end-only types, so the flag cannot be a false negative. |
| - | *(skip)* `lowerCombinedTextureSamplers` | [slang-ir-lower-combined-texture-sampler.cpp](../../../../source/slang/ir-passes/slang-ir-lower-combined-texture-sampler.cpp) | `default` arm of the switch at line 2122 breaks unless `isCpuLikeTarget(artifactDesc)` (line 2125) | Never reached on CUDA: the named cases are HLSL / Metal* / WGSL, and CUDA is not CPU-like, so the `reqSet.combinedTextureSamplers` test at line 2133 is not evaluated. |
| 55 | `addUserTypeHintDecorations` | [slang-ir-user-type-hint.cpp](../../../../source/slang/ir-passes/slang-ir-user-type-hint.cpp) | `getBoolOption(CompilerOptionName::VulkanEmitReflection)` (line 2138) | No CUDA-excluding gate: runs for CUDA whenever `VulkanEmitReflection` is set. |
| 56 | `legalizeEmptyArray` | [slang-ir-legalize-empty-array.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-empty-array.cpp) | (always) | |
| 57 | `legalizeVectorTypes` | [slang-ir-legalize-vector-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-vector-types.cpp) | (always) | |
| 58 | `inlineGlobalConstantsForLegalization` | [slang-ir-legalize-global-values.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-global-values.cpp) | `shouldLegalizeExistentialAndResourceTypes \|\| !targetCanEmitGlobalInitializer` (lines 2148-2149; call with `target` at line 2151) | **Forced for `CUDASource`** (and so final `PTX`) because `canTargetEmitGlobalInitializers` returns `false` for it: nvrtc rejects dynamic initialization of a `__device__` variable. `CUDAHeader` skips it. |
| - | *(skip)* `legalizeRayTracingPayloads` | [slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp) | `shouldLegalizeExistentialAndResourceTypes = false` | Call at line 2162 sits inside the skipped block. |
| - | *(skip)* `legalizeExistentialTypeLayout` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `shouldLegalizeExistentialAndResourceTypes = false` | CUDA's C++ template system handles existentials. |
| - | *(skip)* `legalizeResourceTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `shouldLegalizeExistentialAndResourceTypes = false` | CUDA's resource handles are direct CUDA types. |
| 59 | `legalizeEmptyTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `!shouldLegalizeExistentialAndResourceTypes` (else branch at line 2242) | Eliminates empty types not part of the public interface. |
| 60 | `translateGlobalVaryingVar` | [slang-ir-translate-global-varying-var.cpp](../../../../source/slang/ir-passes/slang-ir-translate-global-varying-var.cpp) | `reqSet.globalVaryingVar` (line 2251) | Runs before entry-point cloning so the ordinary clone contains the same input setup. |
| 61 | `fixEntryPointCallsites` | [slang-ir-fix-entrypoint-callsite.cpp](../../../../source/slang/ir-passes/slang-ir-fix-entrypoint-callsite.cpp) | (always) | Line 2258; separates launch functions from ordinary callees before initializers are injected, which also lets later CUDA active-mask synthesis distinguish a launch from a call in divergent control flow. |
| 62 | `moveGlobalVarInitializationToEntryPoints` | [slang-ir-explicit-global-init.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-global-init.cpp) | (always) | Line 2264, `(targetProgram, sink)`; followed by an error-count check that returns `SLANG_FAIL`. |
| 63 | `legalizeResourceGlobalVars` | [slang-ir-legalize-resource-globals.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-resource-globals.cpp) | (always) | Line 2272; replaces selected mutable resource globals with locals and generated parameters; followed by an error-count check. |
| 64a | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `fastIRSimplificationOptions.minimalOptimization` (line 2305) | Minimal-optimization arm; the mutually exclusive alternative to row 64b. |
| 64b | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `else` arm of the same test (line 2308) | Cleans up temporaries created by specialization and type legalization. |
| 65 | `lowerUntypedResourceHandleToUInt` | [slang-ir-lower-dynamic-resource-heap.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-resource-heap.cpp) | `reqSet.untypedResourceHandle` (line 2316) | Ensures no untyped `ResourceDescriptorHeap[i]` / `SamplerDescriptorHeap[j]` handle survives to emit; lowers any the peephole did not already collapse to its `uint` index. |
| 66 | `lowerDynamicResourceHeap` | [slang-ir-lower-dynamic-resource-heap.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-resource-heap.cpp) | `reqSet.dynamicResourceHeap` (line 2319) | |
| 67 | `specializeResourceUsage` | [slang-ir-specialize-resources.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-resources.cpp) | (always) | |
| 68 | `specializeFuncsForBufferLoadArgs` | [slang-ir-specialize-buffer-load-arg.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-buffer-load-arg.cpp) | (always) | |
| 69 | `deferBufferLoad` | [slang-ir-defer-buffer-load.cpp](../../../../source/slang/ir-passes/slang-ir-defer-buffer-load.cpp) | (always) | |
| 70 | `specializeArrayParameters` | [slang-ir-specialize-arrays.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-arrays.cpp) | (always) | |
| 71 | `checkStaticAssert` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Direct call (line 2351), not `SLANG_PASS`. Processes `static_assert` after specialization, when the information it needs is available. |

Filtered out for CUDA in this phase: `legalizeNonVectorCompositeSelect`
(HLSL), the CPP / HostCPP COM and DLL arm, the PyTorch-only arm
(`generateHostFunctionsForAutoBindCuda`, `generatePyTorchCppBinding`),
the HostVM early return (lines 1997-2008), the class-ownership passes
(`materializeTempScopes`, `removeUnobservableKeepAliveMarkers`;
`doesTargetSupportClassInstances` is false for CUDA),
`wrapStructuredBuffersOfMatrices`
(HLSL), `wrapCBufferElementsForMetal` and the Metal buffer-lowering
and `legalizeEmptyTypes` arms, `validateBarrierFlagsForHLSL`, and the
CPU-LLVM `lowerBufferElementTypeToStorageType` invocation.

## Phase C: CUDA legalization, lowering, phi elimination

Spans lines 2382-3190 of `slang-emit.cpp`, from the
`reqSet.byteAddressBuffer` gate to `checkUnsupportedInst`. CUDA has
**no single legalization driver**; the target-specific work is in
`synthesizeActiveMask` (line 2532),
`legalizeEntryPointVaryingParamsForCUDA` (line 2616), and
`lowerImmutableOrAlignedBufferLoadForCUDA` (call at line 2908). CUDA
shares Phase-C arms with CPU and Metal: `undoParameterCopy` (line
2703) falling through to `introduceExplicitGlobalContext` (line 2709),
and `transformByValueParamsToBorrows` (line 2864).

```mermaid
flowchart TD
  babbGate{reqSet.byteAddressBuffer}
  lBABOps_cuda["legalizeByteAddressBufferOps<br/>(default options for CUDA)"]
  vAO[validateAtomicOperations]
  sAM[synthesizeActiveMask]
  rTF["(skipped) resolveTextureFormat<br/>GLSL/SPIRV/WGSL only"]
  rvirGate{reqSet.resolveVaryingInputRef}
  rvir[resolveVaryingInputRef]
  lEPVPCUDA[legalizeEntryPointVaryingParamsForCUDA]
  fNRI[floatNonUniformResourceIndex]
  lLAO_skip["(skipped) legalizeLogicalAndOr<br/>CUDA not in any arm"]
  lISub_skip["(skipped) legalizeImageSubscript<br/>Metal/GLSL/SPIRV only"]
  uPC[undoParameterCopy]
  iEGC[introduceExplicitGlobalContext]
  sLOI[stripLegalizationOnlyInstructions]
  vVAM[validateVectorsAndMatrices]
  dce7[eliminateDeadCode]
  pLRC["processLateRequireCapabilityInsts<br/>(reqSet.lateRequireCapability)"]
  cUV[cleanUpVoidType]
  bqGate{reqSet.bindingQuery}
  lBQ[lowerBindingQueries]
  meshGate{reqSet.meshOutput}
  lMO[legalizeMeshOutputTypes]
  bcGate{reqSet.bitcast}
  lBC[lowerBitCast]
  lUBL_skip["(skipped) legalizeUniformBufferLoad<br/>Khronos/HLSL only"]
  lBETST_def["lowerBufferElementTypeToStorageType<br/>(Default policy)"]
  lMT[legalizeMatrixTypes]
  tPCRef[transformByValueParamsToBorrows]
  lART[legalizeArrayReturnType]
  lIBLCUDA[lowerImmutableOrAlignedBufferLoadForCUDA]
  pFI2[performForceInlining]
  eMB[eliminateMultiLevelBreak]
  s2d["simplifyIR with removeTrivialSingleIterationLoops<br/>(!minimalOptimization)"]
  lET2[legalizeEmptyTypes]
  cUV2[cleanUpVoidType]
  livenessStartGate{shouldTrackLiveness}
  lStart["LivenessUtil::addVariableRangeStarts"]
  ePhi["eliminatePhis (default options)"]
  livenessEndGate{shouldTrackLiveness}
  lEnd["LivenessUtil::addRangeEnds"]
  sNSIR[simplifyNonSSAIR]
  aVSC[applyVariableScopeCorrection]
  cCM[collectCooperativeMetadata]
  uNEI[unexportNonEmbeddableIR]
  cM[collectMetadata]
  cURL[checkUnsupportedResourceLocals]
  cUI[checkUnsupportedInst]

  babbGate -->|true| lBABOps_cuda --> vAO
  babbGate -->|false| vAO
  vAO --> sAM --> rTF --> rvirGate
  rvirGate -->|true| rvir --> lEPVPCUDA
  rvirGate -->|false| lEPVPCUDA
  lEPVPCUDA --> fNRI --> lLAO_skip --> lISub_skip --> uPC --> iEGC --> sLOI --> vVAM --> dce7 --> pLRC --> cUV --> bqGate
  bqGate -->|true| lBQ --> meshGate
  bqGate -->|false| meshGate
  meshGate -->|true| lMO --> bcGate
  meshGate -->|false| bcGate
  bcGate -->|true| lBC --> lUBL_skip
  bcGate -->|false| lUBL_skip
  lUBL_skip --> lBETST_def --> lMT --> tPCRef --> lART --> lIBLCUDA --> pFI2 --> eMB --> s2d --> lET2 --> cUV2 --> livenessStartGate
  livenessStartGate -->|true| lStart --> ePhi
  livenessStartGate -->|false| ePhi
  ePhi --> livenessEndGate
  livenessEndGate -->|true| lEnd --> sNSIR
  livenessEndGate -->|false| sNSIR
  sNSIR --> aVSC --> cCM --> uNEI --> cM --> cURL --> cUI
```

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `legalizeByteAddressBufferOps` | [slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp) | `reqSet.byteAddressBuffer` (line 2382) | CUDA uses **default** options (CUDA is in the `default` arm of both byte-address-buffer switches, at lines 2391 and 2468). The flag is set by `kIROp_ByteAddressBufferLoad` / `Store` and by any byte-address buffer type (line 472). |
| 2 | `validateAtomicOperations` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | `target != SPIRV && target != SPIRVAssembly` (line 2516) | `skipFuncParamValidation = true`. |
| 3 | `synthesizeActiveMask` | [slang-ir-synthesize-active-mask.cpp](../../../../source/slang/ir-passes/slang-ir-synthesize-active-mask.cpp) | `case CUDASource / CUDAHeader / PTX` (cases at lines 2528-2530, pass at line 2532) | **CUDA-only.** Replaces implicit active-mask references with an explicit warp-mask parameter. |
| 4 | `resolveVaryingInputRef` | [slang-ir-resolve-varying-input-ref.cpp](../../../../source/slang/ir-passes/slang-ir-resolve-varying-input-ref.cpp) | `reqSet.resolveVaryingInputRef` (line 2556) | Runs after `specializeResourceUsage`, so interpolation operations inlined into an entry point are resolved while varying parameters still have their original address representation. |
| 5 | `legalizeEntryPointVaryingParamsForCUDA` | [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) | `case CUDASource / CUDAHeader` (cases at lines 2613-2614, pass at line 2616) | **CUDA-only.** Also performs the OptiX terminate-inlining step described under [Notable passes](#legalizeentrypointvaryingparamsforcuda). |
| 6 | `floatNonUniformResourceIndex` | [slang-ir-float-non-uniform-resource-index.cpp](../../../../source/slang/ir-passes/slang-ir-float-non-uniform-resource-index.cpp) | `!isSPIRV(target)` (line 2634; true for CUDA) | Runs for every non-SPIR-V target with `NonUniformResourceIndexFloatMode::Textual`, before the narrower four-way `legalizeLogicalAndOr` gate. |
| 7 | `undoParameterCopy` | [slang-ir-undo-param-copy.cpp](../../../../source/slang/ir-passes/slang-ir-undo-param-copy.cpp) | (CPU / CUDA / Metal arm; cases at lines 2696-2700, pass at line 2703) | Removes explicit `inout` copy-in / copy-out wrappers in favor of pass-by-pointer. |
| 8 | `introduceExplicitGlobalContext` | [slang-ir-explicit-global-context.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-global-context.cpp) | (same arm, reached by `[[fallthrough]]` from row 7; line 2709) | `target = CUDASource / CUDAHeader`. |
| 9 | `stripLegalizationOnlyInstructions` | [slang-ir-strip-legalization-insts.cpp](../../../../source/slang/ir-passes/slang-ir-strip-legalization-insts.cpp) | (always) | |
| 10 | `validateVectorsAndMatrices` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | |
| 11 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | |
| 12 | `processLateRequireCapabilityInsts` | [slang-ir-late-require-capability.cpp](../../../../source/slang/ir-passes/slang-ir-late-require-capability.cpp) | `reqSet.lateRequireCapability` (line 2771) | Gated on the presence of `kIROp_LateRequireCapability`; with no such inst the pass is a pure no-op and no diagnostic is lost. |
| 13 | `cleanUpVoidType` | [slang-ir-cleanup-void.cpp](../../../../source/slang/ir-passes/slang-ir-cleanup-void.cpp) | (always) | First invocation (line 2774); the second is row 26. |
| 14 | `lowerBindingQueries` | [slang-ir-lower-binding-query.cpp](../../../../source/slang/ir-passes/slang-ir-lower-binding-query.cpp) | `reqSet.bindingQuery` | |
| 15 | `legalizeMeshOutputTypes` | [slang-ir-legalize-mesh-outputs.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-mesh-outputs.cpp) | `reqSet.meshOutput` | Rare for CUDA. |
| 16 | `lowerBitCast` | [slang-ir-lower-bit-cast.cpp](../../../../source/slang/ir-passes/slang-ir-lower-bit-cast.cpp) | `reqSet.bitcast` | |
| 17 | `lowerBufferElementTypeToStorageType` | [slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp) | (always; pass at line 2827) | `loweringPolicyKind = Default` for CUDA. The four-way policy branch at lines 2815-2826 (WGSL, Khronos, Metal, else) falls through to `Default` for CUDA. |
| 18 | `legalizeMatrixTypes` | [slang-ir-legalize-matrix-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-matrix-types.cpp) | (always) | Line 2853. Shared-pipeline ordering (runs after row 17 so int/uint/bool matrices are still matrices when buffer element types are lowered); CUDA is not in `targetLegalizesMatrixTypes`, so no CUDA matrix is rewritten here. |
| 19 | `transformByValueParamsToBorrows` | [slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp) | `(isCPUTarget && !isCPUTargetViaLLVM) \|\| isCUDATarget \|\| isMetalTarget` (lines 2862-2863; called with `targetRequest`) | Turns by-value struct and array `in` parameters into `borrow in` parameters (`ByValueBorrowInParamType`). Runs after row 18 because it does not transform matrix parameters. See [Notable passes](#undoparametercopy-and-transformbyvalueparamstoborrows). |
| 20 | `legalizeArrayReturnType` | [slang-ir-legalize-array-return-type.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-array-return-type.cpp) | `!isMetalTarget && !isSPIRV` (line 2870; true for CUDA) | Runs after row 18 because a function returning an int/uint/bool matrix returns an array once the matrix is lowered (shared ordering; no matrix is lowered on CUDA). |
| 21 | `lowerImmutableOrAlignedBufferLoadForCUDA` | [slang-ir-cuda-immutable-load.cpp](../../../../source/slang/ir-passes/slang-ir-cuda-immutable-load.cpp) | `isCUDATarget(targetRequest)` (line 2906, pass at line 2908) | **CUDA-only.** Translates eligible immutable loads to `__ldg` and routes `loadAligned` / `storeAligned` accesses through `__align__(N)` wrapper structs; see [Notable passes](#lowerimmutableoralignedbufferloadforcuda). |
| 22 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | (always) | |
| 23 | `eliminateMultiLevelBreak` | [slang-ir-eliminate-multilevel-break.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-multilevel-break.cpp) | (always) | |
| 24 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` (line 2921) | With `removeTrivialSingleIterationLoops = true`. |
| 25 | `legalizeEmptyTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | (always; line 2944) | Second invocation (the first ran in Phase B's else branch). |
| 26 | `cleanUpVoidType` | [slang-ir-cleanup-void.cpp](../../../../source/slang/ir-passes/slang-ir-cleanup-void.cpp) | (always; line 2950) | Second invocation: empty-type legalization can introduce new void placeholders that the earlier cleanup (row 13) did not see. |
| 27 | `LivenessUtil::addVariableRangeStarts` | [slang-ir-liveness.cpp](../../../../source/slang/ir-passes/slang-ir-liveness.cpp) | `codeGenContext->shouldTrackLiveness()` (via `isEnabled(livenessMode)`, line 2988) | Inserts `IRLiveRangeStart` markers (line 2990) immediately before `eliminatePhis` (line 3021). |
| 28 | `eliminatePhis` | [slang-ir-eliminate-phis.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-phis.cpp) | (always) | **Default options.** |
| 29 | `LivenessUtil::addRangeEnds` | [slang-ir-liveness.cpp](../../../../source/slang/ir-passes/slang-ir-liveness.cpp) | `codeGenContext->shouldTrackLiveness()` | Inserts `IRLiveRangeEnd` markers (line 3027) after phi elimination. |
| 30 | `simplifyNonSSAIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | Line 3066. |
| 31 | `applyVariableScopeCorrection` | [slang-ir-variable-scope-correction.cpp](../../../../source/slang/ir-passes/slang-ir-variable-scope-correction.cpp) | `target != SPIRV && target != SPIRVAssembly` (line 3141; true for CUDA) | |
| 32 | `collectCooperativeMetadata` | [slang-ir-metadata.cpp](../../../../source/slang/ir-passes/slang-ir-metadata.cpp) | `targetCaps implies cooperative_matrix or cooperative_vector` (lines 3157-3161) | OptiX cooperative-vector capability fires this. |
| 33 | `unexportNonEmbeddableIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `EmbedDownstreamIR` (line 3167) | Static helper (line 788). |
| 34 | `collectMetadata` | [slang-ir-metadata.cpp](../../../../source/slang/ir-passes/slang-ir-metadata.cpp) | (always) | Called as `collectMetadata(targetProgram, *metadata)` (line 3182) so metadata collection can consult the layout. When the target caps imply `descriptor_handle` (and `target != PyTorchCppBinding`), the preceding block (lines 3172-3181) forces `targetProgram->getOrCreateLayout(sink)` first; an ordinary CUDA target skips that step. |
| 35 | `checkUnsupportedResourceLocals` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 3186. Its header documents that it diagnoses only compiled D3D and Metal output, so it has no effect on CUDA. |
| 36 | `checkUnsupportedInst` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | `!shouldPerformMinimumOptimizations()` (line 3189) | |

Filtered out for CUDA in this phase: the GLSL / SPIR-V / WGSL / Metal
/ CPU entry-point legalizers (`resolveTextureFormat`,
`legalizeEntryPointsForGLSL`, `legalizeIRForMetal`,
`legalizeIRForWGSL`, `legalizeEntryPointVaryingParamsForCPU`);
`legalizeLogicalAndOr` (only the four-way D3D / Khronos / WGPU /
Metal arm at lines 2639-2641, though the preceding
`floatNonUniformResourceIndex` at line 2634 does fire for CUDA); the
other GLSL-only and Khronos-only legalizers; the SPIR-V direct-emit
passes; `convertEntryPointPtrParamsToRawPtrs` (CPP only); the
class-ownership passes (host C++ only); and the Metal pointer-lowering
block (lines 3097-3133).

## Phase D: CUDA emit and downstream tools

Phase D begins immediately after `linkAndOptimizeIR` returns. The
emitter dispatched here is `CUDASourceEmitter` (constructed at
line 3292 of `slang-emit.cpp`), which inherits from
`CPPSourceEmitter` ([slang-emit-cpp.cpp](../../../../source/slang/emission/slang-emit-cpp.cpp))
because CUDA source is a superset of C++. The emitter walks the
IR and writes CUDA C++ text. For `PTX`, the downstream chain
hands the text to nvrtc (the NVIDIA runtime compiler) or the
runtime CUDA compiler to produce PTX assembly.

Two behaviors that CUDA inherits from `CPPSourceEmitter` show up in
emitted CUDA:

- **Multi-component swizzle bases are never folded.**
  `CPPSourceEmitter::shouldFoldInstIntoUseSites` returns `false`
  for any value used as the base of an `IRSwizzle` with more than
  one element. C++/CUDA has no native `.xyz` read form, so the
  `kIROp_Swizzle` handler builds the result element by element
  (`float3{ base.x, base.y, base.z }`); folding the base would
  duplicate a texture fetch or buffer load once per component.
- **`precise` is dropped with a warning.**
  `CPPSourceEmitter::emitTempModifiers` finds an
  `IRPreciseDecoration` on a temporary and diagnoses
  `PreciseQualifierUnsupportedOnTarget`
  ([slang-diagnostics.lua](../../../../source/slang/slang-diagnostics.lua)),
  because C/C++ has no `precise` keyword. The diagnostic is a
  **warning**, `E56005`; `emitTempModifiers` returns without writing
  the qualifier
  ([slang-emit-cpp.cpp](../../../../source/slang/emission/slang-emit-cpp.cpp)
  line 1328-1337), the temporary is still emitted, and the compile
  continues.

`CUDASourceEmitter` also overrides `emitFrontMatterImpl`
([slang-emit-cuda.cpp](../../../../source/slang/emission/slang-emit-cuda.cpp)):
when the floating-point mode is `FloatingPointMode::Fast` it writes
`#define SLANG_CUDA_ENABLE_FAST_MATH 1` before the prelude, which
gates the prelude's transcendental wrappers. For
`kIROp_ReportOptiXIntersection` it emits
`optixReportIntersection(tHit, hitKind, a0..aN)`, wrapping each
float attribute leaf in `__float_as_uint`. It also overrides
`emitPostKeywordTypeAttributesImpl` to print `__align__(N)` for a
type with an `IRAlignmentDecoration` (the aligned wrapper structs of
Phase C row 21), and it calls `requireOptiX()` on its extension tracker
when it emits an OptiX cooperative-vector type or operation, which
sets the `RequiresOptix` downstream flag.

```mermaid
flowchart TD
  ent[emitEntryPointsSourceFromIR]
  newEmit[new CUDASourceEmitter]
  setFlag["set shouldLegalizeExistentialAndResourceTypes = false (CUDA source language, line 3339)"]
  linkOpt2["linkAndOptimizeIR (Phases A-C)"]
  simpForEmit[simplifyForEmit]
  emitModule[sourceEmitter->emitModule]
  textOut[CUDA C++ text]
  artifact["wrap text in artifact<br/>(ArtifactUtil::createArtifactForCompileTarget<br/>+ StringBlob::moveCreate)"]
  selectTarget{CodeGenTarget}
  nvrtc["(downstream) nvrtc"]
  done[final artifact]

  ent --> newEmit --> setFlag --> linkOpt2 --> simpForEmit --> emitModule --> textOut --> artifact --> selectTarget
  selectTarget -->|"CUDASource or CUDAHeader"| done
  selectTarget -->|PTX| nvrtc --> done
```

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `emitEntryPointsSourceFromIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (entry point) | Defined at line 3197; sets `shouldLegalizeExistentialAndResourceTypes = false` for the CUDA source language at line 3339. |
| 2 | `new CUDASourceEmitter` | [slang-emit-cuda.cpp](../../../../source/slang/emission/slang-emit-cuda.cpp) | `case SourceLanguage::CUDA` (line 3290) | Constructed at line 3292. |
| 3 | `sourceEmitter->init` | [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) | (always) | Line 3321. |
| 4 | `linkAndOptimizeIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Runs Phases A-C (line 3343). |
| 5 | `simplifyForEmit` | [slang-ir-simplify-for-emit.cpp](../../../../source/slang/ir-passes/slang-ir-simplify-for-emit.cpp) | (always) | Line 3348, immediately after `linkAndOptimizeIR` returns. |
| 6 | `sourceEmitter->emitModule` | [slang-emit-cuda.cpp](../../../../source/slang/emission/slang-emit-cuda.cpp) (overriding `slang-emit-cpp.cpp` and `slang-emit-c-like.cpp`) | (always) | Line 3357. Walks IR and writes CUDA C++ text; returns `SLANG_FAIL` if emit added errors. |
| 7 | wrap text in artifact (`ArtifactUtil::createArtifactForCompileTarget` + `StringBlob::moveCreate`) | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Inside `emitEntryPointsSourceFromIR` (lines 3428-3429): wraps the emitted CUDA C++ text directly as an `IArtifact`. Not the SPIR-V-only `createArtifactFromIR` helper. |
| 8 | `compile` (nvrtc) | (downstream) | `target == PTX` | Downstream-compile path invokes nvrtc to translate the CUDA C++ source into PTX assembly. |

The `CUDASource` and `CUDAHeader` targets stop at the text
artifact; only `PTX` invokes nvrtc.

## Adjacent targets

Targets adjacent to CUDA that share some code paths but have
their own emit arms and are **out of scope** for this page:

- **`PyTorchCppBinding`** — shares the `generateDerivativeWrappers`
  arm at line 1644 and runs its own cluster of passes
  (`generateHostFunctionsForAutoBindCuda`,
  `lowerBuiltinTypesForKernelEntryPoints`, `generatePyTorchCppBinding`,
  `handleAutoBindNames`) in Phase B at lines 1822-1827
  (`removeTorchKernels` runs only in the `CUDASource` / `CUDAHeader`
  arm). Its emit arm is `TorchCppSourceEmitter`
  ([slang-emit-torch.cpp](../../../../source/slang/emission/slang-emit-torch.cpp),
  selected at [slang-emit.cpp line 3310](../../../../source/slang/slang-emit.cpp)),
  the only emitter that consumes `kIROp_CudaKernelLaunch`, which it
  writes as a `cudaLaunchKernel` call. The CUDA emitter's own launch
  syntax, `fn<<<a, b>>>(args)`, comes from `kIROp_DispatchKernel`
  ([slang-emit-cuda.cpp](../../../../source/slang/emission/slang-emit-cuda.cpp)
  line 1497). That opcode comes from the `__dispatch_kernel`
  expression keyword (see
  [../ast-reference/expressions.md](../ast-reference/expressions.md))
  and from `generateCUDAWrapperForFunc` (line 1017), which emits one
  into the host wrapper of each `[AutoPyBindCUDA]` kernel (line 1092).
  On the PyTorch arm `generateCppBindingForFunc` rewrites every
  `IRDispatchKernel` into `kIROp_CudaKernelLaunch` (lines 443-465);
  on the `CUDASource` / `CUDAHeader` arm a hand-written
  `__dispatch_kernel` in an ordinary compute entry point survives,
  because `removeTorchKernels` removes only `[TorchEntryPoint]`
  functions. The operand order differs by layer: the surface is
  `__dispatch_kernel(fn, dispatchSize, threadGroupSize)`
  ([slang-parser.cpp](../../../../source/slang/parser/slang-parser.cpp)
  lines 3427-3442), the `IRDispatchKernel` operands are
  `baseFn, threadGroupSize, dispatchSize`
  ([slang-ir-insts.lua](../../../../source/slang/ir/slang-ir-insts.lua)
  line 3133), and the emitter writes `threadGroupSize` first between
  `<<<` and `>>>`.
- **OptiX** — OptiX has no `CodeGenTarget` value: it runs through
  `CUDASource` / `CUDAHeader` / `PTX` and is selected by *stage*. The
  `raytracing` capability alias is `GL_EXT_ray_tracing | _sm_6_3 | cuda`
  ([slang-capabilities.capdef](../../../../source/slang/slang-capabilities.capdef)
  line 1441), so a ray-tracing entry point needs no extra opt-in.
  Only two `optix_` atoms exist, both feature gates: `optix_coopvec`
  (line 271, implies `_cuda_sm_9_0`), which suppresses
  `lowerCooperativeVectors` in Phase B, and
  `optix_multilevel_traversal` (line 273). The behavioural
  divergences are `collectOptiXEntryPointUniformParams` (Phase A),
  `legalizeOptiXReportIntersectionsForCUDA` (Phase B), and the payload
  handling in `legalizeEntryPointVaryingParamsForCUDA` (Phase C).
  CUDA/OptiX supports `anyhit` and `intersection` but not
  `closesthit` for the ray-object accessors (capdef lines 2817-2821).
  See [../cross-cutting/targets.md#profiles](../cross-cutting/targets.md#profiles)
  for how profiles and `-capability` produce these atoms.
- **`CPPSource` / `CPPHeader`** — emit the same C-like text but
  hit the explicit case list at lines 1805-1807 in Phase B
  (`lowerComInterfaces`, `generateDllImportFuncs`,
  `generateDllExportFuncs`) and the
  `case CPPSource / CPPHeader / ShaderLLVMIR / ShaderObjectCode /
  ShaderHostCallable` arm in the
  entry-point-uniform switch (lines 1513-1518) with
  `alwaysCreateCollectedParam = true`. Emit arm is
  `CPPSourceEmitter`.
- **`HostVM`** — early-returns from `linkAndOptimizeIR` at line
  2008 after a final `performForceInlining` + `cleanUpVoidType` +
  `simplifyIR` + `checkUnevaluableConstExprInsts`. No Phase C or D in
  this page's sense.
- **CPU/LLVM and host-object targets** (`HostLLVMIR`,
  `ShaderLLVMIR`, `ShaderObjectCode`, `ShaderHostCallable`, and
  related) — go through the CPU/LLVM downstream path, sharing the
  `isCPUTargetViaLLVM` buffer-lowering invocation (line 2280) and
  `lowerCPUResourceTypes` (line 2511).

These adjacent targets are not drawn in the CUDA diagrams above.

## Conditional gates

`RequiredLoweringPassSet` is a plain struct of `bool`s declared at
line 52 of
[slang-code-gen.h](../../../../source/slang/slang-code-gen.h) and
owned by the `CodeGenContext`
(`getRequiredLoweringPassSet`). It is populated by
`calcRequiredLoweringPassSet` (line 435 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp)), which
walks every instruction in the linked module and sets a flag when
it sees an opcode that a given pass exists to handle. It runs twice
inside `linkAndOptimizeIR`: once immediately after `linkIR` (line
1191) and once after specialization (line 1818). The struct is
reset to `{}` before the first scan (line 1190) and the flags
**accumulate** across the two scans — the second scan does not
reset the struct — so a construct seen by either scan keeps its
pass enabled.

A gate can be stale-*true* (the construct was removed after a scan,
so the pass is a no-op walk) but never stale-*false*, because no pass
between the last scan and the gated call can create the opcode. The
comment at each gated call site names the producer of that flag.

| Gate | Passes it controls |
| --- | --- |
| `assumeAddress` | `validateAndRemoveAssumeAddress` (Phase A); `validate` is `false` for CUDA. |
| `debugInfo` | `stripDebugInfo` (Phase A) with `DebugInfoLevel::None`. |
| `glslSSBO` | `lowerGLSLShaderStorageBufferObjectsToStructuredBuffers`. |
| `globalVaryingVar` | `translateGlobalVaryingVar` (Phase B). |
| `resolveVaryingInputRef` | `resolveVaryingInputRef` (Phase C). |
| `bindExistential` | `bindExistentialSlots`. |
| `coverageTracing` | `instrumentCoverage` and `finalizeCoverageInstrumentationMetadata` (Phase A). |
| `enumType` | `lowerEnumType`. Also set by `kIROp_CastEnumToInt` / `kIROp_CastIntToEnum` / `kIROp_EnumCast`, not only by `kIROp_EnumType`. |
| `unresolvedMatrixLayout` | `specializeMatrixLayout` (Phase A). |
| `autodiff` | `checkAutodiffPatterns`, `finalizeAutoDiffPass` (with `stripAutoDiffDecorations` on the `else` arm), and `lowerDiffTypeInfoInsts`. See [The autodiff gate](#the-autodiff-gate). |
| `lValueCast` | `lowerLValueCast` (Phase A). |
| `sumVectorMatrix` | `lowerSumVectorMatrixInsts` (Phase B). |
| `taggedUnion` | `lowerTaggedUnionTypes` (Phase B), and transitively `reinterpret`. |
| `untaggedUnion` | `lowerUntaggedUnionTypes` (Phase B); also set by every tagged-union opcode. |
| `tagOps` | `lowerTagInsts` (Phase B). |
| `tagType` | `lowerTagTypes` (Phase B). |
| `appendConsumeStructuredBuffer` | `lowerAppendConsumeStructuredBuffers` (Phase B), in conjunction with `target != HLSL`. |
| `untypedResourceHandle` | `lowerUntypedResourceHandleToUInt` (Phase B). |
| `lateRequireCapability` | `processLateRequireCapabilityInsts` (Phase C). |
| `higherOrderFunc` | `specializeHigherOrderParameters`. |
| `generics` | The post-`lowerSumVectorMatrixInsts` `eliminateDeadCode` (Phase B, line 1896), which only runs on the minimal-optimization arm. |
| `matrixSwizzleStore` | `lowerMatrixSwizzleStores`. |
| `resultType` | `lowerResultType`. |
| `conditionalType` | `lowerConditionalType`. |
| `optionalType` | `lowerReinterpretOptional`, `lowerOptionalType`. |
| `missingReturn` | `checkForMissingReturns`. |
| `reinterpret` | `lowerReinterpret`. |
| `generateOrMapComposite` | `lowerGenerateAndMapComposite` (Phase A row 14a). Set by `kIROp_GenerateComposite` / `kIROp_MapComposite`. |
| `classReferenceCheck` | `checkSpecializedClassReferenceInitialization` and `foldFieldwiseInitialization` (Phase B). Set by `kIROp_ClassDataType` / `kIROp_DeferredClassReferenceCheck`. |
| `specializeStageSwitch` | `specializeStageSwitch`. |
| `combinedTextureSamplers` | Nothing on CUDA: `lowerCombinedTextureSamplers` sits behind the HLSL / Metal* / WGSL + CPU-like switch arm, which CUDA does not enter. |
| `dynamicResourceHeap` | `lowerDynamicResourceHeap`. |
| `byteAddressBuffer` | `legalizeByteAddressBufferOps`. |
| `bindingQuery` | `lowerBindingQueries`. |
| `meshOutput` | `legalizeMeshOutputTypes`. |
| `bitcast` | `lowerBitCast`. |
| `derivativePyBindWrapper` | `generateDerivativeWrappers` (Phase B). |
| `shouldEmitSeparateDebugInfo()` | Emit `IRBuildIdentifier`. |
| `getBoolOption(ValidateUniformity)` | `validateUniformity`. slangc `-validate-uniformity`. |
| `getBoolOption(PreserveParameters)` | DCE keep-alive option. |
| `getBoolOption(ValidateWithDownstreamCompiler)` | Not a `linkAndOptimizeIR` gate: `shouldValidateWithDownstreamCompiler()` makes `CodeGenContext::emitEntryPoints` compile the emitted `CUDASource` with nvrtc afterwards. slangc `-validate-with-downstream-compiler`. |
| `getBoolOption(EmbedDownstreamIR)` | `unexportNonEmbeddableIR`. slangc `-embed-downstream-ir`. With `-target cuda` it produces no output and exits non-zero without a diagnostic (finding `cli-embed-downstream-ir-silent-failure`). |
| `getBoolOption(VulkanEmitReflection)` | `addUserTypeHintDecorations` (Phase B, line 2138; no CUDA-excluding gate). slangc `-fspv-reflect`. |
| `TraceCoverageCounterByteWidth` | Per-counter byte width for `instrumentCoverage`; default `kDefaultCoverageCounterByteWidth = 8`. A value other than 4 or 8 gives `CoverageCounterWidthBytesInvalid` (**`E45114`**). slangc `-trace-coverage-counter-width <bits>` accepts only 32 or 64 and rejects the rest as `E45113` first, so `E45114` is reachable only through the API (comment at slang-emit.cpp lines 1415-1423). |
| `TraceCoverageBoolean` | Boolean coverage flag forwarded to `instrumentCoverage` (off by default): record whether each entry executed (non-atomic store of 1) instead of an exact count. slangc `-trace-coverage-boolean`. |
| `shouldRunNonEssentialValidation()` | `checkForOptionalNoneUsage`, `checkForRecursive*`, `checkForOutOfBoundAccess`, `checkForMissingReturns` (with `reqSet.missingReturn`), `checkForInvalidShaderParameterType`, `checkGetStringHashInsts` (with `!isCpuLikeTarget`). It also feeds the `shouldDiagnoseUninitializedValues` argument of `legalizeResourceGlobalVars`. |
| `shouldPerformMinimumOptimizations()` | Gates `fuseCallsToSaturatedCooperation` and `checkUnsupportedInst`. |
| `fastIRSimplificationOptions.minimalOptimization` | Selects between full `simplifyIR` and minimal SCCP+DCE. |
| **`options.shouldLegalizeExistentialAndResourceTypes`** | `false` for the CUDA source language (line 3339); see Phase B item 4. |
| `!codeGenContext->isSpecializationDisabled()` | `specializeModule`. |
| `codeGenContext->shouldTrackLiveness()` | `LivenessUtil::addVariableRangeStarts/addRangeEnds`. |
| `codeGenContext->removeAvailableInDownstreamIR` | `removeAvailableInDownstreamModuleDecorations`. |
| `targetCaps` implies `cooperative_matrix` or `cooperative_vector` | `collectCooperativeMetadata`. |
| `ArtifactDescUtil::isCpuLikeTarget(artifactDesc)` | **False for CUDA**; see Phase B item 3. Negated, it selects `performTypeInlining` (line 1942) and `checkGetStringHashInsts` (line 1958). |
| `targetCaps` implies `optix_coopvec` | Negated: gates `lowerCooperativeVectors`; see Phase B item 1. |
| `isCUDATarget(targetRequest)` | Selects CUDA-specific arms: skip of `validateAndRemoveAssumeAddress` validation, share `transformByValueParamsToBorrows` with CPU/Metal, `lowerImmutableOrAlignedBufferLoadForCUDA`. (Lines 1194, 2863, 2906) |
| `target == CUDASource` (singled out) | Gates `expandAutodiffParameterContexts` (with Metal) and the conditional `lowerCooperativeVectors` arm; `canTargetEmitGlobalInitializers` also returns `false` for it, which forces `inlineGlobalConstantsForLegalization`. Final `PTX` runs as `CUDASource` and so matches all three. (Lines 1986, 2025, 2148) |
| `target == CUDASource / CUDAHeader` | Gates `collectOptiXEntryPointUniformParams`, the `moveEntryPointUniformParamsToGlobalScope` skip, the `removeTorchAndCUDAEntryPoints` skip, `generateDerivativeWrappers`, the `lowerBuiltinTypesForKernelEntryPoints / removeTorchKernels / handleAutoBindNames` cluster, `legalizeOptiXReportIntersectionsForCUDA`, `synthesizeActiveMask`, `legalizeEntryPointVaryingParamsForCUDA`, and the `undoParameterCopy` arm. (Lines 1507-1508, 1536-1537, 1550-1551, 1638-1639, 1828-1829, 2070, 2528-2529, 2613-2614, 2699-2700) |
| `target == PTX` (singled out) | The only switch arm inside `linkAndOptimizeIR` that names `PTX`; unreachable under the ordinary downstream path, which runs as `CUDASource`. (`synthesizeActiveMask` switch (line 2530)) |
| `target == PTX` | Triggers nvrtc invocation. (Downstream compile) |

Flags that exist but **never gate a CUDA pass**:
`nonVectorCompositeSelect` (HLSL only),
`existentialTypeLayout` (skipped because
`shouldLegalizeExistentialAndResourceTypes = false`),
`dynamicResource` (Khronos only),
`barrierFlagValidation` (HLSL / D3D only),
`rayTracingLocationOperand` (direct SPIR-V emit only).

Capability atoms and profiles themselves — how they are declared,
combined, and matched against a target — are documented on
[../cross-cutting/targets.md](../cross-cutting/targets.md); this
page only records which pass a given capability selects on CUDA.

## Loops in the pipeline

`linkAndOptimizeIR` runs no CUDA-specific pass in a loop:
`synthesizeActiveMask`, `legalizeEntryPointVaryingParamsForCUDA`,
`legalizeOptiXReportIntersectionsForCUDA`, and
`lowerImmutableOrAlignedBufferLoadForCUDA` are each called once.
nvrtc runs its own optimization loops, which are out of scope.

One CUDA pass does host a fixed-point loop internally.
`legalizeEntryPointVaryingParamsForCUDA` first calls
`inlineShaderTerminatingCalleesForRayEntryPoints` (line 1882 of
[slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp)),
which runs `for (bool changed = true; changed;)` at lines
1972-1991. Each iteration collects every `IRCall` in the entry point
whose callee transitively reaches a shader-terminating intrinsic
(`funcReachesShaderTerminatingIntrinsic`, guarded against cycles by
a `visited` set) and inlines all of them. The call-nesting depth
decreases by one per iteration and the subgraph is acyclic, so the
loop converges. The debug-build cap is
`Index maxIterations = reachable.getCount() + 1` (line 1970),
checked by `SLANG_ASSERT(iterationCount++ <= maxIterations)` (line
1974).

## Notable passes

### The autodiff gate

`finalizeAutoDiffPass` and `lowerDiffTypeInfoInsts` are the two
autodiff finalization steps in `linkAndOptimizeIR`, both gated on
`requiredLoweringPassSet.autodiff` (lines 1714 and 1744). A CUDA
module with autodiff constructs takes the finalization path; one
without them takes the stripping path.

`calcRequiredLoweringPassSet` sets the flag on any
`IRTranslateBase`, `IRTranslatedTypeBase`,
`IRDifferentialPairTypeBase`, `IRMakeDifferentialPairBase`,
`IRDifferentialPairGetDifferentialBase` or
`IRDifferentialPairGetPrimalBase` (lines 449-455), on an
`IRAttributedType` carrying an `IRNoDiffAttr`, and on
`kIROp_Annotation`, `kIROp_DetachDerivative`,
`kIROp_BackwardDifferentiate`, `kIROp_ForwardDifferentiate` and
`kIROp_DiffTypeInfo` (lines 549-553). The base-class checks match
the base, so a new leaf opcode is covered automatically, and direct
`DifferentialPair` use or a bare `no_diff` type also sets the flag.

The `else` arm is not empty. Even a module with no autodiff
constructs links in the core-module `[__AutoDiffBuiltin]` types (for
example `NullDifferential`), whose `Export` / `HLSLExport` /
`KeepAlive` decorations pin them against DCE. The skip path runs
`stripAutoDiffDecorations` directly, without an
`AutoDiffSharedContext`, so the `eliminateDeadCode` at line 1724 can
drop the unused builtins. It skips the rest of `finalizeAutoDiffPass`
(line 1175 of
[slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp)):
`processPairTypes`, `removeDetachInsts`, `removeTypeAnnotations`,
`stripNoDiffTypeAttribute` and `releaseDifferentiableInterfaces`. See
[../ir-reference/differentiation.md](../ir-reference/differentiation.md)
for the opcodes.

### `expandAutodiffParameterContexts`

Defined in
[slang-ir-expand-autodiff-parameter-contexts.cpp](../../../../source/slang/ir-passes/slang-ir-expand-autodiff-parameter-contexts.cpp)
(line 220) and called at line 1988 of `slang-emit.cpp` for
`CUDASource` and Metal only. Autodiff packages captured primal
parameters into a parameter-context struct (marked with
`IRAutodiffParameterContextTypeDecoration`), which can be a field of
the full backward context. The pass rewrites the signature of each
internal derivative function that has a definition and only direct
calls: the captured values become separate arguments and the callee
rebuilds the context, so later simplification folds field accesses
through the reconstruction. Per the file comment, passing the package
as one aggregate can make downstream CUDA or Metal compilation
materialize copies. Functions with export-like decorations
(`PublicDecoration`, `ExportDecoration`, `EntryPointDecoration`,
`CudaKernelDecoration`) and pointer or reference parameters stay
intact. Other target pipelines are left unchanged until the
optimization is validated for them.

### `collectOptiXEntryPointUniformParams`

Defined in
[slang-ir-optix-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-optix-entry-point-uniforms.cpp).
OptiX binds ray-tracing entry-point uniforms through the Shader
Binding Table (SBT), not as ordinary arguments.
`collectOptiXEntryPointUniformParams` (line 276) is a modified copy of
`collectEntryPointUniformParams` from
[slang-ir-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-uniforms.cpp).
It gathers every parameter that `isVaryingParameter(paramLayout)`
reports as **non**-varying into one collected `struct` and rewrites
each use as a field access off `kIROp_GetOptiXSbtDataPtr` (line 230),
the pointer to the entry point's SBT record. No attribute opts in;
the uniform/varying split is the selection rule. Varying parameters
stay on the entry point; on OptiX these are the ray payload and the
hit attributes (comment at lines 110-118). The temporary collected
`IRParam` is replaced by the SBT access and deleted (lines 228-232),
so none remains for `moveEntryPointUniformParamsToGlobalScope` to
move, which is why CUDA skips that pass.

### `synthesizeActiveMask`

Defined in
[slang-ir-synthesize-active-mask.cpp](../../../../source/slang/ir-passes/slang-ir-synthesize-active-mask.cpp).
PTX subgroup intrinsics (for example `__shfl_sync`, `__ballot_sync`)
need an explicit thread mask. The pass turns IR-level "active mask"
references into a synthesized mask parameter that flows through call
sites, so the emitter does not invent masks. It runs after
`fixEntryPointCallsites` (Phase B row 61), which separates launch
functions from ordinary callees so the pass can tell a launch from a
call inside divergent control flow.

### `legalizeEntryPointVaryingParamsForCUDA`

Defined in
[slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp).
Restructures kernel-entry-point parameters to match CUDA's calling
convention: `gl_*` / `SV_*` semantic-bound varying parameters become
explicit kernel arguments where applicable, and the rest become
builtin references (`threadIdx`, `blockIdx`, etc.).

The entry function at line 2800 first calls
`inlineShaderTerminatingCalleesForRayEntryPoints` (line 1882), then
runs the ordinary `processModule`. The inlining step exists because
of how OptiX ray payloads are written back.
`CUDAEntryPointVaryingParamLegalizeContext::emitPayloadWritebacks`
(line 2035) inserts the payload write-back before each
shader-terminating call (`IgnoreHit` / `AcceptHitAndEndSearch`), but
it scans only the entry point's *own* blocks. A terminating call
inside an ordinary (non-`[ForceInline]`) callee was missed, so the
ray ended before the epilogue wrote the payload back and the caller's
payload mutations were lost. The pre-pass follows the call graph with
`funcReachesShaderTerminatingIntrinsic` (line 1804), resolving each
callee through `getResolvedCalleeFunc` (line 1785, which unwraps a
`specialize`), and inlines every terminate-reaching callee into the
ray entry point, as an explicit `[ForceInline]` already did. If a
callee cannot be flattened, the pass reports
`Diagnostics::ShaderTerminatingIntrinsicInNoninlinableCallee`
([slang-diagnostics.lua](../../../../source/slang/slang-diagnostics.lua))
at line 2028. The recursive case never reaches that diagnostic:
`checkForRecursiveFunctions` (Phase B, row 25) rejects a recursive
callee earlier with `E55201`, so the cycle check at line 1806 only
guarantees termination (comment at lines 1800-1803). The scan
follows only callees that resolve to an `IRFunc` with a body;
unresolved indirect calls are skipped (lines 2010-2012; comment at
lines 1776-1783).

The shared base class `EntryPointVaryingParamLegalizeContext` legalizes
the entry-point *result* before the parameter loop, so diagnostics
raised there must not read the per-parameter `m_param`. The base
clears `m_param` / `m_paramLayout` at the start of each entry point
(lines 424-425) and routes unsupported-varying diagnostics through
`getUnsupportedVaryingDiagnosticLoc` (line 1062), which falls back to
the entry-point function's `sourceLoc`. The CUDA hit-attribute path,
where a parameter is always present, asserts that with
`SLANG_RELEASE_ASSERT` (line 2613). That path diagnoses a hit
attribute that needs more than `kMaxOptiXHitAttributeRegisters` (line
1138, value 8) registers.

### `legalizeOptiXReportIntersectionsForCUDA`

Defined at line 2810 of
[slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp);
it constructs a `CUDAEntryPointVaryingParamLegalizeContext` and runs
`legalizeOptiXReportIntersections` (line 2320). The `ReportHit`
intrinsic in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lowers
its CUDA arm to the three-operand `kIROp_ReportOptiXIntersection`
marker (`tHit`, `hitKind`, one attribute aggregate; declared at line
21685). The pass finds each such instruction, flattens the aggregate
field-wise (structs, fixed-size arrays, matrices, vectors) into
scalar leaves with `flattenOptiXHitAttributes` (line 2228), and
replaces the instruction with one carrying `tHit`, `hitKind` and the
leaves. A leaf must be `float`, `bool`, or an 8/16/32-bit integer
(`isSupportedOptiXHitAttributeLeaf`, line 2242); a type that cannot
be flattened diagnoses `OptixHitAttributeTypeNotSupported`
(**`E55217`**), and more than `kMaxOptiXHitAttributeRegisters` (8)
leaves diagnoses `OptixHitAttributeTooLarge` (**`E55218`**), both
in [slang-diagnostics.lua](../../../../source/slang/slang-diagnostics.lua).
The CUDA emitter then writes `optixReportIntersection(...)`, passing
float leaves through `__float_as_uint`. The pass runs in
`linkAndOptimizeIR` after the post-force-inlining simplification
(Phase B row 53) and is separate from the entry-point varying-param
legalization in Phase C.

### `lowerBuiltinTypesForKernelEntryPoints`, `removeTorchKernels`, `handleAutoBindNames`

Phase B, lines 1830-1832. All three are defined in
[slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp)
and select their work by decoration, so on a CUDA compile without
`slangpy` bindings they are no-ops.

`lowerBuiltinTypesForKernelEntryPoints` (line 1130) collects the
functions with an `IRCudaKernelDecoration` (the `[CudaKernel]`
attribute) and rewrites each parameter of a Slang builtin aggregate
type into a plain CUDA-representable equivalent with `lowerType` from
[slang-ir-lower-cuda-builtin-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-cuda-builtin-types.cpp).
The original type stays: the generated
`LoweredBuiltinTypeInfo::convertLoweredToOriginal` function runs at
the top of the kernel body, so the body keeps using the original type
while the signature is CUDA-clean.

`removeTorchKernels` (line 1342) deletes every global function with an
`IRTorchEntryPointDecoration`; on the CUDA arm the host-side Torch
entry points go and the kernels stay.

`handleAutoBindNames` (line 1356) rewrites, for each global with an
`IRAutoPyBindCudaDecoration` (the `[AutoPyBindCUDA]` attribute,
`core.meta.slang` line 5010), an existing `ExternCpp` name to
`__kernel__<name>` (line 1366) and removes the autobind decoration.
That frees the original name for the generated host wrapper, to which
`generateCUDAWrapperForFunc` (line 1017) hands it (lines 1118-1121).
The rename is not visible in CUDA source text: the
`IREntryPointDecoration` branch of `CLikeSourceEmitter::generateName`
([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
line 1222) returns before the `IRExternCppDecoration` branch (line
1254), so such a kernel still emits as `extern "C" __global__ void
myKernel(...)`. The rename matters on the `PyTorchCppBinding` arm.

### `lowerImmutableOrAlignedBufferLoadForCUDA`

Phase C, line 2908, gated only on `isCUDATarget(targetRequest)`; the
pass is CUDA-specific. One `processInst` walk (lines 449-533) of
[slang-ir-cuda-immutable-load.cpp](../../../../source/slang/ir-passes/slang-ir-cuda-immutable-load.cpp)
does two jobs, and an aligned load from an immutable location gets
both.

**Immutable loads.** For a plain `kIROp_Load`, the pass requires that
`isPointerToImmutableLocation` accept the root address and that
`isAddressIntoCudaConstantParameterGroup` (line 82) reject the
original address. A `kIROp_StructuredBufferLoad` is first turned into
an element pointer and is likewise rewritten when its value type has
a supported load method. A successful rewrite becomes CUDA's `__ldg`
read-only-cache load, represented as `kIROp_CUDALDG` (line 245).

The group check is a memory-space rule. The front end collects
top-level declarations such as `uniform uint gValue` into an
`IRUniformParameterGroupType` global, which
`CUDASourceEmitter::emitParameterGroupImpl` emits as
`extern "C" __constant__ ... SLANG_globalParams`. A direct field read
is immutable but does not address CUDA global memory, and `__ldg`
lowers to PTX `ld.global.nc`, so the pass leaves it unchanged. The
check uses the unpeeled load pointer, because `getRootAddr` does not
peel bit-cast, reinterpret, pointer-cast or offset operations while
`peelAddressForwardingOps` does. A pointer stored in the group, such
as the backing pointer of a `StructuredBuffer<T>`, stays eligible:
after the pointer is loaded, that `Load` roots the pointed-to access.

The rewrite is type-directed, because `__ldg` accepts only a fixed
set of operand types. `createLoadFuncForType` (lines 224-426)
recognizes the scalars (`float`, `half`, `double`, the sized
int/uint types, `bool`, `char`), `kIROp_PtrType`, `kIROp_VectorType`,
`kIROp_MatrixType`, `kIROp_ArrayType` and `kIROp_StructType`. A
scalar maps straight to `kIROp_CUDALDG`. A pointer has no `__ldg`
overload, so the pass loads its 64 bits through the `uint64_t`
overload and bit-casts them back. A vector maps directly only when it
has a CUDA vector type; otherwise one `kIROp_CUDALDG` per element is
reassembled. Anything larger gets a generated per-type function,
name-hinted `slang_ldg`.

The `kIROp_MatrixType` arm is reachable for a buffer-element matrix
that stays a matrix: the default policy leaves a matrix unlowered when
its layout is the default (row-major on CUDA) under Natural rules
([slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp)
lines 2700-2716), and CUDA is not a `legalizeMatrixTypes` target.
Other matrices are wrapped in a `_MatrixStorage_*` struct (line
2917) that holds a scalar array
([slang-ir-lower-cuda-builtin-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-cuda-builtin-types.cpp)
lines 150-167), so that load takes the `kIROp_StructType` arm. Any
other type op yields an empty `LoadMethod` (line 426), and an array
or struct whose element or field walk hits one returns empty as well
(lines 391 and 417); an opaque leaf such as a resource handle is an
example. `processInst` then leaves the original load unchanged, so
the pass is a best-effort optimization, not a legalization.

**Aligned accesses.** A load or store that carries an `IRAlignedAttr`
(from `loadAligned<N>` / `storeAligned<N>`,
[core.meta.slang](../../../../source/slang/core.meta.slang) lines
1612 and 1628) is rewritten to go through a wrapper struct
`T_alignedN { T val; }`. The wrapper carries an `IRAlignmentDecoration`,
which `CUDASourceEmitter::emitPostKeywordTypeAttributesImpl` prints as
`__align__(N)`, because CUDA C++ has no per-access alignment
annotation: the compiler derives it from the pointee type.
`tryGetAlignedWrapper` applies the rewrite only when the pointer is a
user pointer in device memory, the CUDA-layout alignment of the value
type is below `N`, and the type size is a multiple of `N`, so that the
wrapper has exactly the size of the value. Otherwise the access stays
an ordinary load or store, which is correct because alignment is only
a hint. A load becomes a bit-cast of the pointer to the wrapper
pointer, a load, and a field extract of `val`; a store builds the
wrapper with `makeStruct` and stores it. `getOrCreateAlignedWrapper`
shares one wrapper per (type, alignment) pair.

### `undoParameterCopy` and `transformByValueParamsToBorrows`

CUDA shares the `undoParameterCopy` arm with CPU and Metal (line
2703): it rewrites the front end's explicit `inout` copy-in /
copy-out wrappers as pass-by-pointer. `transformByValueParamsToBorrows`
(line 2864, with `targetRequest`) converts struct and array `in`
parameters of non-entry-point functions to `borrow in` parameters; it
runs after `legalizeMatrixTypes` because it does not transform matrix
parameters. On CUDA it also retypes each entry point's uniform
parameters of those types to `ByValueBorrowInParam<T, LaunchParameter>`,
so a callee that borrows receives `&param` while the emitted kernel
still declares the parameter by value. That relies on
`legalizeEntryPointVaryingParamsForCUDA` and
`collectOptiXEntryPointUniformParams` having left only uniforms on the
entry point. The earlier `translateEntryPointInParamToBorrow` (Phase A row 5)
handles the entry point's own varying `in` parameters.

### Effect of `shouldLegalizeExistentialAndResourceTypes = false`

Line 3339 of `slang-emit.cpp`; the skipped block and the fallback
`legalizeEmptyTypes` are listed in Phase B item 4. CUDA's C++-based
type system handles existential (interface-typed) values and resource
types through templates and CUDA primitive types; the generic
legalization would produce shapes that nvrtc does not need and the
CUDA emitter is not prepared for. The block also holds
`validateStructuredBufferResourceTypes` (line 2214), which does not
run. Line 2944 runs `legalizeEmptyTypes` again unconditionally for
AD 2.0 needs.

### `eliminatePhis` with default options

CUDA uses the default `PhiEliminationOptions`; the emitted CUDA C++
uses explicit per-branch assignments to function-local variables.

### `inlineGlobalConstantsForLegalization` for CUDA

`canTargetEmitGlobalInitializers` (line 424) returns `false` for
`CUDASource` because nvrtc rejects dynamic initialization of
`__device__` variables, so `emitEntryPointsSourceFromIR` (line 3328)
sets `targetCanEmitGlobalInitializer = false` and the pass inlines
constants at every use site (Phase B row 58). A final `PTX` request
runs it as `CUDASource`; `CUDAHeader` skips it.

### Downstream nvrtc

For `CodeGenTarget::PTX`, the downstream compile path invokes nvrtc
(or the runtime CUDA compiler) on the emitted CUDA C++. nvrtc alone
validates that source, with one opt-in exception: with
`-validate-with-downstream-compiler`
(`CompilerOptionName::ValidateWithDownstreamCompiler`), a `cuda`
request also compiles the emitted `CUDASource` text to PTX through
`validateEmittedSourceWithDownstream` and discards the result, so
nvrtc errors fail the compile. `CUDAHeader` has no such mapping and
reports `ValidateWithDownstreamCompilerUnsupportedTarget`; nvrtc
compiles device code only, so host code such as a `CudaHost` function
fails the validation. The `RequiresOptix` downstream flag, which
makes nvrtc see the OptiX headers, is set when the emitter called
`requireOptiX()` (cooperative-vector emission) or when the pipeline
type is ray tracing (`slang-code-gen.cpp` lines 645 and 1010).

## See also

- [../pipeline/04-ast-to-ir.md](../pipeline/04-ast-to-ir.md) —
  AST → IR lowering.
- [../pipeline/05-ir-passes.md](../pipeline/05-ir-passes.md) —
  unordered topical catalog of IR passes.
- [../pipeline/06-emit.md](../pipeline/06-emit.md) — backend emit
  overview.
- [../cross-cutting/targets.md](../cross-cutting/targets.md) —
  per-target options, capability sets, and target predicates.
- [../ir-reference/index.md](../ir-reference/index.md) —
  per-opcode catalog.
- [../ir-reference/differentiation.md](../ir-reference/differentiation.md)
  — the autodiff opcodes that set `requiredLoweringPassSet.autodiff`.
- [spirv.md](spirv.md), [hlsl.md](hlsl.md), [metal.md](metal.md),
  [wgsl.md](wgsl.md) — peer per-target pipeline pages.
- [index.md](index.md) — cross-target navigation hub.
- [../../../user-guide/09-targets.md](../../../user-guide/09-targets.md#cuda-and-optix)
  — user-facing CUDA and OptiX target documentation.
