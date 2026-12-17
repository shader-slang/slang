---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:25:13Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 2e95725b4aff93d8c1b8b63fdb90d700b03dbc4786ce817a9365440082a702a0
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# HLSL Target Pipeline

This page documents the ordered IR-pass and downstream-binary
sequence executed when Slang compiles for the HLSL target. It is
written for a compiler developer who needs to find where in the
HLSL codegen pipeline a particular pass runs, what condition
selects it, and how the emitted HLSL source flows into DXC (DXIL)
or fxc (DXBytecode). Inside
`linkAndOptimizeIR` the only target enum that appears is
`CodeGenTarget::HLSL`; downstream binary requests (`DXIL` for DXC,
`DXBytecode` for fxc) ride the same IR path and diverge only in the
downstream-compile dispatch (`emitWithDownstreamForEntryPoints`).
Several predicates detect HLSL via `isD3DTarget(targetRequest)`.

This page complements
[../pipeline/05-ir-passes.md](../pipeline/05-ir-passes.md), which
is an unordered topical catalog of every IR pass. Branches in
`linkAndOptimizeIR` gated on a sibling target (SPIR-V, Metal,
WGSL, CUDA, CPU, GLSL, PyTorch) are filtered out of the diagrams
and tables below.

**The sequence below is not an unconditional list.** Many passes run
only when the linked IR contains the construct they handle. That
predicate is the `RequiredLoweringPassSet` struct declared in
[slang-code-gen.h](../../../../source/slang/slang-code-gen.h)
(lines 52-102, 42 boolean flags), computed by the recursive
`calcRequiredLoweringPassSet` walk at
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp) line 435
and invoked twice inside `linkAndOptimizeIR` — once immediately
after `linkIR` (line 1191, after the struct is reset to `{}` at
line 1189) and once after specialization (line 1818). Flags
**accumulate**: the second call does not reset the struct, so a
construct seen by the first scan keeps its flag even after
specialization deletes it. That is deliberate: a needed lowering is
never skipped, at the cost of occasional stale-true gates that cost
only a no-op module walk. Read a `reqSet.*` entry in the **Gate**
column as "skipped entirely on modules that never used the feature".

## Source

- [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) —
  `linkAndOptimizeIR` (line 1112) is the orchestrator;
  `emitEntryPointsSourceFromIR` (line 3197) constructs the
  `HLSLSourceEmitter` and emits HLSL text;
  `calcRequiredLoweringPassSet` (line 435) computes the gate
  predicate.
- [slang-code-gen.h](../../../../source/slang/slang-code-gen.h) —
  declares `RequiredLoweringPassSet` (the `reqSet.*` gates) and
  `CodeGenContext`.
- [slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp) —
  `CodeGenContext::_emitEntryPoints` and `emitEntryPoints` dispatch,
  `findDownstreamCompiler` / `compileSourceWithDownstream` (the DXC and
  fxc hand-off) and `validateEmittedSourceWithDownstream`.
- [slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp)
  — `HLSLSourceEmitter` implementation.
- [slang-emit-hlsl-prelude.cpp](../../../../source/slang/emission/slang-emit-hlsl-prelude.cpp)
  — `HLSLSourceEmitter` members that map IR constructs to HLSL
  *named* constants and type spellings:
  `emitWorkGraphRecordType` (line 539) plus its
  `getWorkGraphRecordTypeName` table (line 509), and
  `emitNamedMemoryTypeFlagSet` / `emitNamedSemanticFlagSet`
  (lines 553 and 586).
- [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
  — shared C-like emitter base class.
- [slang-ir-hlsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-hlsl-legalize.cpp)
  — HLSL-only validation helper `validateBarrierFlagsForHLSL`
  (line 67). The three HLSL ray-payload legalizers that used to
  live here (`legalizeNonStructParameterToStructForHLSL`,
  `legalizeEmptyRayPayloadsForHLSL`,
  `legalizeRayPayloadAccessQualifiersForHLSL`) no longer exist; the
  file defines nothing else.
- [slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp)
  — `legalizeRayTracingPayloads` (line 884), the single pass that
  now handles empty ray payloads, non-struct D3D payloads and hit
  attributes, and SM 6.7 payload access qualifiers for D3D
  targets. This file is not among the manifest's watched paths.
- [slang-ir-wrap-structured-buffers.cpp](../../../../source/slang/ir-passes/slang-ir-wrap-structured-buffers.cpp)
  — `wrapStructuredBuffersOfMatrices`, the HLSL-only structured-buffer-of-matrices wrapper.
- [slang-ir-legalize-binary-operator.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-binary-operator.cpp)
  — `legalizeLogicalAndOr` runs for HLSL.
- [slang-target-program.h](../../../../source/slang/slang-target-program.h)
  / [slang-compiler-options.h](../../../../source/slang/slang-compiler-options.h)
  — gate sources.

## High-level phase diagram

```mermaid
flowchart TD
  entry[emitEntryPointsSourceFromIR]
  entry --> linkOpt[linkAndOptimizeIR]
  linkOpt --> phaseA["Phase A: Link and entry-point prep"]
  phaseA --> phaseB["Phase B: Specialization and type legalization"]
  phaseB --> phaseC["Phase C: HLSL legalization, lowering, phi elimination"]
  phaseC --> phaseD["Phase D: HLSL emit + DXC / fxc"]
  phaseD --> artifact[HLSL text or DXIL or DXBytecode]
```

Unlike Metal and WGSL, HLSL has **no single legalization driver**
function. The HLSL-specific transformations are spread across
several individual `SLANG_PASS` calls in Phases B and C.

## Phase A: Link and entry-point prep

Spans roughly lines 1147-1608 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp), from the
`linkIR` call to `lowerEnumType`. HLSL hits the `default` arm of
every per-target switch in this phase. HLSL is non-Khronos, so the
`!isKhronosTarget && reqSet.glslSSBO` gate at line 1212 lets
`lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` fire. The
first `calcRequiredLoweringPassSet` scan happens at line 1191,
before the first gated pass in the phase, so every `reqSet.*` gate
below is evaluated against freshly linked IR.

```mermaid
flowchart TD
  linkIRn[linkIR]
  rLM[removeLifetimeMarkers]
  reqSet1[calcRequiredLoweringPassSet]
  vaaa[validateAndRemoveAssumeAddress]
  stripDI[stripDebugInfo]
  ssbo[lowerGLSLShaderStorageBufferObjectsToStructuredBuffers]
  tEPInBorrow[translateEntryPointInParamToBorrow]
  rGC[replaceGlobalConstants]
  bES[bindExistentialSlots]
  iC[instrumentCoverage]
  cGUP[collectGlobalUniformParameters]
  cEPD[checkEntryPointDecorations]
  aDMD[addDenormalModeDecorations]
  cEPUP[collectEntryPointUniformParams]
  mEPUP[moveEntryPointUniformParamsToGlobalScope]
  rTCEP[removeTorchAndCUDAEntryPoints]
  fCIM[finalizeCoverageInstrumentationMetadata]
  lLVC[lowerLValueCast]
  lGMC[lowerGenerateAndMapComposite]
  sML[specializeMatrixLayout]
  lET[lowerEnumType]

  linkIRn --> rLM --> reqSet1 --> vaaa --> stripDI --> ssbo --> tEPInBorrow --> rGC --> bES --> iC --> cGUP --> cEPD --> aDMD --> cEPUP --> mEPUP --> rTCEP --> fCIM --> lLVC --> lGMC --> sML --> lET
```

(Conditional gates are omitted from the diagram for readability;
see the conditional-gates table below for the full set.)

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `linkIR` | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) | (always) | |
| 1a | `removeLifetimeMarkers` | [slang-ir-explicit-ownership.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-ownership.cpp) | `!doesTargetSupportClassInstances(targetRequest)` (line 1185; true for HLSL) | Line 1186, before the first scan. Lowering marks where each local that can hold a class reference goes out of scope; only host C++ can release such a reference, so every other target drops the markers first. |
| 2 | `validateAndRemoveAssumeAddress` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | `reqSet.assumeAddress` (line 1193) | Call at line 1196, after the first `calcRequiredLoweringPassSet` scan (line 1191); the flag is set by `kIROp_AssumeAddress`. Its `validate` argument is `!isCPUTarget && !isCUDATarget` (line 1195), so HLSL passes `true`. |
| 3 | `stripDebugInfo` | [slang-ir-strip-debug-info.cpp](../../../../source/slang/ir-passes/slang-ir-strip-debug-info.cpp) | `reqSet.debugInfo && DebugInfoLevel::None` (line 1207) | The condition also holds for `HostVM` at every debug level, which does not apply to HLSL. |
| 4 | `lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` | [slang-ir-lower-glsl-ssbo-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-glsl-ssbo-types.cpp) | `!isKhronosTarget && reqSet.glslSSBO` (line 1212) | HLSL is non-Khronos. |
| 5 | `translateEntryPointInParamToBorrow` | [slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp) | (always) | |
| 6 | `replaceGlobalConstants` | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) | (always) | |
| 7 | `bindExistentialSlots` | [slang-ir-bind-existentials.cpp](../../../../source/slang/ir-passes/slang-ir-bind-existentials.cpp) | `reqSet.bindExistential` | |
| 8 | `instrumentCoverage` | [slang-ir-coverage-instrument.cpp](../../../../source/slang/ir-passes/slang-ir-coverage-instrument.cpp) | `reqSet.coverageTracing` | Takes a counter byte-width (`TraceCoverageCounterByteWidth`, default uint64; only 4 or 8 are valid, else `CoverageCounterWidthBytesInvalid`, **E45114**) and a boolean-coverage flag (`TraceCoverageBoolean`, `-trace-coverage-boolean`), both resolved in the `reqSet.coverageTracing` block that opens at line 1365; the call is at line 1460. A bindless-index request on a non-Khronos target such as HLSL fails with `CoverageBindlessTargetNotSupported` before the gate is tested (lines 1281-1363). `-trace-coverage-counter-width` takes *bits*; the CLI parser rejects any value other than 32 or 64 as **E45113**, so E45114 is reachable only through the API option. |
| 9 | `collectGlobalUniformParameters` | [slang-ir-collect-global-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-collect-global-uniforms.cpp) | (always) | |
| 10 | `checkEntryPointDecorations` | [slang-ir-entry-point-decorations.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-decorations.cpp) | (always) | |
| 11 | `addDenormalModeDecorations` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Static helper (line 898); call at line 1485. It returns at once unless a denormal mode is not `FloatingPointDenormalMode::Any` (lines 907-910). Only the SPIR-V emitter reads the resulting decorations ([slang-emit-spirv.cpp](../../../../source/slang/emission/slang-emit-spirv.cpp) lines 6604 and 6622), so HLSL text carries no marker. |
| 12 | `collectEntryPointUniformParams` | [slang-ir-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-uniforms.cpp) | (always, HLSL via `default` arm) | |
| 13 | `moveEntryPointUniformParamsToGlobalScope` | [slang-ir-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-uniforms.cpp) | (always, HLSL via `default` arm) | |
| 14 | `removeTorchAndCUDAEntryPoints` | [slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp) | (always, HLSL via `default` arm) | |
| 15 | `finalizeCoverageInstrumentationMetadata` | [slang-ir-coverage-instrument.cpp](../../../../source/slang/ir-passes/slang-ir-coverage-instrument.cpp) | `reqSet.coverageTracing` | Post-packing pass that fills CPU/CUDA uniform-marshaling fields on the coverage `ArtifactPostEmitMetadata`. No-op for HLSL in practice. |
| 16 | `lowerLValueCast` | [slang-ir-lower-l-value-cast.cpp](../../../../source/slang/ir-passes/slang-ir-lower-l-value-cast.cpp) | `reqSet.lValueCast` (line 1582) | Flag is set by `kIROp_InOutImplicitCast` / `kIROp_OutImplicitCast` (line 680); previously unconditional. |
| 16a | `lowerGenerateAndMapComposite` | [slang-ir-lower-generate-and-map-composite.cpp](../../../../source/slang/ir-passes/slang-ir-lower-generate-and-map-composite.cpp) | `reqSet.generateOrMapComposite` (line 1595) | Line 1596. Turns `kIROp_GenerateComposite` / `kIROp_MapComposite` (front-end instructions from the `slang.functional` intrinsics) into per-element loops before specialization. |
| 17 | `specializeMatrixLayout` | [slang-ir-specialize-matrix-layout.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-matrix-layout.cpp) | `reqSet.unresolvedMatrixLayout` (line 1601) | Fills in the default matrix layout where the source left it unspecified; runs before specialization and before `lowerEnumType`, which erases the `MatrixLayoutMode` type it looks for. The flag is set by a `kIROp_MatrixType` whose layout operand is not a literal or is `SLANG_MATRIX_LAYOUT_MODE_UNKNOWN` (line 704). |
| 18 | `lowerEnumType` | [slang-ir-lower-enum-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-enum-type.cpp) | `reqSet.enumType` (line 1607) | |

Filtered out for HLSL in this phase: the CUDA / CUDAHeader arm of
the entry-point-param switch
(`collectOptiXEntryPointUniformParams`); the CPP / Host* arms.

## Phase B: Specialization and type legalization

Spans roughly lines 1621-2364 of `slang-emit.cpp`, from the first
`simplifyIR` to `wrapStructuredBuffersOfMatrices`. HLSL hits
unique arms in several places:

- `legalizeNonVectorCompositeSelect` runs (line 1796,
  `case CodeGenTarget::HLSL`).
- `lowerCooperativeVectors` is **skipped** for HLSL (line 2023,
  `case CodeGenTarget::HLSL: break;`). DXC understands HLSL's cooperative-vector
  intrinsics directly.
- `validateBarrierFlagsForHLSL` runs (line 2099), gated on
  `(target == HLSL || isD3DTarget) && reqSet.barrierFlagValidation`.
  This is a *diagnostic* pass, not a transform, and it returns
  `SLANG_FAIL` immediately when it reports an error.
- `lowerCombinedTextureSamplers` fires (HLSL in the
  HLSL/Metal/WGSL arm at lines 2122-2134).
- `lowerAppendConsumeStructuredBuffers` is **skipped**
  (`target != HLSL` is false): HLSL has native
  `AppendStructuredBuffer<T>` and `ConsumeStructuredBuffer<T>`
  types.
- Inside the `shouldLegalizeExistentialAndResourceTypes` block
  (line 2155), `legalizeRayTracingPayloads` runs first (line 2162).
  It replaces three older HLSL ray-payload passes; see the
  [`legalizeRayTracingPayloads`](#legalizeraytracingpayloads)
  section below.
- After `legalizeResourceTypes`, HLSL runs `translateGlobalVaryingVar`,
  `fixEntryPointCallsites`, `moveGlobalVarInitializationToEntryPoints`
  and `legalizeResourceGlobalVars` (lines 2251-2272); earlier
  revisions placed them in Phase C.
- `wrapStructuredBuffersOfMatrices` runs (HLSL-only arm,
  lines 2353-2364).

The second `calcRequiredLoweringPassSet` scan sits in the middle of
this phase (line 1818), which is why gates such as
`reqSet.taggedUnion` and `reqSet.barrierFlagValidation` — both
evaluated after that point — can see constructs that specialization
introduced.

```mermaid
flowchart TD
  s1[simplifyIR default]
  vu[validateUniformity]
  fSC[fuseCallsToSaturatedCooperation]
  cAP[checkAutodiffPatterns]
  dCC[diagnoseCircularConformances]
  sM[specializeModule]
  vMGVT[validateMutableGlobalVariableTypes]
  sHOP[specializeHigherOrderParameters]
  adGate{reqSet.autodiff}
  fADP[finalizeAutoDiffPass]
  sADD[stripAutoDiffDecorations]
  lMSS[lowerMatrixSwizzleStores]
  dce1[eliminateDeadCode]
  cUCT[checkUnsupportedClassTypes]
  fS[finalizeSpecialization]
  lDTI[lowerDiffTypeInfoInsts]
  lCT[lowerConditionalType]
  lRO[lowerReinterpretOptional]
  cSCR{reqSet.classReferenceCheck}
  cSCRI[checkSpecializedClassReferenceInitialization]
  cONU[checkForOptionalNoneUsage]
  lOT[lowerOptionalType]
  fFI[foldFieldwiseInitialization]
  lRT[lowerResultType]
  lNVCS["legalizeNonVectorCompositeSelect (HLSL only)"]
  bfvGate{"reqSet.barrierFlagValidation<br/>(HLSL / D3D only)"}
  vBFH[validateBarrierFlagsForHLSL]
  lURH[lowerUntypedResourceHandleToUInt]
  reqSet2[calcRequiredLoweringPassSet]
  dUR[detectUninitializedResources]
  rAIDD[removeAvailableInDownstreamModuleDecorations]
  checks["checkForRecursive* checkForOutOfBoundAccess<br/>checkForMissingReturns checkForInvalidShaderParameterType"]
  iAVS[inferAnyValueSizeWhereNecessary]
  uPWT[unpinWitnessTables]
  lSVMI[lowerSumVectorMatrixInsts]
  s2aGate{"!fastIRSimplificationOptions.minimalOptimization"}
  s2a[simplifyIR fast]
  dce2a[eliminateDeadCode]
  lTUT[lowerTaggedUnionTypes]
  lUUT[lowerUntaggedUnionTypes]
  lR[lowerReinterpret]
  lSIDC[lowerSequentialIDTagCasts]
  lTI[lowerTagInsts]
  lTT[lowerTagTypes]
  dce3[eliminateDeadCode]
  lE[lowerExistentials]
  rWUI[removeWeakUseInsts]
  pTIN[performTypeInlining]
  dceTI["eliminateDeadCode (direct call)"]
  cGSHI[checkGetStringHashInsts]
  lTu[lowerTuples]
  gAVMF[generateAnyValueMarshallingFunctions]
  sSS[specializeStageSwitch]
  lCV_skip["(skipped) lowerCooperativeVectors HLSL break"]
  pFI1[performForceInlining]
  minOptGate{fastIRSimplificationOptions.minimalOptimization}
  sccp["applySparseConditionalConstantPropagation"]
  dceMinOpt[eliminateDeadCode]
  s2b[simplifyIR default]
  tSCP[threadSwitchOnConstantPhi]
  cTDC[checkTargetDefinedConstantIntOps]
  cUCE[checkUnevaluableConstExprInsts]
  lACSB_skip["(skipped) lowerAppendConsumeStructuredBuffers HLSL has native"]
  lCTS[lowerCombinedTextureSamplers]
  vERGate{getBoolOption VulkanEmitReflection}
  aUTHD[addUserTypeHintDecorations]
  lEA[legalizeEmptyArray]
  lVT[legalizeVectorTypes]
  iGC[inlineGlobalConstantsForLegalization]
  lRTP[legalizeRayTracingPayloads]
  lETL[legalizeExistentialTypeLayout]
  vSBRT[validateStructuredBufferResourceTypes]
  lRTR[legalizeResourceTypes]
  gvvGate{reqSet.globalVaryingVar}
  tGVV[translateGlobalVaryingVar]
  fEPC[fixEntryPointCallsites]
  mGVI[moveGlobalVarInitializationToEntryPoints]
  lRGV[legalizeResourceGlobalVars]
  s2cGate{fastIRSimplificationOptions.minimalOptimization}
  s2c[simplifyIR fast]
  dce2c[eliminateDeadCode]
  lDRH[lowerDynamicResourceHeap]
  sRU[specializeResourceUsage]
  sFBLA1[specializeFuncsForBufferLoadArgs]
  dBL[deferBufferLoad]
  sAP[specializeArrayParameters]
  cSA[checkStaticAssert]
  wSBoM[wrapStructuredBuffersOfMatrices]

  s1 --> vu --> fSC --> cAP --> dCC --> sM --> vMGVT --> sHOP --> adGate
  adGate -->|true| fADP --> lMSS
  adGate -->|false| sADD --> lMSS
  lMSS --> dce1 --> cUCT --> fS --> lDTI --> lCT --> lRO --> cSCR
  cSCR -->|true| cSCRI --> cONU
  cSCR -->|false| cONU
  cONU --> lOT --> fFI --> lRT --> lNVCS --> reqSet2 --> dUR --> rAIDD --> checks --> iAVS --> uPWT --> lSVMI --> s2aGate
  s2aGate -->|true| s2a --> lTUT
  s2aGate -->|"false, and reqSet.generics"| dce2a --> lTUT
  lTUT --> lUUT --> lR --> lSIDC --> lTI --> lTT --> dce3 --> lE --> rWUI --> pTIN --> dceTI --> cGSHI --> lTu --> gAVMF --> sSS --> lCV_skip --> pFI1 --> minOptGate
  minOptGate -->|true| sccp --> dceMinOpt --> tSCP
  minOptGate -->|false| s2b --> tSCP
  tSCP --> cTDC --> cUCE --> bfvGate
  bfvGate -->|true| vBFH --> lACSB_skip
  bfvGate -->|false| lACSB_skip
  lACSB_skip --> lCTS --> vERGate
  vERGate -->|true| aUTHD --> lEA
  vERGate -->|false| lEA
  lEA --> lVT --> iGC --> lRTP --> lETL --> vSBRT --> lRTR --> gvvGate
  gvvGate -->|true| tGVV --> fEPC
  gvvGate -->|false| fEPC
  fEPC --> mGVI --> lRGV --> s2cGate
  s2cGate -->|true| dce2c --> lURH
  s2cGate -->|false| s2c --> lURH
  lURH --> lDRH --> sRU --> sFBLA1 --> dBL --> sAP --> cSA --> wSBoM
```

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | Line 1621; `defaultIRSimplificationOptions`. |
| 2 | `validateUniformity` | [slang-ir-uniformity.cpp](../../../../source/slang/ir-passes/slang-ir-uniformity.cpp) | `getBoolOption(ValidateUniformity)` (line 1623) | |
| 3 | `fuseCallsToSaturatedCooperation` | [slang-ir-fuse-satcoop.cpp](../../../../source/slang/ir-passes/slang-ir-fuse-satcoop.cpp) | `!shouldPerformMinimumOptimizations` (line 1633) | |
| 4 | `checkAutodiffPatterns` | [slang-ir-check-differentiability.cpp](../../../../source/slang/ir-passes/slang-ir-check-differentiability.cpp) | `reqSet.autodiff` (line 1651) | |
| 5 | `diagnoseCircularConformances` | [slang-ir-any-value-inference.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-inference.cpp) | (always) | Line 1674. |
| 6 | `specializeModule` | [slang-ir-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-specialize.cpp) | `!isSpecializationDisabled()` (line 1678) | |
| 7 | `validateMutableGlobalVariableTypes` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | Direct call at line 1693, not `SLANG_PASS`; `linkAndOptimizeIR` returns `SLANG_FAIL` when it reports an error. |
| 8 | `specializeHigherOrderParameters` | [slang-ir-defunctionalization.cpp](../../../../source/slang/ir-passes/slang-ir-defunctionalization.cpp) | `reqSet.higherOrderFunc` (line 1696) | |
| 9 | `finalizeAutoDiffPass` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `reqSet.autodiff` (line 1714) | Exactly one of this row and the next always runs. |
| 10 | `stripAutoDiffDecorations` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `!reqSet.autodiff` (the `else` arm at line 1720) | Removes the autodiff-only decorations that would otherwise pin `[__AutoDiffBuiltin]` types alive through DCE. |
| 11 | `lowerMatrixSwizzleStores` | [slang-ir-lower-matrix-swizzle-store.cpp](../../../../source/slang/ir-passes/slang-ir-lower-matrix-swizzle-store.cpp) | `reqSet.matrixSwizzleStore` (line 1722) | |
| 12 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | Line 1724. |
| 12a | `checkUnsupportedClassTypes` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 1733; `linkAndOptimizeIR` returns `SLANG_FAIL` if it reported an error. Only host C++ can represent class instances, so a class that survives to this point on HLSL is an error (a backstop for `-ignore-capabilities` and classes reachable only through a struct field type). |
| 13 | `finalizeSpecialization` | [slang-ir-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-specialize.cpp) | (always) | Line 1737. |
| 14 | `lowerDiffTypeInfoInsts` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) (line 994) | `reqSet.autodiff` (line 1744) | Direct call, not `SLANG_PASS`. Defined locally in `slang-emit.cpp`, not in `slang-ir-autodiff.cpp`. |
| 15 | `lowerConditionalType` | [slang-ir-lower-conditional-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-conditional-type.cpp) | `reqSet.conditionalType` | |
| 16 | `lowerReinterpretOptional` | [slang-ir-lower-reinterpret.cpp](../../../../source/slang/ir-passes/slang-ir-lower-reinterpret.cpp) | `reqSet.optionalType` | |
| 16a | `checkSpecializedClassReferenceInitialization` | [slang-ir-check-class-reference-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-check-class-reference-initialization.cpp) | `reqSet.classReferenceCheck` (line 1759) | Line 1761; `linkAndOptimizeIR` returns `SLANG_FAIL` on error. Checks generic storage typed by a type parameter, which only specialization can decide. The flag comes from `kIROp_ClassDataType` / `kIROp_DeferredClassReferenceCheck`. |
| 17 | `checkForOptionalNoneUsage` | [slang-ir-check-optional-none-usage.cpp](../../../../source/slang/ir-passes/slang-ir-check-optional-none-usage.cpp) | `shouldRunNonEssentialValidation()` | |
| 18 | `lowerOptionalType` | [slang-ir-lower-optional-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-optional-type.cpp) | `reqSet.optionalType` | |
| 18a | `foldFieldwiseInitialization` | [slang-ir-fold-fieldwise-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-fold-fieldwise-initialization.cpp) | `reqSet.classReferenceCheck` (line 1782) | Line 1783. Folds field-by-field initialization of a struct variable that holds a class reference into one `makeStruct` store. |
| 19 | `lowerResultType` | [slang-ir-lower-result-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-result-type.cpp) | `reqSet.resultType` | Line 1789. Runs after specialization, so that incompatible copies of the lowered result structure are not generated; takes only `sink`. |
| 20 | `legalizeNonVectorCompositeSelect` | [slang-ir-legalize-composite-select.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-composite-select.cpp) | `reqSet.nonVectorCompositeSelect && target == HLSL` (lines 1791, 1795) | **HLSL-only.** Rewrites selects with struct/array results into if/else with a merge parameter; matrix results are skipped. |
| 21 | `detectUninitializedResources` | [slang-ir-detect-uninitialized-resources.cpp](../../../../source/slang/ir-passes/slang-ir-detect-uninitialized-resources.cpp) | (always) | Line 1838. |
| 22 | `removeAvailableInDownstreamModuleDecorations` | [slang-ir-redundancy-removal.cpp](../../../../source/slang/ir-passes/slang-ir-redundancy-removal.cpp) | `removeAvailableInDownstreamIR` (line 1840) | |
| 23 | `checkForRecursiveTypes` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation()` (line 1845) | |
| 24 | `checkForRecursiveFunctions` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation()` | |
| 25 | `checkForOutOfBoundAccess` | [slang-check-out-of-bound-access.cpp](../../../../source/slang/ir-passes/slang-check-out-of-bound-access.cpp) | `shouldRunNonEssentialValidation()` | |
| 26 | `checkForMissingReturns` | [slang-ir-missing-return.cpp](../../../../source/slang/ir-passes/slang-ir-missing-return.cpp) | `shouldRunNonEssentialValidation() && reqSet.missingReturn` | |
| 27 | `checkForInvalidShaderParameterType` | [slang-ir-check-shader-parameter-type.cpp](../../../../source/slang/ir-passes/slang-ir-check-shader-parameter-type.cpp) | `shouldRunNonEssentialValidation()` | |
| 28 | `inferAnyValueSizeWhereNecessary` | [slang-ir-any-value-inference.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-inference.cpp) | (always) | Line 1871. |
| 29 | `unpinWitnessTables` | [slang-ir-strip-legalization-insts.cpp](../../../../source/slang/ir-passes/slang-ir-strip-legalization-insts.cpp) | (always) | Line 1880. |
| 30 | `lowerSumVectorMatrixInsts` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `reqSet.sumVectorMatrix` (line 1889) | Static helper (line 1021). Flag set by `kIROp_SumVectorElements` / `kIROp_SumMatrixElements` (line 684). |
| 31 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` (line 1892) | `fastIRSimplificationOptions`. |
| 32 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `minimalOptimization && reqSet.generics` (the `else if` arm at line 1896) | Mutually exclusive with the row above; in minimal-optimization mode with no generics in the module, neither runs. |
| 33 | `lowerTaggedUnionTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.taggedUnion` (line 1909) | When it reports that it lowered something, the caller sets `reqSet.reinterpret = true` (line 1912) so row 35 below fires — the one place a gate flag is written by a pass result rather than by a scan. |
| 34 | `lowerUntaggedUnionTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.untaggedUnion` (line 1915) | Newly gated. |
| 35 | `lowerReinterpret` | [slang-ir-lower-reinterpret.cpp](../../../../source/slang/ir-passes/slang-ir-lower-reinterpret.cpp) | `reqSet.reinterpret` (line 1918) | |
| 36 | `lowerSequentialIDTagCasts` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | (always) | Line 1921. |
| 37 | `lowerTagInsts` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.tagOps` (line 1922) | Newly gated. |
| 38 | `lowerTagTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.tagType` (line 1924) | Newly gated. |
| 39 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | Line 1927. |
| 40 | `lowerExistentials` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | (always) | Line 1929. |
| 41 | `removeWeakUseInsts` | [slang-ir-redundancy-removal.cpp](../../../../source/slang/ir-passes/slang-ir-redundancy-removal.cpp) | (always) | Line 1932. |
| 42 | `performTypeInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | `!isCpuLikeTarget` (true for HLSL; line 1942) | |
| 43 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | Direct call at line 1956, not `SLANG_PASS`, with `fastIRSimplificationOptions.deadCodeElimOptions`. |
| 44 | `checkGetStringHashInsts` | [slang-ir-string-hash.cpp](../../../../source/slang/ir-passes/slang-ir-string-hash.cpp) | `!isCpuLikeTarget && shouldRunNonEssentialValidation()` (lines 1958-1959) | |
| 45 | `lowerTuples` | [slang-ir-lower-tuple-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-tuple-types.cpp) | (always) | Line 1966. |
| 46 | `generateAnyValueMarshallingFunctions` | [slang-ir-any-value-marshalling.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-marshalling.cpp) | (always) | Line 1991. |
| 47 | `specializeStageSwitch` | [slang-ir-specialize-stage-switch.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-stage-switch.cpp) | `reqSet.specializeStageSwitch` (line 2013) | |
| - | *(skip)* `lowerCooperativeVectors` | [slang-ir-lower-coopvec.cpp](../../../../source/slang/ir-passes/slang-ir-lower-coopvec.cpp) | HLSL is the explicit `case HLSL: break;` arm at line 2023. | DXC handles cooperative vectors directly. |
| 48 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | (always) | Line 2037. |
| 49 | `applySparseConditionalConstantPropagation` | [slang-ir-sccp.cpp](../../../../source/slang/ir-passes/slang-ir-sccp.cpp) | `fastIRSimplificationOptions.minimalOptimization` (line 2043) | Minimal-optimization branch (pass call at line 2050); cleans up dead branches revealed by force-inlining before `static_assert` checks. |
| 50 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `fastIRSimplificationOptions.minimalOptimization` | Minimal-optimization branch (line 2055); paired with the SCCP pass above. |
| 51 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` (the `else` arm at line 2059) | Full simplification when not in minimal-optimization mode. |
| 52 | `threadSwitchOnConstantPhi` | [slang-ir-thread-switch-on-constant-phi.cpp](../../../../source/slang/ir-passes/slang-ir-thread-switch-on-constant-phi.cpp) | (always) | Line 2068, immediately after the SCCP / `simplifyIR` choice above. |
| 52a | `checkTargetDefinedConstantIntOps` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 2087. Diagnoses integer operations whose result is target-defined and that SCCP left unfolded (for example an oversized shift count on a target that rejects it). It runs before target legalization in every optimization mode. |
| 52b | `checkUnevaluableConstExprInsts` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 2092; **E40012**. A constant expression with a target-defined value, such as an array size `N << S` with `S = 32`, can never be evaluated. `linkAndOptimizeIR` returns `SLANG_FAIL` when it reports, because later passes such as `lowerBufferElementTypeToStorageType` need the values. |
| 53 | `validateBarrierFlagsForHLSL` | [slang-ir-hlsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-hlsl-legalize.cpp) | `(target == HLSL \|\| isD3DTarget) && reqSet.barrierFlagValidation` (lines 2096-2097) | **HLSL/D3D only.** Diagnostic-only; `linkAndOptimizeIR` returns `SLANG_FAIL` at line 2101 if it reported an error. |
| - | *(skip)* `lowerAppendConsumeStructuredBuffers` | [slang-ir-lower-append-consume-structured-buffer.cpp](../../../../source/slang/ir-passes/slang-ir-lower-append-consume-structured-buffer.cpp) | `target != HLSL && reqSet.appendConsumeStructuredBuffer` (line 2117) is false for HLSL. | HLSL has native types. The `reqSet` conjunct only spares other targets a module walk. |
| 54 | `lowerCombinedTextureSamplers` | [slang-ir-lower-combined-texture-sampler.cpp](../../../../source/slang/ir-passes/slang-ir-lower-combined-texture-sampler.cpp) | `reqSet.combinedTextureSamplers` (HLSL arm at lines 2122-2134) | |
| 55 | `addUserTypeHintDecorations` | [slang-ir-user-type-hint.cpp](../../../../source/slang/ir-passes/slang-ir-user-type-hint.cpp) | `getBoolOption(VulkanEmitReflection)` (line 2138) | Rare for HLSL; only when Vulkan-style reflection is requested. |
| 56 | `legalizeEmptyArray` | [slang-ir-legalize-empty-array.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-empty-array.cpp) | (always) | Line 2144. |
| 57 | `legalizeVectorTypes` | [slang-ir-legalize-vector-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-vector-types.cpp) | (always) | Line 2146. |
| 58 | `inlineGlobalConstantsForLegalization` | [slang-ir-legalize-global-values.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-global-values.cpp) | `shouldLegalizeExistentialAndResourceTypes \|\| !targetCanEmitGlobalInitializer` (default `true` for the first operand; lines 2148-2151) | Takes `target` as an argument. `canTargetEmitGlobalInitializers` is false only for CUDA and for CPU kernel targets, so on HLSL the first operand decides. |
| 59 | `legalizeRayTracingPayloads` | [slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp) | `shouldLegalizeExistentialAndResourceTypes` (line 2155) | Line 2162. Returns immediately unless the target is D3D or Khronos (line 887), so for HLSL it always does work. Replaces the former `legalizeEmptyRayPayloadsForHLSL`, `legalizeNonStructParameterToStructForHLSL` and `legalizeRayPayloadAccessQualifiersForHLSL` rows. |
| 60 | `legalizeExistentialTypeLayout` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `reqSet.existentialTypeLayout` (line 2207) | Runs after row 59, which gives empty payloads and non-struct D3D payloads their physical storage before type legalization can erase the logical empty values. |
| 61 | `validateStructuredBufferResourceTypes` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | Direct call at line 2214, not `SLANG_PASS`. |
| 62 | `legalizeResourceTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | (always) | Line 2228. |
| 63 | `translateGlobalVaryingVar` | [slang-ir-translate-global-varying-var.cpp](../../../../source/slang/ir-passes/slang-ir-translate-global-varying-var.cpp) | `reqSet.globalVaryingVar` (line 2251) | Moved here from Phase C. Runs after resource-type legalization, before `fixEntryPointCallsites`. |
| 64 | `fixEntryPointCallsites` | [slang-ir-fix-entrypoint-callsite.cpp](../../../../source/slang/ir-passes/slang-ir-fix-entrypoint-callsite.cpp) | (always) | Line 2258. Moved here from Phase C. Separates entry-point launch bodies from ordinary callees before initializers are injected. |
| 65 | `moveGlobalVarInitializationToEntryPoints` | [slang-ir-explicit-global-init.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-global-init.cpp) | (always) | Line 2264. Now unconditional; it owns the per-target policy. For HLSL (`isInitializerRequiredByTarget`, lines 99-130 of that file) its policy keeps initializers except for global array-typed and `CoopVector`-typed variables; separately, resource globals selected for per-invocation replacement are always extracted, and `ActualGlobal` storage is never (`shouldExtractInitializer`, lines 133-149). |
| 66 | `legalizeResourceGlobalVars` | [slang-ir-legalize-resource-globals.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-resource-globals.cpp) | (always) | Line 2272. Replaces the storage of selected mutable file- or namespace-scope `static` resource globals (marked by `IRFileOrNamespaceScopeMutableVarDecoration`) with entry-point locals and generated parameters. |
| 67 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `minimalOptimization` (the `if` arm at line 2305) | `deadCodeEliminationOptions`. |
| 68 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` (the `else` arm at line 2308) | `fastIRSimplificationOptions`. Mutually exclusive with the row above. |
| 69 | `lowerUntypedResourceHandleToUInt` | [slang-ir-lower-dynamic-resource-heap.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-resource-heap.cpp) | `reqSet.untypedResourceHandle` (line 2316) | Guarantees no untyped `ResourceDescriptorHeap[i]` / `SamplerDescriptorHeap[j]` handle survives to emit: lowers any that peephole did not already collapse to its underlying `uint` index. |
| 70 | `lowerDynamicResourceHeap` | [slang-ir-lower-dynamic-resource-heap.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-resource-heap.cpp) | `reqSet.dynamicResourceHeap` (line 2319) | |
| 71 | `specializeResourceUsage` | [slang-ir-specialize-resources.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-resources.cpp) | (always) | Line 2331. |
| 72 | `specializeFuncsForBufferLoadArgs` | [slang-ir-specialize-buffer-load-arg.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-buffer-load-arg.cpp) | (always) | Line 2338. |
| 73 | `deferBufferLoad` | [slang-ir-defer-buffer-load.cpp](../../../../source/slang/ir-passes/slang-ir-defer-buffer-load.cpp) | (always) | Line 2341. |
| 74 | `specializeArrayParameters` | [slang-ir-specialize-arrays.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-arrays.cpp) | (always) | Line 2345. |
| 75 | `checkStaticAssert` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Direct call (not `SLANG_PASS`) at line 2351; defined at line 735. Processes `static_assert` after specialization. |
| 76 | `wrapStructuredBuffersOfMatrices` | [slang-ir-wrap-structured-buffers.cpp](../../../../source/slang/ir-passes/slang-ir-wrap-structured-buffers.cpp) | `case HLSL` (lines 2353-2355; pass call at line 2364) | **HLSL-only.** Wraps structured buffers whose element type is a matrix so that the `#pragma pack_matrix` directive applies. |

Filtered out for HLSL in this phase: the CUDA-derivative-wrapper
arm; PyTorch / CUDA passes; CPP/HostCPP arms
(`lowerComInterfaces`, `generateDllImportFuncs`,
`generateDllExportFuncs`); `expandAutodiffParameterContexts`
(CUDA and Metal only, line 1986); `materializeTempScopes` and
`removeUnobservableKeepAliveMarkers` (lines 1979-1980, only for host
C++ class instances); the HostVM early return at line 1997, which
returns before the target-dependent passes below; `legalizeOptiXReportIntersectionsForCUDA` (CUDA only, line
2070); the Metal-only `legalizeEmptyTypes` arm at
line 2233 and the CPU/CUDA `legalizeEmptyTypes` at line 2246 — HLSL
takes the `shouldLegalizeExistentialAndResourceTypes` branch, so it
reaches `legalizeEmptyTypes` only later, in Phase C; the Metal-only
`lowerBufferElementTypeToStorageType (MetalParameterBlock)`
invocation at line 2175; the Metal-only
`wrapCBufferElementsForMetal` (line 2372); CPU-LLVM
`lowerBufferElementTypeToStorageType (LLVM)` at line 2291.

## Phase C: HLSL legalization, lowering, phi elimination

Spans roughly lines 2378-3190 of `slang-emit.cpp`, from the
byte-address-buffer legalization block to `checkUnsupportedInst`.
HLSL has no single legalization driver; the target-specific work
consists of several individual passes spread through this phase.
HLSL is in the `default` arm of the per-target legalization switch
at line 2566, so neither `legalizeEntryPointsForGLSL` nor
`legalizeIRForMetal` nor `legalizeIRForWGSL` runs; HLSL relies on
DXC to interpret the emitted source. The most notable
HLSL-specific gates are `legalizeUniformBufferLoad` (line 2805,
HLSL is in the `isKhronosTarget || target == HLSL` arm) and the
optional `useBitCastFromUInt = true` for fxc-era profiles
(`ProfileVersion::DX_5_0` and earlier).

```mermaid
flowchart TD
  babbGate{reqSet.byteAddressBuffer}
  lBABOps_hlsl["legalizeByteAddressBufferOps<br/>(HLSL default options;<br/>useBitCastFromUInt=true for DX <= 5.0)"]
  vAO[validateAtomicOperations]
  rvirGate{reqSet.resolveVaryingInputRef}
  rvir[resolveVaryingInputRef]
  fNRI[floatNonUniformResourceIndex]
  lLAO[legalizeLogicalAndOr]
  sLOI[stripLegalizationOnlyInstructions]
  vVAM[validateVectorsAndMatrices]
  dce7[eliminateDeadCode]
  pLRC[processLateRequireCapabilityInsts]
  cUV[cleanUpVoidType]
  bqGate{reqSet.bindingQuery}
  lBQ[lowerBindingQueries]
  meshGate{reqSet.meshOutput}
  lMO[legalizeMeshOutputTypes]
  bcGate{reqSet.bitcast}
  lBC[lowerBitCast]
  lUBL[legalizeUniformBufferLoad]
  optYGate{VulkanInvertY}
  iY[invertYOfPositionOutput]
  optWGate{VulkanUseDxPositionW}
  rcpW[rcpWOfPositionInput]
  lBETST_def["lowerBufferElementTypeToStorageType<br/>(Default policy)"]
  lMT[legalizeMatrixTypes]
  lART[legalizeArrayReturnType]
  pFI2[performForceInlining]
  eMB[eliminateMultiLevelBreak]
  s2d[simplifyIR with removeTrivialSingleIterationLoops]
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
  dhGate{"target != PyTorch &&<br/>targetCaps imply descriptor_handle"}
  eLayout["getOrCreateLayout"]
  cM["collectMetadata(targetProgram, *metadata)"]
  cURL[checkUnsupportedResourceLocals]
  gsGate{isD3DTarget}
  vGSP[validateGroupSharedParamsForHLSL]
  cUI[checkUnsupportedInst]

  babbGate -->|true| lBABOps_hlsl --> vAO
  babbGate -->|false| vAO
  vAO --> rvirGate
  rvirGate -->|true| rvir --> fNRI
  rvirGate -->|false| fNRI
  fNRI --> lLAO --> sLOI --> vVAM --> dce7 --> pLRC --> cUV --> bqGate
  bqGate -->|true| lBQ --> meshGate
  bqGate -->|false| meshGate
  meshGate -->|true| lMO --> bcGate
  meshGate -->|false| bcGate
  bcGate -->|true| lBC --> lUBL
  bcGate -->|false| lUBL
  lUBL --> optYGate
  optYGate -->|true| iY --> optWGate
  optYGate -->|false| optWGate
  optWGate -->|true| rcpW --> lBETST_def
  optWGate -->|false| lBETST_def
  lBETST_def --> lMT --> lART --> pFI2 --> eMB --> s2d --> lET2 --> cUV2 --> livenessStartGate
  livenessStartGate -->|true| lStart --> ePhi
  livenessStartGate -->|false| ePhi
  ePhi --> livenessEndGate
  livenessEndGate -->|true| lEnd --> sNSIR
  livenessEndGate -->|false| sNSIR
  sNSIR --> aVSC --> cCM --> uNEI --> dhGate
  dhGate -->|true| eLayout --> cM
  dhGate -->|false| cM
  cM --> cURL --> gsGate
  gsGate -->|true| vGSP --> cUI
  gsGate -->|false| cUI
```

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `legalizeByteAddressBufferOps` | [slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp) | `reqSet.byteAddressBuffer` (line 2378) | Pass call at line 2495. HLSL options: defaults except `useBitCastFromUInt = true` if `profile.getFamily() == DX && profile.getVersion() <= DX_5_0` (fxc/early DXC), set in the `case CodeGenTarget::HLSL` arm of the second options switch at lines 2468-2489. The flag is set by any `IRByteAddressBufferTypeBase` type or `kIROp_ByteAddressBufferLoad` / `Store` (lines 472 and 603). |
| 2 | `validateAtomicOperations` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | `target != SPIRV && target != SPIRVAssembly` (line 2516) | Called with `skipFuncParamValidation = true`. |
| 3 | `resolveVaryingInputRef` | [slang-ir-resolve-varying-input-ref.cpp](../../../../source/slang/ir-passes/slang-ir-resolve-varying-input-ref.cpp) | `reqSet.resolveVaryingInputRef` (line 2556) | |
| 4 | `floatNonUniformResourceIndex` | [slang-ir-float-non-uniform-resource-index.cpp](../../../../source/slang/ir-passes/slang-ir-float-non-uniform-resource-index.cpp) | `!isSPIRV(target)` (line 2634) | `NonUniformResourceIndexFloatMode::Textual` for the `NonUniformResourceIndex(...)` HLSL intrinsic: the marker is kept as a call in the emitted text rather than lowered away, so a user-written `textures[NonUniformResourceIndex(idx)].Sample(samp, uv)` reaches DXC with the wrapper intact. No stage restricts the idiom; `NonUniformResourceIndex` is declared in [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) (lines 15352-15354) and the gate is only `!isSPIRV(target)`. |
| 5 | `legalizeLogicalAndOr` | [slang-ir-legalize-binary-operator.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-binary-operator.cpp) | `isD3DTarget \|\| isKhronosTarget \|\| isWGPUTarget \|\| isMetalTarget` (lines 2639-2641; HLSL qualifies as `isD3DTarget`) | DXC short-circuit-evaluates `&&` and `\|\|` on scalars only. |
| 6 | `stripLegalizationOnlyInstructions` | [slang-ir-strip-legalization-insts.cpp](../../../../source/slang/ir-passes/slang-ir-strip-legalization-insts.cpp) | (always) | Line 2721. |
| 7 | `validateVectorsAndMatrices` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | Line 2750. |
| 8 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | Line 2760. |
| 9 | `processLateRequireCapabilityInsts` | [slang-ir-late-require-capability.cpp](../../../../source/slang/ir-passes/slang-ir-late-require-capability.cpp) | `reqSet.lateRequireCapability` (line 2771) | Flag set by `kIROp_LateRequireCapability` (line 691); previously unconditional. |
| 10 | `cleanUpVoidType` | [slang-ir-cleanup-void.cpp](../../../../source/slang/ir-passes/slang-ir-cleanup-void.cpp) | (always) | Line 2774. |
| 11 | `lowerBindingQueries` | [slang-ir-lower-binding-query.cpp](../../../../source/slang/ir-passes/slang-ir-lower-binding-query.cpp) | `reqSet.bindingQuery` (line 2788) | |
| 12 | `legalizeMeshOutputTypes` | [slang-ir-legalize-mesh-outputs.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-mesh-outputs.cpp) | `reqSet.meshOutput` (line 2796) | |
| 13 | `lowerBitCast` | [slang-ir-lower-bit-cast.cpp](../../../../source/slang/ir-passes/slang-ir-lower-bit-cast.cpp) | `reqSet.bitcast` (line 2802) | |
| 14 | `legalizeUniformBufferLoad` | [slang-ir-legalize-uniform-buffer-load.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-uniform-buffer-load.cpp) | `isKhronosTarget \|\| target == HLSL` (line 2805) | Call at line 2807. |
| 15 | `invertYOfPositionOutput` | [slang-ir-vk-invert-y.cpp](../../../../source/slang/ir-passes/slang-ir-vk-invert-y.cpp) | `(isKhronosTarget \|\| HLSL) && VulkanInvertY` (lines 2805, 2808) | Rare for HLSL; for cross-API porting workflows. |
| 16 | `rcpWOfPositionInput` | [slang-ir-vk-invert-y.cpp](../../../../source/slang/ir-passes/slang-ir-vk-invert-y.cpp) | `(isKhronosTarget \|\| HLSL) && VulkanUseDxPositionW` (lines 2805, 2810) | |
| 17 | `lowerBufferElementTypeToStorageType` | [slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp) | (always) | Line 2827; `loweringPolicyKind = Default` — HLSL falls through the WGPU / Khronos / Metal chain at lines 2815-2825 to the `else`. |
| 18 | `legalizeMatrixTypes` | [slang-ir-legalize-matrix-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-matrix-types.cpp) | (always) | Line 2853; moved here from Phase B so that it runs after row 17, which needs the matrix-major-ness information the pass discards. A no-op for HLSL, which is not a matrix-legalizing target (lines 22-40 and 757-758 of that file). |
| 19 | `legalizeArrayReturnType` | [slang-ir-legalize-array-return-type.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-array-return-type.cpp) | `!isMetalTarget && !isSPIRV` (line 2870; true for HLSL) | DXC disallows array return values. |
| 20 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | (always) | Line 2911. |
| 21 | `eliminateMultiLevelBreak` | [slang-ir-eliminate-multilevel-break.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-multilevel-break.cpp) | (always) | Line 2919. |
| 22 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` (line 2921) | With `removeTrivialSingleIterationLoops = true`. |
| 23 | `legalizeEmptyTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | (always) | Line 2944. This is HLSL's only `legalizeEmptyTypes` invocation; the two earlier calls in Phase B are Metal-only and CPU/CUDA-only. |
| 24 | `cleanUpVoidType` | [slang-ir-cleanup-void.cpp](../../../../source/slang/ir-passes/slang-ir-cleanup-void.cpp) | (always) | Line 2950, second invocation. |
| 25 | `LivenessUtil::addVariableRangeStarts` | [slang-ir-liveness.cpp](../../../../source/slang/ir-passes/slang-ir-liveness.cpp) | `codeGenContext->shouldTrackLiveness()` (line 2977) | Call at line 2990. Inserts `IRLiveRangeStart` markers immediately before `eliminatePhis` so the explicit temporaries it introduces inherit live-range start positions. |
| 26 | `eliminatePhis` | [slang-ir-eliminate-phis.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-phis.cpp) | (always) | Line 3021. **Default options** (`preserveScalarAndCompositePhis = false`, `useRegisterAllocation = true`): every block parameter becomes a temporary. The override at lines 2995-3020 sets `preserveScalarAndCompositePhis = true` and applies only when `isKhronosTarget && emitSpirvDirectly`, so HLSL never sees it. |
| 27 | `LivenessUtil::addRangeEnds` | [slang-ir-liveness.cpp](../../../../source/slang/ir-passes/slang-ir-liveness.cpp) | `codeGenContext->shouldTrackLiveness()` | Call at line 3027. Inserts `IRLiveRangeEnd` markers after phi elimination, paired with the range-start markers added in row 25. |
| 28 | `simplifyNonSSAIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | Line 3066. |
| 29 | `applyVariableScopeCorrection` | [slang-ir-variable-scope-correction.cpp](../../../../source/slang/ir-passes/slang-ir-variable-scope-correction.cpp) | `target != SPIRV && target != SPIRVAssembly` (line 3141) | Line 3149. |
| 30 | `collectCooperativeMetadata` | [slang-ir-metadata.cpp](../../../../source/slang/ir-passes/slang-ir-metadata.cpp) | `targetCaps` implies `cooperative_matrix` or `cooperative_vector` (call at line 3163) | HLSL exposes cooperative matrices via DXR / DXC extensions. |
| 31 | `unexportNonEmbeddableIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `EmbedDownstreamIR` (line 3167) | |
| 32 | `getOrCreateLayout` | [slang-target-program.h](../../../../source/slang/slang-target-program.h) (defined in [slang-parameter-binding.cpp](../../../../source/slang/layout-and-binding/slang-parameter-binding.cpp)) | `target != PyTorchCppBinding && targetCaps` imply `descriptor_handle` (call at line 3178) | Ensures the program layout exists before `collectMetadata` reads it; fires for HLSL when the target capabilities imply `descriptor_handle`. Returns `SLANG_FAIL` if layout creation fails. |
| 33 | `collectMetadata` | [slang-ir-metadata.cpp](../../../../source/slang/ir-passes/slang-ir-metadata.cpp) | (always) | Line 3182. Takes `targetProgram` as its first argument, so it can consult the program layout when emitting descriptor-handle metadata. |
| 34 | `checkUnsupportedResourceLocals` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 3186. |
| 34a | `validateGroupSharedParamsForHLSL` | [slang-ir-hlsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-hlsl-legalize.cpp) | `isD3DTarget(targetRequest)` (line 3187) | Line 3188; **E30708**. See [the notable-pass section](#validategroupsharedparamsforhlsl). |
| 35 | `checkUnsupportedInst` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | `!shouldPerformMinimumOptimizations()` (line 3189) | Last pass in `linkAndOptimizeIR`. |

Filtered out for HLSL in this phase: `synthesizeActiveMask` (CUDA
only); `resolveTextureFormat` (GLSL / SPIR-V / WGSL only);
`legalizeEntryPointsForGLSL` (GLSL/SPIR-V only);
`legalizeIRForMetal` (Metal only);
`legalizeEntryPointVaryingParamsForCPU` (CPU only);
`legalizeEntryPointVaryingParamsForCUDA` (CUDA only);
`legalizeIRForWGSL` (WGSL only);
`legalizeDynamicResourcesForGLSL` (Khronos only);
`legalizeImageSubscript` (Metal/GLSL/SPIR-V only; Metal then runs
`insertMetalTextureFences`);
`legalizeConstantBufferLoadForGLSL` and
`legalizeDispatchMeshPayloadForGLSL` (GLSL/SPIR-V only);
`legalizeBoolSwitchForTargetsRequiringIntSwitch`
([slang-ir-glsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-glsl-legalize.cpp),
called at line 2587 for GLSL/SPIR-V and line 2625 for WGSL) — those
targets require an integer `switch` selector, whereas HLSL accepts a
`switch` on a `bool` directly, so no rewrite is needed;
the Metal-only late block at lines 3097-3132, which re-runs
`lowerBufferElementTypeToStorageType` (`MetalPointerLowering`),
`performForceInlining`, a **second** `eliminatePhis`, and a second
`simplifyNonSSAIR` — HLSL runs each of `eliminatePhis` and
`simplifyNonSSAIR` exactly once;
`introduceExplicitGlobalContext` (SPIR-V experimental and
CPU/Metal/CUDA fallthrough);
`transformByValueParamsToBorrows` (SPIR-V / CPU / CUDA / Metal only);
`undoParameterCopy` (CPU/CUDA/Metal only);
`removeRawDefaultConstructors` (SPIR-V direct emit / CPU LLVM);
`performGLSLResourceReturnFunctionInlining` (Khronos only);
`specializeAddressSpace`, `specializeAddressSpaceForMetal`,
`specializeAddressSpaceForWGSL` (their respective targets);
`specializeFuncsForBufferLoadArgs` second invocation (SPIR-V
direct emit only); `lowerImmutableOrAlignedBufferLoadForCUDA` (CUDA only);
`performIntrinsicFunctionInlining` and `eliminateUndefinedOpaqueHandles`
(SPIR-V direct emit only); `constructSSA` (Khronos direct emit in
minimal-optimization mode only); the ownership passes
`insertExplicitOwnership`, `foldRetainRelease` and `expandAggregateOps`
(host C++ class instances only);
`legalizeModesOfNonCopyableOpaqueTypedParamsForGLSL` (via-GLSL
only); `applyGLSLLiveness` (Khronos only);
`replaceLocationIntrinsicsWithRaytracingObject` (SPIR-V only).

## Phase D: HLSL emit and downstream tools

Phase D begins immediately after `linkAndOptimizeIR` returns to
`emitEntryPointsSourceFromIR` (line 3197). The `HLSLSourceEmitter`
(constructed at line 3287 of `slang-emit.cpp`) walks the IR and
produces HLSL text. The downstream chain depends on which
`CodeGenTarget` was requested:

- `CodeGenTarget::HLSL` — stop at the text artifact.
- `CodeGenTarget::DXIL` — DXC compiles the HLSL into DXIL (SM 6.0+).
- `CodeGenTarget::DXBytecode` — fxc compiles it into D3D bytecode
  (SM 5.x and earlier).
- `CodeGenTarget::DXILAssembly` / `CodeGenTarget::DXBytecodeAssembly`
  — `CodeGenContext::_emitEntryPoints` (line 1155 of
  [slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp))
  first recurses on the binary intermediate returned by
  `_getIntermediateTarget` (line 1118: `DXILAssembly` maps to
  `DXIL`, `DXBytecodeAssembly` to `DXBytecode`), then hands that
  binary to `ArtifactOutputUtil::dissassembleWithDownstream`
  (line 1178).

```mermaid
flowchart TD
  disp{"_emitEntryPoints dispatch"}
  asmRec["recurse: _emitEntryPoints on the binary intermediate<br/>(_getIntermediateTarget)"]
  downstream["emitWithDownstreamForEntryPoints"]
  ent[emitEntryPointsSourceFromIR]
  newEmit[new HLSLSourceEmitter]
  linkOpt2["linkAndOptimizeIR (Phases A-C)"]
  simpForEmit[simplifyForEmit]
  emitModule[sourceEmitter->emitModule]
  artifact["createArtifactForCompileTarget"]
  dxc["(downstream) DXC compiler"]
  fxc["(downstream) fxc compiler"]
  binOut[binary artifact]
  disasm["(downstream) dissassembleWithDownstream"]
  done[final artifact]

  disp -->|HLSL| ent
  disp -->|"DXIL or DXBytecode"| downstream
  disp -->|"DXILAssembly or DXBytecodeAssembly"| asmRec --> disp
  ent --> newEmit --> linkOpt2 --> simpForEmit --> emitModule --> artifact
  artifact -->|"returned as HLSL target"| done
  artifact -->|"source for downstream"| downstream
  downstream -->|DXIL| dxc --> binOut
  downstream -->|DXBytecode| fxc --> binOut
  binOut -->|binary target requested| done
  binOut -->|assembly target requested| disasm --> done
```

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `emitEntryPointsSourceFromIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (entry point) | Line 3197. |
| 2 | `new HLSLSourceEmitter` | [slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp) | `case SourceLanguage::HLSL` (line 3284) | Constructed at line 3287. |
| 3 | `sourceEmitter->init` | [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) | (always) | Line 3321. |
| 4 | `linkAndOptimizeIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Line 3343. Runs Phases A-C. |
| 5 | `simplifyForEmit` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | Line 3348. |
| 6 | `sourceEmitter->emitModule` | [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) (+ HLSL overrides in `slang-emit-hlsl.cpp`) | (always) | Line 3357. Walks IR and writes HLSL text; the named-constant spellings it writes come from `slang-emit-hlsl-prelude.cpp`. |
| 7 | `createArtifactForCompileTarget` | [slang-artifact-util.cpp](../../../../source/compiler-core/slang-artifact-util.cpp) | (always) | Defined at line 45; called at line 3428 of `emitEntryPointsSourceFromIR`; wraps the HLSL text as an `IArtifact`. (`createArtifactFromIR` is the SPIR-V-direct helper and is not on the HLSL path.) |
| 8 | `_emitEntryPoints` (intermediate recursion) | [slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp) | `target == DXILAssembly \|\| target == DXBytecodeAssembly` | Lines 1212-1225: runs first, as the outer call, re-entering `_emitEntryPoints` on the binary intermediate (`DXIL` / `DXBytecode`). |
| 9 | `compile` (DXC) | (downstream) | `target == DXIL` (line 1232) | Reached via `emitWithDownstreamForEntryPoints` (dispatched at line 1237), which first generates HLSL through a nested context (rows 1-7, line 525) after `_getDefaultSourceForTarget` maps the target to `CodeGenTarget::HLSL`. `findDownstreamCompiler` (line 364) loads the compiler and `compileSourceWithDownstream` (line 542) runs it. DXC is the default for SM 6.0+; output is DXIL bytecode. |
| 10 | `compile` (fxc) | (downstream) | `target == DXBytecode` (line 1233) | Reached via `emitWithDownstreamForEntryPoints`. Legacy path; fxc compiles HLSL into D3D bytecode for SM 5.x. |
| 11 | `dissassembleWithDownstream` | (downstream) | `target == DXILAssembly \|\| target == DXBytecodeAssembly` | Line 1178 of `slang-code-gen.cpp`: disassembles the binary produced by row 8 into the requested assembly text. |
| 12 | `validateEmittedSourceWithDownstream` | [slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp) | `getBoolOption(ValidateWithDownstreamCompiler)` (`-validate-with-downstream-compiler`; line 1437, called for the `CodeGenTarget::HLSL` text target) | Defined at line 1277. Compiles the HLSL text just emitted (the IR passes do not run again) and discards the binary. DX profiles below 6.0 use `DXBytecode` (fxc), everything else `DXIL` (DXC). It reuses `findDownstreamCompiler` and `compileSourceWithDownstream`. Downstream errors fail the compile. |

No spirv-link, spirv-val or spirv-opt applies to HLSL. Without
`-validate-with-downstream-compiler`, a request for HLSL text never
runs DXC or fxc.
Slang still validates and optimizes its own IR before emitting text
— `validateVectorsAndMatrices` and `eliminateDeadCode` at lines
2750-2760 of `slang-emit.cpp`, and `checkUnsupportedResourceLocals`,
`validateGroupSharedParamsForHLSL` and `checkUnsupportedInst` at lines 3186-3190 — but validation and optimization *of the emitted HLSL* is
delegated to DXC or fxc.

### Shape of the emitted file

The module text produced by `emitModule` is not the whole artifact.
`emitEntryPointsSourceFromIR` stitches the file together in a fixed
order at lines 3391-3421 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp): front
matter, then the language prelude, then `emitPreModule`, then the
module code. So every HLSL artifact opens with whatever
`HLSLSourceEmitter::emitFrontMatterImpl`
([slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp)
line 2581) wrote:

- A `#pragma pack_matrix(...)` directive, always, whose argument
  follows `CompilerOptionSet::getMatrixLayoutMode()` (lines
  2635-2644). Under `slangc` that resolves to `column_major`.
- Immediately *before* the pragma, and only when emit found an
  `IRRequiresNVAPIDecoration` on some instruction,
  `#define SLANG_HLSL_ENABLE_NVAPI 1` and
  `#define NV_HITOBJECT_USE_MACRO_API 1` (lines 2583-2594), plus
  `#define NV_SHADER_EXTN_SLOT` / `NV_SHADER_EXTN_REGISTER_SPACE`
  when an `IRNVAPISlotDecoration` supplies them.

Neither NVAPI decoration comes from an attribute. The slot and space
are read from the **preprocessor macros of the same names**: after
preprocessing, `findMacroValue` looks up `NV_SHADER_EXTN_SLOT` and
`NV_SHADER_EXTN_REGISTER_SPACE` (default `space0`) and attaches an
`NVAPISlotModifier` to the `ModuleDecl`
([slang-compile-request.h](../../../../source/slang/slang-compile-request.h)
lines 315-366), which lowering turns into `IRNVAPISlotDecoration`
([slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp)
lines 16316-16318). The user surface is therefore
`#define NV_SHADER_EXTN_SLOT u3` in the shader or an equivalent
`-D`. `IRNVAPIMagicDecoration` has no spelling: the checker attaches
`NVAPIMagicModifier` only to a module-scope variable named
`g_NvidiaExt`
([slang-check-decl.cpp](../../../../source/slang/semantic-checking/slang-check-decl.cpp)
lines 3264-3266), which is how a user-supplied NVAPI header's own
declaration is recognised so the prelude's version can replace it.

The HLSL prelude that follows guards its `#include "nvHLSLExtns.h"`
behind `#ifdef SLANG_HLSL_ENABLE_NVAPI`, so the include is present
in every artifact but inert unless the front matter defined the
macro. `emitGlobalInstImpl` (line 2647) mirrors that: a global
carrying `IRNVAPIMagicDecoration` is wrapped in
`#ifndef SLANG_HLSL_ENABLE_NVAPI` so the prelude's NVAPI
declarations win when the header is live.

Numeric literals carry their type in the spelling
(`HLSLSourceEmitter::emitSimpleValueImpl`,
[slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp)
lines 1759-1850). A non-zero `int` constant gets an `L` suffix, zero
stays `int(0)` because dxc types `0L` as `uint`, and the minimum is
`(-2147483647L - 1L)`. A float constant gets `h`, `f` or `L` for half,
float and double, and a NaN or infinity is a division by zero in
literals of its type, such as `(1.0f / 0.0f)`.

Within the module text, resource types keep their HLSL native
spellings rather than being renamed.
`HLSLSourceEmitter::_emitHLSLTextureType` (line 320) composes the
name from an access prefix (`RW`, `RasterizerOrdered`, `Append`,
`Consume`, `Feedback`), a base shape (`Texture1D`, `Texture2D`,
`Texture3D`, `TextureCube`, `Buffer`), then `MS`, then `Array`, then
`<ElementType>` with the sample count appended when it is non-zero —
so `Texture2DArray`, `TextureCubeArray`, `Texture2DMS<T, N>` and
`RWTexture1D/2D/3D` all fall out of one composition rather than a
per-variant table. Samplers emit as `SamplerState` /
`SamplerComparisonState` (lines 1985-1997). Each binds through
`_emitHLSLRegisterSemantic` (line 83), which maps
`LayoutResourceKind` to the register class letter: `ConstantBuffer`
to `b`, `ShaderResource` to `t`, `UnorderedAccess` to `u`,
`SamplerState` to `s` (lines 183-200). An unhandled kind is a
diagnosed internal error, not a silent fallback. Intrinsic method
spellings are not rewritten at emit
either; `Sample`, `SampleLevel`, `SampleGrad`, `Load`, the `Gather*`
family, `SampleCmp` and `SampleCmpLevelZero` are carried through as
the `__intrinsic_asm` strings attached to their declarations in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) — line
1713 for the first `.Sample` arm, line 5082 for the spliced
`.Gather$(compareFunc)$(componentFunc)` family.

### Emitting HLSL named constants rather than integers

DXC resolves HLSL named constants (attribute strings, barrier flag
identifiers, work-graph record type names) at parse time, so the
number behind a name is DXC's internal detail. The HLSL backend
therefore never bakes an integer where the HLSL spelling is a name:
the IR carries the name (an `IRStringLit` or an intrinsic-backed
operation) and the emitter rebuilds the spelling. Three instances:

- **Entry-point attributes.** `emitEntryPointAttributesImpl`
  ([slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp)
  line 428) writes `[shader("<stageName>")]` for DX profiles at
  shader model 6.1 or newer, and always for the `node` stage
  (line 437). For a node entry point it copies the string operand
  of `IRNodeLaunchDecoration` verbatim (lines 585-591), so the
  output reads `[NodeLaunch("broadcasting")]`, never
  `[NodeLaunch(0)]`.
- **Work-graph record types.** `emitWorkGraphRecordType`
  ([slang-emit-hlsl-prelude.cpp](../../../../source/slang/emission/slang-emit-hlsl-prelude.cpp)
  line 539) emits the type name plus an optional `<ElementType>`.
  The opcode-to-name table is `getWorkGraphRecordTypeName`
  (line 509) and covers ten record type opcodes; an opcode outside
  it is `SLANG_UNEXPECTED`. The dispatch is the record-type arm of
  `emitSimpleTypeImpl` (slang-emit-hlsl.cpp lines 1922-1934).
- **Barrier flag sets.** `tryEmitInstExprImpl` (slang-emit-hlsl.cpp
  line 1133) handles `kIROp_GetEnumBarrierMemoryTypeFlags` and
  `kIROp_GetEnumBarrierSemanticFlags` (lines 1176-1195). It reads
  the constant with `getBarrierFlagValueInst` and calls
  `emitNamedMemoryTypeFlagSet` / `emitNamedSemanticFlagSet`
  ([slang-emit-hlsl-prelude.cpp](../../../../source/slang/emission/slang-emit-hlsl-prelude.cpp)
  lines 553 and 586). These write the all-bits shorthand
  (`ALL_MEMORY`, `REORDER`) on an exact match, otherwise a
  `|`-joined list of per-bit names from
  `getBarrierMemoryTypeFlagName` (line 432), always in
  parentheses:

  ```
  Barrier((ALL_MEMORY), (REORDER));
  Barrier((UAV_MEMORY | NODE_INPUT_MEMORY), (GROUP_SYNC | DEVICE_SCOPE));
  ```

  The helpers `SLANG_RELEASE_ASSERT` that the flag set is valid,
  which is why `validateBarrierFlagsForHLSL` (Phase B row 53) runs
  first and reports an unspellable flag set as a user error. The
  shared helpers `getBarrierFlagValueInst` and
  `isValidBarrierMemoryTypeFlags` live in
  [slang-ir-util-hlsl.cpp](../../../../source/slang/ir-passes/slang-ir-util-hlsl.cpp).

The `node` capability atom and `Node` profile stage are described in
[../cross-cutting/targets.md](../cross-cutting/targets.md).

## Conditional gates

### `requiredLoweringPassSet.*` flags

`RequiredLoweringPassSet` declares 42 flags
([slang-code-gen.h](../../../../source/slang/slang-code-gen.h) lines
52-102). The table below lists the ones that gate a pass on the HLSL
path, in roughly pipeline order, with the IR construct whose
presence sets the flag during `calcRequiredLoweringPassSet`. Rows
marked "newly gated" ran unconditionally in older versions.

| Gate | Set by | Passes it controls |
| --- | --- | --- |
| `debugInfo` | the thirteen `kIROp_Debug*` opcodes (`DebugValue`, `DebugDeclare`, `DebugVar`, `DebugLine`, `DebugLocationDecoration`, `DebugSource`, `DebugInlinedAt`, `DebugScope`, `DebugNoScope`, `DebugFunction`, `DebugLexicalBlock`, `DebugBuildIdentifier`, `DebugCompilationUnit`) | `stripDebugInfo` (Phase A) with `DebugInfoLevel::None`. |
| `assumeAddress` | `kIROp_AssumeAddress` | `validateAndRemoveAssumeAddress` (Phase A). |
| `glslSSBO` | `kIROp_GLSLShaderStorageBufferType` | `lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` (Phase A) — fires for HLSL. |
| `bindExistential` | `kIROp_BindExistentialSlotsDecoration` | `bindExistentialSlots`. |
| `coverageTracing` | `kIROp_IncrementCoverageCounter`, `kIROp_IncrementFunctionCoverageCounter`, `kIROp_IncrementBranchCoverageCounter` | `instrumentCoverage` and `finalizeCoverageInstrumentationMetadata` (Phase A). |
| `lValueCast` | `kIROp_InOutImplicitCast`, `kIROp_OutImplicitCast` | `lowerLValueCast` — **newly gated**; previously unconditional. |
| `generateOrMapComposite` | `kIROp_GenerateComposite`, `kIROp_MapComposite` | `lowerGenerateAndMapComposite` (Phase A). Produced only by the front end. |
| `unresolvedMatrixLayout` | a `kIROp_MatrixType` whose layout operand is not a literal, or is the `Unknown` layout mode | `specializeMatrixLayout` (Phase A). |
| `enumType` | `kIROp_EnumType`, plus the `kIROp_CastEnumToInt` / `kIROp_CastIntToEnum` / `kIROp_EnumCast` casts | `lowerEnumType`. The casts are flagged because constant folding can delete the last `IREnumType` and leave a stranded cast. |
| `autodiff` | the differential-pair and translate base classes (`IRTranslateBase`, `IRTranslatedTypeBase`, `IRDifferentialPairTypeBase`, and the `IRMakeDifferentialPairBase` / `IRDifferentialPairGet*Base` family), an `IRAttributedType` carrying `IRNoDiffAttr`, and the opcodes `kIROp_Annotation`, `kIROp_DetachDerivative`, `kIROp_BackwardDifferentiate`, `kIROp_ForwardDifferentiate`, `kIROp_DiffTypeInfo` | `checkAutodiffPatterns`, `finalizeAutoDiffPass`, `lowerDiffTypeInfoInsts` — **newly gated**. When clear, the `else` arm runs `stripAutoDiffDecorations` instead of `finalizeAutoDiffPass`. |
| `higherOrderFunc` | a `kIROp_Param` whose data type is an `IRFuncType` | `specializeHigherOrderParameters`. |
| `matrixSwizzleStore` | `kIROp_MatrixSwizzleStore` | `lowerMatrixSwizzleStores`. |
| `conditionalType` | `kIROp_ConditionalType` | `lowerConditionalType`. |
| `optionalType` | `kIROp_OptionalType` | `lowerReinterpretOptional`, `lowerOptionalType`. |
| `resultType` | `kIROp_ResultType` | `lowerResultType`. |
| `classReferenceCheck` | `kIROp_ClassDataType`, `kIROp_DeferredClassReferenceCheck` | `checkSpecializedClassReferenceInitialization` and `foldFieldwiseInitialization`. |
| `nonVectorCompositeSelect` | `kIROp_Select` whose type is not scalar or vector | `legalizeNonVectorCompositeSelect` — **HLSL is the only target that fires this pass.** |
| `missingReturn` | `kIROp_MissingReturn` | `checkForMissingReturns`. |
| `sumVectorMatrix` | `kIROp_SumVectorElements`, `kIROp_SumMatrixElements` | `lowerSumVectorMatrixInsts` — **newly gated**; previously unconditional. |
| `generics` | the existential opcodes (`kIROp_MakeExistential`, `kIROp_ExtractExistential*`, `kIROp_WrapExistential`, `kIROp_CreateExistentialObject`, `kIROp_LookupWitnessMethod`), `kIROp_Specialize` when the specialized callee has no target-intrinsic decoration, the existential-layout opcodes below, and any interface type (or instruction typed as one after pointer unwrapping; lines 708-723) | The bare `eliminateDeadCode` that substitutes for `simplifyIR` in minimal-optimization mode (line 1896). |
| `taggedUnion` | `kIROp_TaggedUnionType`, `kIROp_MakeTaggedUnion`, `kIROp_Get*FromTaggedUnion`, `kIROp_CastInterfaceToTaggedUnionPtr` | `lowerTaggedUnionTypes` — **newly gated**; previously unconditional. The same opcodes also set `untaggedUnion`, `tagOps` and `tagType`. |
| `untaggedUnion` | the tagged-union opcodes above, `kIROp_UntaggedUnionType`, `kIROp_NoneTypeElement` | `lowerUntaggedUnionTypes` — **newly gated**. |
| `tagOps` | the tagged-union opcodes above, `kIROp_GetTagOfElementInSet`, `kIROp_GetTagForSuperSet`, `kIROp_GetTagForSubSet`, `kIROp_GetTagForMappedSet` | `lowerTagInsts` — **newly gated**. |
| `tagType` | the `tagOps` opcodes and `kIROp_SetTagType` | `lowerTagTypes` — **newly gated**. |
| `reinterpret` | `kIROp_Reinterpret` | `lowerReinterpret`. Also set imperatively by `lowerTaggedUnionTypes` reporting that it lowered something. |
| `specializeStageSwitch` | `kIROp_GetCurrentStage` | `specializeStageSwitch`. |
| `barrierFlagValidation` | `kIROp_GetEnumBarrierMemoryTypeFlags`, `kIROp_GetEnumBarrierSemanticFlags` | `validateBarrierFlagsForHLSL` — **HLSL / D3D only**, and new. |
| `combinedTextureSamplers` | a `kIROp_TextureType` whose `isCombined` operand is a non-zero literal, or is not a literal at all — and only on non-Khronos targets, so HLSL qualifies | `lowerCombinedTextureSamplers`. |
| `existentialTypeLayout` | `kIROp_PseudoPtrType`, `kIROp_BoundInterfaceType`, `kIROp_BindExistentialsType`, `kIROp_BindExistentialSlotsDecoration`, or the same interface-type fallback as `generics` | `legalizeExistentialTypeLayout`. |
| `untypedResourceHandle` | `kIROp_UntypedResourceHandleType`, `kIROp_UntypedSamplerHandleType`, and the four `Cast*UntypedResource/SamplerHandle*` casts | `lowerUntypedResourceHandleToUInt`. |
| `dynamicResourceHeap` | `kIROp_GetDynamicResourceHeap` | `lowerDynamicResourceHeap`. |
| `byteAddressBuffer` | `kIROp_ByteAddressBufferLoad`/`Store`, and any type deriving from `IRByteAddressBufferTypeBase` (which includes rasterizer-ordered byte-address buffers) | `legalizeByteAddressBufferOps`. |
| `globalVaryingVar` | `kIROp_GlobalInputDecoration`, `kIROp_GlobalOutputDecoration`, `kIROp_GetWorkGroupSize` | `translateGlobalVaryingVar`. |
| `resolveVaryingInputRef` | `kIROp_ResolveVaryingInputRef` | `resolveVaryingInputRef`. |
| `lateRequireCapability` | `kIROp_LateRequireCapability` | `processLateRequireCapabilityInsts` — **newly gated**; previously unconditional. |
| `bindingQuery` | `kIROp_GetRegisterIndex`, `kIROp_GetRegisterSpace` | `lowerBindingQueries`. |
| `meshOutput` | `kIROp_VerticesType`, `kIROp_IndicesType`, `kIROp_PrimitivesType` | `legalizeMeshOutputTypes`. |
| `bitcast` | `kIROp_BitCast` | `lowerBitCast`. |

Flags that exist but **never gate an HLSL pass**:
`derivativePyBindWrapper` (PyTorch);
`rayTracingLocationOperand` (direct-SPIR-V `replaceLocationIntrinsicsWithRaytracingObject` only);
`dynamicResource` (Khronos only — `legalizeDynamicResourcesForGLSL`);
`appendConsumeStructuredBuffer` (the pass it gates is in the
`target != HLSL` arm, so for HLSL the target test already
short-circuits the flag).

### Option-set toggles

| Gate | Passes it controls |
| --- | --- |
| `shouldEmitSeparateDebugInfo()` | Emit `IRBuildIdentifier`. |
| `getBoolOption(ValidateUniformity)` | `validateUniformity`. |
| `getBoolOption(PreserveParameters)` | DCE keep-alive option. |
| `getBoolOption(ValidateWithDownstreamCompiler)` | `validateEmittedSourceWithDownstream` (Phase D); also makes `shouldRunSPIRVValidation` return true, which does not apply to HLSL. |
| `getBoolOption(VulkanInvertY)` | `invertYOfPositionOutput` (also applies under the HLSL arm for cross-API workflows). |
| `getBoolOption(VulkanUseDxPositionW)` | `rcpWOfPositionInput`. |
| `getBoolOption(VulkanEmitReflection)` | `addUserTypeHintDecorations` (Phase B). Set by `-fspv-reflect`. The `IRUserTypeNameDecoration` it adds is read only by the SPIR-V emitter, so on the HLSL path the option changes nothing in the emitted text. |
| `getBoolOption(EmbedDownstreamIR)` | `unexportNonEmbeddableIR`. Set by `-embed-downstream-ir`. The pass strips `IRPublicDecoration` / `IRDownstreamModuleExportDecoration` from functions whose signature mentions a structured-buffer or matrix type (lines 788-833). Passing the flag on an ordinary HLSL compile writes nothing and exits non-zero without a diagnostic (known defect, finding `cli-embed-downstream-ir-silent-failure`). |
| `shouldRunNonEssentialValidation()` | `checkForOptionalNoneUsage`, `checkForRecursive*`, `checkForMissingReturns` (also needs `missingReturn`), `checkForOutOfBoundAccess`, `checkForInvalidShaderParameterType`, `checkGetStringHashInsts`. |
| `shouldPerformMinimumOptimizations()` | Gates `fuseCallsToSaturatedCooperation` and `checkUnsupportedInst`. |
| `fastIRSimplificationOptions.minimalOptimization` | Selects between full `simplifyIR` and minimal SCCP+DCE. |

### Profile predicates (HLSL-specific)

Both rows resolve the profile with
`getEffectiveTargetProfile(targetProgram->getTargetReq(), targetProgram->getOptionSet())`
at the gate itself, so a profile set through a command-line option is
honored.

| Gate | Where evaluated | Effect |
| --- | --- | --- |
| `profile.getFamily() == ProfileFamily::DX && profile.getVersion() <= ProfileVersion::DX_5_0` | `case CodeGenTarget::HLSL` arm of the second `legalizeByteAddressBufferOps` options switch (lines 2468-2489) | Sets `useBitCastFromUInt = true` for fxc / early-DXC profiles, since they lack templated `.Load<T>` on byte-address buffers. |
| `profile.getFamily() == ProfileFamily::DX && profile.getVersion() >= ProfileVersion::DX_6_7` | `requiresPayloadAccessQualifiers` in [slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp) (lines 76-84), consulted at the end of `legalizeRayTracingPayloads` (line 928) | Selects the default payload access-qualifier fill. Shader model 6.7 requires every member of a `[raypayload]` struct to carry both a `read(...)` and a `write(...)` qualifier. |
| `profile.getVersion() >= ProfileVersion::DX_6_1 \|\| stage == Stage::Node` | `emitEntryPointAttributesImpl` ([slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp) line 437) | Selects whether `[shader("<stage>")]` is emitted at all. A `node` entry point always gets it, independent of the declared profile version. The `node` disjunct is defensive: the `node` stage atom is `_node + _sm_6_8`, so the version test already decides. |

### Context predicates and capability gates

| Gate | Passes it controls |
| --- | --- |
| `!codeGenContext->isSpecializationDisabled()` | `specializeModule`. |
| `doesTargetSupportClassInstances(targetRequest)` (host C++ targets only) | Gates `removeLifetimeMarkers` (runs for HLSL), `materializeTempScopes`, `removeUnobservableKeepAliveMarkers` and the ownership passes (skipped for HLSL). |
| `canTargetEmitGlobalInitializers(codeGenContext)` | `targetCanEmitGlobalInitializer`, the second operand of the `inlineGlobalConstantsForLegalization` gate. False only for CUDA and CPU kernel targets. |
| `codeGenContext->shouldTrackLiveness()` | `LivenessUtil::addVariableRangeStarts/addRangeEnds`. |
| `codeGenContext->removeAvailableInDownstreamIR` | `removeAvailableInDownstreamModuleDecorations`. |
| `targetCaps` implies `cooperative_matrix` or `cooperative_vector` | `collectCooperativeMetadata`. |
| `targetCaps` implies `descriptor_handle` (and `target != PyTorchCppBinding`) | `getOrCreateLayout` before `collectMetadata`. The `descriptor_handle` atom is an alias over `glsl_spirv \| _sm_6_6 \| cpp \| cuda \| metal \| wgsl`, so on an HLSL target the only disjunct that can fire is `_sm_6_6` — a DX profile at shader model 6.6 or newer turns the gate on, and nothing else does. It serves `DescriptorHandle<T>` ([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 29480). |

### HLSL-specific runtime predicates

| Gate | Where evaluated | Effect |
| --- | --- | --- |
| `isD3DTarget(targetRequest)` | Lines 2096 and 2639 of `slang-emit.cpp`; also inside `legalizeRayTracingPayloads` (lines 79, 202, 666, 700, 806 and 887 of [slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp)) | Gates `validateBarrierFlagsForHLSL`, `legalizeLogicalAndOr`, and the D3D arms of `legalizeRayTracingPayloads` (native-call adaptation, parameter wrapping, the `raypayload` decoration on the dummy struct, and the qualifier fill). |
| `target == CodeGenTarget::HLSL` | Lines 1795, 2023, 2096, 2117, 2128, 2355, 2470 and 2805 | Gates `legalizeNonVectorCompositeSelect`, the skip of `lowerCooperativeVectors`, `validateBarrierFlagsForHLSL`, the skip of `lowerAppendConsumeStructuredBuffers`, `lowerCombinedTextureSamplers`, `wrapStructuredBuffersOfMatrices`, the byte-address-buffer `useBitCastFromUInt` decision, and `legalizeUniformBufferLoad`. |

## Loops in the pipeline

HLSL has **no iterative passes** in `linkAndOptimizeIR`: there is no
`simplifyIRForSpirvLegalization`-style loop and no HLSL legalization
driver to host one. Two things can look like a loop and are not:

- The two `calcRequiredLoweringPassSet` scans (lines 1191 and 1818)
  are not a fixed-point iteration. The second is a single extra scan
  that can only add flags.
- `lowerTaggedUnionTypes` writing `requiredLoweringPassSet.reinterpret`
  at line 1912 is a forward hand-off to `lowerReinterpret` (line
  1919). It is the only place a gate flag is set by a pass result
  rather than by a module scan.

## Notable passes

### `legalizeNonVectorCompositeSelect`

HLSL is the only target that runs this pass (line 1796). It scans
every `select` and, when the **result** type is not basic, vector or
matrix (lines 70-72 of the pass file), replaces it with an if/else
that branches to an after-block whose parameter merges the two
results (lines 24-47). The gate flag is set by
`calcRequiredLoweringPassSet` for any `kIROp_Select` whose result
type fails `isScalarOrVectorType` (lines 637-639), a broader test
than the pass's, since it also fires for matrices, which the pass
then leaves alone. An ordinary scalar ternary never triggers the walk.

### `lowerCombinedTextureSamplers`

HLSL appears in the HLSL / Metal / WGSL arm of the
`lowerCombinedTextureSamplers` switch (lines 2122-2134). HLSL has
separate `Texture2D` and `SamplerState` declarations; this pass
splits the IR's GLSL-style combined `sampler2D` into the
HLSL-style separable pair. Note that the `combinedTextureSamplers`
flag is itself only set on non-Khronos targets, so the gate and
the switch arm agree by construction.

### `validateBarrierFlagsForHLSL`

Runs at line 2099 for HLSL and the other D3D targets when
`reqSet.barrierFlagValidation` is set. Unlike its neighbours in
Phase B it does not transform the IR: it checks each barrier flag
operand against `isValidBarrierMemoryTypeFlags` /
`isValidBarrierSemanticFlags`
([slang-ir-util-hlsl.cpp](../../../../source/slang/ir-passes/slang-ir-util-hlsl.cpp))
and reports a flag set with no HLSL named-constant spelling:
**E31117** (`invalid 'BarrierMemoryTypeFlags' value`) or **E31116**
(`invalid 'BarrierSemanticFlags' value`). The message lists the
spellable bits with hex values (for the memory-type arm
`UAV_MEMORY` (0x1), `GROUP_SHARED_MEMORY` (0x2),
`NODE_INPUT_MEMORY` (0x4), `NODE_OUTPUT_MEMORY` (0x8), `ALL_MEMORY`
(0xf)). `linkAndOptimizeIR` then returns `SLANG_FAIL` at line 2101,
because `emitNamedMemoryTypeFlagSet` asserts validity instead of
degrading. This split lets the emitter stay a straight name lookup.

### `validateGroupSharedParamsForHLSL`

Runs at line 3188, the last pass before `checkUnsupportedInst`, for every D3D target
([slang-ir-hlsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-hlsl-legalize.cpp) line 109). HLSL cannot pass thread-group-shared memory through a call boundary, so the inliner must remove every function with a `groupshared` parameter. The pass walks non-intrinsic function definitions, skips mesh-shader payload parameters (`IRHLSLMeshPayloadDecoration`), and reports **E30708** for each remaining `IRGroupSharedRate` parameter. The diagnostic points at the `export` modifier or `[noRefInline]` decoration that prevented inlining.

### `legalizeRayTracingPayloads`

Phase B row 59, called at line 2162 of `slang-emit.cpp` inside the
`shouldLegalizeExistentialAndResourceTypes` block, before
`legalizeExistentialTypeLayout` and `legalizeResourceTypes`. The
implementation (line 884) is in
[slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp),
which is not among this page's watched paths. It returns immediately
unless the target is D3D or Khronos (line 887); HLSL takes the D3D
arm. DXC requires a ray payload, a hit attribute and a `callable`
payload to be struct types, and an empty logical payload may vanish
during type legalization while the native interface still needs
storage. The pass therefore adds *physical* storage only at native
interfaces, before type legalization. Per defined function
(`legalizeInstructions` then `legalizeEntryPoint`, lines 913-923) it
does two things, followed by a module-wide qualifier fill:

- **Native call sites** (`legalizeD3DCall`, line 416). `CallShader` is
  recognised by `KnownBuiltinDeclName::CallShader`, `TraceRay` by the
  `ForceVarIntoRayPayloadStructTemporarily` marker on its payload
  argument, and `ReportHit` by `KnownBuiltinDeclName::ReportHit`.
  - An **empty** payload gets a local `var` of a separate physical
    struct (`getOrCreateDummyPayloadType`, line 188): `DummyRayPayload`,
    or `DummyCallablePayload` for callable data, with one `uint` field
    whose name hint is `_slang_dummy`. The ray-payload one carries
    `IRRayPayloadDecoration` (lines 202-203). The variable is passed in
    place of the argument (`createDummyPayloadArgument`, line 226), the
    native intrinsic's parameter type is updated
    (`replaceNativeCallArgumentAndUpdateSignature`, line 277), and
    nothing is copied in or out.
  - A **non-empty non-struct** value (`needsForcedStructWrapper`, line
    89) is wrapped in a one-field struct whose field is named `data`
    (`getForcedStructType`, line 330): `RayPayload_t` (with
    `IRRayPayloadDecoration`), `ForceVarIntoStructTemporarily_t` for
    callable data, or `HitAttributes_t`, one per source type and role.
    Behind the `ForceVarIntoStructTemporarily` or
    `ForceVarIntoRayPayloadStructTemporarily` marker the value is
    copied into `data`, the call made on the temporary, and the value
    copied back (`emitForcedStructTemporary`, line 501). `ReportHit`
    takes its attributes by value, so a non-struct attribute becomes a
    `makeStruct` with no copy-back. A struct argument passes through.
- **Receiving shader parameters** (`legalizeEntryPoint`, line 786). For
  an `anyhit`, `closesthit`, `miss` or `callable` entry point, a
  non-empty non-struct `inout` payload parameter, and a hit-attribute
  parameter (the `HitAttributes` layout resource kind), is retyped in
  place to the wrapper and its uses rewritten to access `data`
  (`wrapNonStructEntryPointParam`, line 696). When all payload
  parameters are empty, the first one is retyped to a pointer to the
  dummy struct, a local of the original empty type stands in for the
  body, and ordinary callers pass fresh dummy storage. So
  `[shader("miss")] void miss(inout Empty p)` is emitted with an
  `inout` parameter of type `DummyRayPayload`.
- **Qualifier fill.** When `requiresPayloadAccessQualifiers` holds
  (D3D target, DX profile family, shader model 6.7 or newer; lines
  76-84), every module-level struct carrying `IRRayPayloadDecoration`
  gets default access qualifiers (lines 928-937). Shader model 6.7
  requires each member of a `[raypayload]` struct to declare both a
  `read(...)` and a `write(...)` qualifier. The fill runs after the
  call-site adaptation, so it also covers the dummy and wrapper
  structs, and it is a structural walk, so a one-sided user struct
  consumed only by a hit shader still reaches emit with both sides.
  `addDefaultPayloadAccessQualifiersToField` (lines 30-61) always adds
  the full stage list `caller, anyhit, closesthit, miss` to a missing
  side and leaves a field that has both sides untouched. So
  `struct HitPayload { float3 readSide : read(caller); };` emits at
  shader model 6.7 as `read(caller) : write(caller, anyhit, closesthit,
  miss)`. At shader model 6.6 no qualifiers are added.

### `wrapStructuredBuffersOfMatrices`

Lines 2353-2364, HLSL-only. fxc (and to a lesser extent DXC) does
not respect the `#pragma pack_matrix` directive when a
`StructuredBuffer<T>` has element type `T == matrixNxM<...>`.
This pass wraps such structured buffers in a single-field struct
so the `#pragma` applies correctly.

The wrapper struct has no name hint, so it gets the emitter's
fallback name `_S` plus the instruction id
([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
lines 1293-1295). `RWStructuredBuffer<float4x4> outBuf;` therefore
reaches the HLSL as `struct _S<N> { float4x4 _S<M>; };` followed by
`RWStructuredBuffer<_S<N> > outBuf_<K> : register(u0)`, not as a
`row_major` keyword on the buffer.

A matrix reached through a *buffer* element type is a different
case. `lowerBufferElementTypeToStorageType` (Phase C row 17)
rewrites it to a storage struct with one `data` field, named
`_MatrixStorage_<element><R>x<C>[_ColMajor][_logical]<layoutRule>`
([slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp)
lines 2917-2926). On HLSL the layout rule spells `natural`
(line 447). The rewrite happens only when the matrix layout differs
from the compile's default (`shouldLowerMatrixType`, lines
2700-2716): a `row_major float3x4` in a `ConstantBuffer` emits as
`struct _MatrixStorage_float3x4natural_0 { float4 data_0[int(3)]; };`
under the default column-major layout.

### `legalizeUniformBufferLoad`

Line 2807, inside the `isKhronosTarget || target == HLSL` gate at
line 2805. It finds every `IRLoad` whose pointer operand has
`IRConstantBufferType` with a struct element type and replaces the
whole-object load with a per-field `IRFieldAddress` + `IRLoad`
sequence recombined by `makeStruct`. Loads of a constant buffer
whose element type is not a struct are left alone. Splitting the
load here keeps the emitter from having to spell a whole-buffer
load, which HLSL has no direct syntax for.

The rewrite is visible in the emitted text. `kIROp_MakeStruct` gets
`FoldPolicy::Never` unless `isInnerGlobalAggregate` holds
([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
lines 1604-1616), so the recombined struct becomes a local
declaration with a brace-list initializer (lines 3048-3065), named by
the same `_S<N>` rule. For `struct S { float4 a; int2 b; float c; }`
the HLSL is

```hlsl
S_0 _S1 = { gCB_0.a_0, gCB_0.b_0, gCB_0.c_0 };
```

This holds when the value is consumed as a struct (for example passed
whole to a `[noinline]` callee). If the entry point reads only
individual fields, simplification forwards each read to its use and
no declaration survives. A non-struct element type, such as
`ConstantBuffer<float4>`, keeps its whole-object load.

### `legalizeByteAddressBufferOps` for HLSL

HLSL uses the **default** options (none of
`scalarizeVectorLoadStore`,
`treatGetEquivalentStructuredBufferAsGetThis`,
`translateToStructuredBufferOps`, or `lowerBasicTypeOps` is set),
except when targeting the fxc-era profile family DX_5_0 or earlier
— then `useBitCastFromUInt = true` is set (line 2485) because those
compilers lack templated `.Load<T>` on byte-address buffers. HLSL
reaches the pass through the `default` arm of the first options
switch (line 2391, `default` arm at line 2393), which sets nothing unless the target is CPU
via LLVM.

### `legalizeLogicalAndOr`

HLSL reaches this pass through the four-way predicate at lines
2639-2641 (`isD3DTarget || isKhronosTarget || isWGPUTarget ||
isMetalTarget`) because DXC short-circuit-evaluates `&&` and `||`
only on scalars. The pass emits no selects. For a vector operand
whose element type is not `bool` it casts the operand to
`vector<bool,N>` (lines 236-257 of
`slang-ir-legalize-binary-operator.cpp`) and, when the result type
is likewise a non-`bool` vector, rebuilds the `And` / `Or` with a
`vector<bool,N>` result and casts back (lines 272-289). When the
operands are lowered matrices — arrays of vectors — it extracts
each element, applies a per-element `And` / `Or`, and reassembles
the array with `emitMakeArray` (lines 291-337).

What lands in the HLSL text is decided later, in
`tryEmitInstExprImpl`
([slang-emit-hlsl.cpp](../../../../source/slang/emission/slang-emit-hlsl.cpp)
lines 1262-1289):

- A scalar `bool` `And` / `Or` takes the `as<IRBasicType>` early
  return into the shared C-like path, which writes infix `&&` / `||`
  ([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
  lines 2753-2765). A scalar `a && b` in Slang source normally never
  reaches this arm, because it is lowered to short-circuit control
  flow before emit.
- A vector result (the shape the `vector<bool,N>` cast produces) is
  written as the HLSL 2021 call `and(a, b)` / `or(a, b)`. This needs
  shader model 6.0 or newer *and* `isTargetHLSL2018`; otherwise the
  emitter returns `false` and infix is used.
- The matrix-to-`MakeArray` form applies to targets that lower a
  matrix to an array of row vectors. **HLSL is not one of them**: it
  keeps native `matrix<bool,R,C>`, so `bool2x2 && bool2x2` emits one
  whole-matrix `and(...)` call.

### `eliminatePhis` with default options

HLSL accepts the default `PhiEliminationOptions`. The overrides at
lines 2995-3020 — `eliminateCompositeTypedPhiOnly = false` and
`useRegisterAllocation = true` — are applied only when
`isKhronosTarget(targetRequest) && emitSpirvDirectly`, so HLSL never
sees them. The emitted HLSL uses explicit per-branch assignments to
function-local variables, which DXC then re-SSA's during its own
optimizations. HLSL calls `eliminatePhis` exactly once; the second
call at line 3123 is inside the Metal-only pointer-lowering block.

### `applyVariableScopeCorrection`

Runs for HLSL (line 3149, `target != SPIRV`). The pass repairs
values that are defined inside a loop but used after it: a use is
"out of scope" when its block is dominated by the loop's break
block (`_isOutOfScopeUse`, lines 137-157 of
`slang-ir-variable-scope-correction.cpp`). It then applies one of
three repairs (`_processInstruction`, `_processStorableInst` and
`_processUnstorableInst`, lines 159-246): an `IRVar` is hoisted to the start
of the function so its stores keep defining it; a non-address
instruction of storable type is spilled through a
function-entry variable and reloaded at each out-of-scope use; and
anything else is cloned immediately before each use, with its
operands pushed back onto the worklist.

The first two repairs insert at `entryBlock->getFirstOrdinaryInst()`
(line 116), and an `IRVar` is on the emitter's never-fold list
([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
lines 1530-1539). Both therefore surface as a local declaration
lifted above the loop, with the loop body assigning into it and the
post-loop use reading it. There is no marker for the repair. The
third repair leaves no declaration; the instruction is duplicated at
each use site.

### Downstream DXC / fxc

Slang emits HLSL text; DXC (SM 6.0+) or fxc (SM 5.x) does the rest.

## See also

- [../pipeline/04-ast-to-ir.md](../pipeline/04-ast-to-ir.md) —
  AST → IR lowering.
- [../pipeline/05-ir-passes.md](../pipeline/05-ir-passes.md) —
  unordered topical catalog of IR passes.
- [../pipeline/06-emit.md](../pipeline/06-emit.md) — backend emit
  overview.
- [../cross-cutting/targets.md](../cross-cutting/targets.md) —
  per-target options, capability sets, and target predicates,
  including the `node` capability atom and profile stage that the
  work-graph attributes depend on.
- [../../../user-guide/09-targets.md](../../../user-guide/09-targets.md)
  — user-facing description of the supported targets. There is no
  HLSL target-specific user-guide chapter; the closest is
  [../../../user-guide/a1-01-matrix-layout.md](../../../user-guide/a1-01-matrix-layout.md),
  which covers the `#pragma pack_matrix` behavior that
  `wrapStructuredBuffersOfMatrices` exists to preserve.
- [../ir-reference/index.md](../ir-reference/index.md) —
  per-opcode catalog.
- [spirv.md](spirv.md), [metal.md](metal.md), [wgsl.md](wgsl.md),
  [cuda.md](cuda.md) — peer per-target pipeline pages.
- [index.md](index.md) — cross-target navigation hub.
