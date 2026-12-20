---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:20:42Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 7ffce4b147a8cecb67ddfe465b994da16dc0a0f83fcfbd191f44587d8b7ce873
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Metal Target Pipeline

This page documents the ordered IR-pass and downstream-binary
sequence executed when Slang compiles for the Metal target family.
It is written for a compiler developer who needs to find where in
the Metal codegen pipeline a particular pass runs, what condition
selects it, and how `legalizeIRForMetal` and `MetalSourceEmitter`
cooperate. The corresponding `CodeGenTarget` values are `Metal`, `MetalLib`,
and `MetalLibAssembly`. All three share most of the Metal
legalization pipeline and differ mainly in the downstream tool
that consumes the emitted Metal text. On the normal public
emission path the IR pipeline is identical for all three: a
`MetalLibAssembly` request first emits an intermediate `MetalLib`,
and a `MetalLib` request first emits intermediate `Metal` source
(see `_getIntermediateTarget` at line 1118 and
`_getDefaultSourceForTarget` at line 253 of
[slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp)),
so `linkAndOptimizeIR` always runs with `CodeGenTarget::Metal` and
the `Metal` / `MetalLib` switch arm — including
`wrapCBufferElementsForMetal` at
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp)
line 2372 — fires for every Metal output. The shared predicate
inside `linkAndOptimizeIR` is
`isMetalTarget(targetRequest)` (see
[slang-type-layout.cpp](../../../../source/slang/layout-and-binding/slang-type-layout.cpp)
line 3289, which forwards to the `CodeGenTarget` overload at line
3275). This page complements
[../pipeline/05-ir-passes.md](../pipeline/05-ir-passes.md), which
is an unordered topical catalog of every IR pass. Branches in
`linkAndOptimizeIR` gated on a sibling target (SPIR-V, HLSL,
WGSL, CUDA, CPU, GLSL, PyTorch) are filtered out of the diagrams
and tables below.

**The backend pipeline is not an unconditional ordered list.** A
large and growing fraction of the passes below run only when the
linked IR module actually contains the construct the pass handles.
The predicate is a `RequiredLoweringPassSet` (declared at
[slang-code-gen.h](../../../../source/slang/slang-code-gen.h)
line 52), computed by `calcRequiredLoweringPassSet`
([slang-emit.cpp](../../../../source/slang/slang-emit.cpp)
line 435) — a recursive walk over every instruction in the module
that sets one `bool` per lowering construct. `linkAndOptimizeIR`
resets the set and runs the walk twice: once immediately after
`linkIR` (line 1191) and again after specialization (line 1818).
The flags **accumulate** across the two scans; they are not reset
between them, so a construct seen by the first scan still gates a
pass that runs after the second. Each gate is only sound because
the flagged opcode has no producer between the last scan and the
gated call site; the source comments at each gate argue this (see
lines 1575-1581, 1591-1594, 1700-1712,
1738-1742, 1880-1888, 1900-1908, and 2108-2116). A stale-true flag is
harmless — the pass runs and finds nothing. Every `Gate` column entry of the form
`reqSet.<flag>` in the phase tables below is one of these flags.

## Source

- [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) —
  `linkAndOptimizeIR` (line 1112) is the orchestrator;
  `emitEntryPointsSourceFromIR` (line 3197) constructs the
  `MetalSourceEmitter` and emits Metal text.
  `calcRequiredLoweringPassSet` (line 435) computes the flag set
  that gates most of the pipeline.
- [slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp)
  — `MetalSourceEmitter` implementation.
- [slang-emit-metal-prelude.cpp](../../../../source/slang/emission/slang-emit-metal-prelude.cpp)
  — Metal-specific prelude emission.
- [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
  — shared C-like emitter base class.
- [slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp)
  — `legalizeIRForMetal` (line 433) is the central Metal
  legalization driver.
- [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp)
  — `legalizeEntryPointVaryingParamsForMetal` (line 5558) and
  `legalizeShaderOutputParamsForMetal` (line 5512).
- [slang-ir-legalize-binary-operator.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-binary-operator.cpp)
  — `legalizeLogicalAndOr` runs for Metal; `legalizeBinaryOp` is also
  called from `legalizeIRForMetal`.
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
  phaseB --> phaseC["Phase C: Metal legalization, lowering, phi elimination"]
  phaseC --> phaseD["Phase D: Metal emit + Apple metal compiler"]
  phaseD --> artifact[Metal text or MetalLib artifact]
```

Metal takes the `default` arm of nearly every per-target switch in
Phases A and B, so most of what runs there is the shared shader
pipeline. Metal's divergence is concentrated in
Phase C (`legalizeIRForMetal`, `specializeAddressSpaceForMetal`,
the late `MetalPointerLowering` block) plus a handful of Phase-B
decisions that are Metal-only
(`wrapCBufferElementsForMetal`, `expandAutodiffParameterContexts`,
the `legalizeEmptyTypes` Metal arm, the `MetalParameterBlock`
buffer-element policy) and the coverage counter-width cap in
Phase A.

## Phase A: Link and entry-point prep

Spans roughly lines 1147-1608 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp). Metal
hits the `default` arm of every per-target switch in this phase.
Like WGSL, Metal is non-Khronos, so the
`!isKhronosTarget && reqSet.glslSSBO` gate lets
`lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` fire.

```mermaid
flowchart TD
  linkIRn[linkIR]
  rLM[removeLifetimeMarkers]
  reqSet1[calcRequiredLoweringPassSet]
  aaGate{reqSet.assumeAddress}
  vaaa[validateAndRemoveAssumeAddress]
  diGate{reqSet.debugInfo and DebugInfoLevel::None}
  stripDI[stripDebugInfo]
  ssboGate{"!isKhronosTarget and reqSet.glslSSBO"}
  ssbo[lowerGLSLShaderStorageBufferObjectsToStructuredBuffers]
  tEPInBorrow[translateEntryPointInParamToBorrow]
  rGC[replaceGlobalConstants]
  beGate{reqSet.bindExistential}
  bES[bindExistentialSlots]
  covGate{reqSet.coverageTracing}
  iC[instrumentCoverage]
  cGUP[collectGlobalUniformParameters]
  cEPD[checkEntryPointDecorations]
  aDMD[addDenormalModeDecorations]
  cEPUP[collectEntryPointUniformParams]
  mEPUP[moveEntryPointUniformParamsToGlobalScope]
  rTCEP[removeTorchAndCUDAEntryPoints]
  covGate2{reqSet.coverageTracing}
  fCIM[finalizeCoverageInstrumentationMetadata]
  lvcGate{reqSet.lValueCast}
  lLVC[lowerLValueCast]
  gmGate{reqSet.generateOrMapComposite}
  lGMC[lowerGenerateAndMapComposite]
  mlGate{reqSet.unresolvedMatrixLayout}
  sML[specializeMatrixLayout]
  enumGate{reqSet.enumType}
  lET[lowerEnumType]

  linkIRn --> rLM --> reqSet1 --> aaGate
  aaGate -->|true| vaaa --> diGate
  aaGate -->|false| diGate
  diGate -->|true| stripDI --> ssboGate
  diGate -->|false| ssboGate
  ssboGate -->|true| ssbo --> tEPInBorrow
  ssboGate -->|false| tEPInBorrow
  tEPInBorrow --> rGC --> beGate
  beGate -->|true| bES --> covGate
  beGate -->|false| covGate
  covGate -->|true| iC --> cGUP
  covGate -->|false| cGUP
  cGUP --> cEPD --> aDMD --> cEPUP --> mEPUP --> rTCEP --> covGate2
  covGate2 -->|true| fCIM --> lvcGate
  covGate2 -->|false| lvcGate
  lvcGate -->|true| lLVC --> gmGate
  lvcGate -->|false| gmGate
  gmGate -->|true| lGMC --> mlGate
  gmGate -->|false| mlGate
  mlGate -->|true| sML --> enumGate
  mlGate -->|false| enumGate
  enumGate -->|true| lET
```

`validateIRModuleIfEnabled` checkpoints, omitted from the nodes above, sit at lines 1177, 1220, 1232, 1474, 1478, 1486, 1510, 1522, 1531, and 1560.

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `linkIR` | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) | (always) | Line 1147. |
| 1a | `removeLifetimeMarkers` | [slang-ir-explicit-ownership.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-ownership.cpp) | `!doesTargetSupportClassInstances(targetRequest)` (true for Metal) | Line 1186, before the first scan. Lowering marks where class-typed locals go out of scope and wraps full expressions in temp scopes for the ownership pass. Only host C++ targets support class instances, so Metal strips these markers before any other pass sees them. |
| 2 | `validateAndRemoveAssumeAddress` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | `reqSet.assumeAddress` | Line 1196, after the first `calcRequiredLoweringPassSet` scan (line 1191). `validate=true` (Metal is non-CPU/CUDA). The flag is set by `kIROp_AssumeAddress`. |
| 3 | `stripDebugInfo` | [slang-ir-strip-debug-info.cpp](../../../../source/slang/ir-passes/slang-ir-strip-debug-info.cpp) | `reqSet.debugInfo && DebugInfoLevel::None` | |
| 4 | `lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` | [slang-ir-lower-glsl-ssbo-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-glsl-ssbo-types.cpp) | `!isKhronosTarget && reqSet.glslSSBO` | Metal is non-Khronos. |
| 5 | `translateEntryPointInParamToBorrow` | [slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp) | (always) | |
| 6 | `replaceGlobalConstants` | [slang-ir-link.cpp](../../../../source/slang/ir-passes/slang-ir-link.cpp) | (always) | |
| 7 | `bindExistentialSlots` | [slang-ir-bind-existentials.cpp](../../../../source/slang/ir-passes/slang-ir-bind-existentials.cpp) | `reqSet.bindExistential` | |
| 8 | `instrumentCoverage` | [slang-ir-coverage-instrument.cpp](../../../../source/slang/ir-passes/slang-ir-coverage-instrument.cpp) | `reqSet.coverageTracing` | `SLANG_PASS` at line 1460. Takes a `counterByteWidth` (a value other than 4 or 8 raises `E45114`) and a `coverageBoolean` flag. **Metal-specific**: lines 1454-1459 cap `counterByteWidth` to 4 for Metal targets — see [Metal caps coverage counters to 32 bits](#metal-caps-coverage-counters-to-32-bits). |
| 9 | `collectGlobalUniformParameters` | [slang-ir-collect-global-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-collect-global-uniforms.cpp) | (always) | |
| 10 | `checkEntryPointDecorations` | [slang-ir-entry-point-decorations.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-decorations.cpp) | (always) | |
| 11 | `addDenormalModeDecorations` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Static helper defined at line 898, called at line 1485. |
| 12 | `collectEntryPointUniformParams` | [slang-ir-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-uniforms.cpp) | (always, Metal via `default` arm) | Line 1521. |
| 13 | `moveEntryPointUniformParamsToGlobalScope` | [slang-ir-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-entry-point-uniforms.cpp) | (always, Metal via `default` arm) | Line 1530. |
| 14 | `removeTorchAndCUDAEntryPoints` | [slang-ir-pytorch-cpp-binding.cpp](../../../../source/slang/ir-passes/slang-ir-pytorch-cpp-binding.cpp) | (always, Metal via `default` arm) | Line 1556. |
| 15 | `finalizeCoverageInstrumentationMetadata` | [slang-ir-coverage-instrument.cpp](../../../../source/slang/ir-passes/slang-ir-coverage-instrument.cpp) | `reqSet.coverageTracing` | Runs after entry-point uniform packing; fills CPU/CUDA uniform-marshaling fields on the coverage `ArtifactPostEmitMetadata` produced by step 8. No-op for Metal in practice. |
| 16 | `lowerLValueCast` | [slang-ir-lower-l-value-cast.cpp](../../../../source/slang/ir-passes/slang-ir-lower-l-value-cast.cpp) | `reqSet.lValueCast` | Line 1583. The flag is set by `kIROp_InOutImplicitCast` / `kIROp_OutImplicitCast`, which only the front end produces. |
| 16a | `lowerGenerateAndMapComposite` | [slang-ir-lower-generate-and-map-composite.cpp](../../../../source/slang/ir-passes/slang-ir-lower-generate-and-map-composite.cpp) | `reqSet.generateOrMapComposite` | Line 1596. Turns `kIROp_GenerateComposite` / `kIROp_MapComposite` (from the `slang.functional` intrinsics) into per-element loops before specialization. |
| 17 | `specializeMatrixLayout` | [slang-ir-specialize-matrix-layout.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-matrix-layout.cpp) | `reqSet.unresolvedMatrixLayout` | Line 1602. Fills in the default matrix layout where the source left it unspecified; it runs before `lowerEnumType`, which erases the `MatrixLayoutMode` type it looks for. |
| 18 | `lowerEnumType` | [slang-ir-lower-enum-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-enum-type.cpp) | `reqSet.enumType` | Line 1608. The flag is set by `kIROp_EnumType` and by the surviving-cast opcodes `kIROp_CastEnumToInt` / `kIROp_CastIntToEnum` / `kIROp_EnumCast` (`calcRequiredLoweringPassSet`, lines 501-517), so a degenerate cast that outlives the last `IREnumType` still selects the pass. |

Filtered out for Metal in this phase: the CUDA / CUDAHeader arm
of the entry-point-param switch
(`collectOptiXEntryPointUniformParams`); the CPP / Host* arms; the
HostVM arm of the `stripDebugInfo` gate.

## Phase B: Specialization and type legalization

Spans roughly lines 1621-2372 of `slang-emit.cpp`. Metal hits the
`default` arm at most decision points. Metal-specific decisions:

- `expandAutodiffParameterContexts` runs only for CUDA source and Metal
  (line 1986), right after `lowerTuples`.
- `lowerCombinedTextureSamplers` fires (Metal is in the HLSL / Metal /
  WGSL arm at lines 2122-2136); `lowerAppendConsumeStructuredBuffers`
  fires when `target != HLSL` (line 2117).
- In the `shouldLegalizeExistentialAndResourceTypes` block, the
  `isMetalTarget` arm runs an extra `lowerBufferElementTypeToStorageType`
  with the `MetalParameterBlock` policy (lines 2164-2180).
- `legalizeEmptyTypes` runs twice for Metal: in the Metal arm at line 2236
  and unconditionally in Phase C (line 2944).
- `wrapCBufferElementsForMetal` fires at line 2372. The case list (lines
  2368-2369) names only `Metal` and `MetalLib`, but `MetalLibAssembly` is
  produced by disassembling an intermediate `MetalLib`, so
  `linkAndOptimizeIR` always runs with `CodeGenTarget::Metal`.

```mermaid
flowchart TD
  s1[simplifyIR default]
  vuGate{"getBoolOption(ValidateUniformity)"}
  vu[validateUniformity]
  fscGate{"!shouldPerformMinimumOptimizations"}
  fSC[fuseCallsToSaturatedCooperation]
  adGate{reqSet.autodiff}
  cAP[checkAutodiffPatterns]
  dCC[diagnoseCircularConformances]
  sdGate{"!isSpecializationDisabled()"}
  sM[specializeModule]
  vMG["validateMutableGlobalVariableTypes (direct call)"]
  hofGate{reqSet.higherOrderFunc}
  sHOP[specializeHigherOrderParameters]
  adGate2{reqSet.autodiff}
  fADP[finalizeAutoDiffPass]
  sADD[stripAutoDiffDecorations]
  mssGate{reqSet.matrixSwizzleStore}
  lMSS[lowerMatrixSwizzleStores]
  dce1[eliminateDeadCode]
  cUCT[checkUnsupportedClassTypes]
  fS[finalizeSpecialization]
  adGate3{reqSet.autodiff}
  lDTI[lowerDiffTypeInfoInsts]
  ctGate{reqSet.conditionalType}
  lCT[lowerConditionalType]
  roGate{reqSet.optionalType}
  lRO[lowerReinterpretOptional]
  crGate{reqSet.classReferenceCheck}
  cSCRI[checkSpecializedClassReferenceInitialization]
  nevGate1{shouldRunNonEssentialValidation}
  cONU[checkForOptionalNoneUsage]
  otGate{reqSet.optionalType}
  lOT[lowerOptionalType]
  cr2Gate{reqSet.classReferenceCheck}
  fFI[foldFieldwiseInitialization]
  rtGate{reqSet.resultType}
  lRT[lowerResultType]
  reqSet2[calcRequiredLoweringPassSet]
  dUR[detectUninitializedResources]
  raidGate{removeAvailableInDownstreamIR}
  rAIDD[removeAvailableInDownstreamModuleDecorations]
  nevGate2{shouldRunNonEssentialValidation}
  cRT[checkForRecursiveTypes]
  cRF[checkForRecursiveFunctions]
  cOBA[checkForOutOfBoundAccess]
  mrGate{reqSet.missingReturn}
  cMR[checkForMissingReturns]
  cISPT[checkForInvalidShaderParameterType]
  iAVS[inferAnyValueSizeWhereNecessary]
  uPWT[unpinWitnessTables]
  svmGate{reqSet.sumVectorMatrix}
  lSVMI[lowerSumVectorMatrixInsts]
  minOptGate1{"!minimalOptimization"}
  s2a[simplifyIR fast]
  genGate{reqSet.generics}
  dceGen[eliminateDeadCode]
  tuGate{reqSet.taggedUnion}
  lTUT[lowerTaggedUnionTypes]
  utGate{reqSet.untaggedUnion}
  lUUT[lowerUntaggedUnionTypes]
  reinterpretGate{reqSet.reinterpret}
  lR[lowerReinterpret]
  lSIDC[lowerSequentialIDTagCasts]
  toGate{reqSet.tagOps}
  lTI[lowerTagInsts]
  ttGate{reqSet.tagType}
  lTT[lowerTagTypes]
  dce3[eliminateDeadCode]
  lE[lowerExistentials]
  rWUI[removeWeakUseInsts]
  pTIN[performTypeInlining]
  nevGate3{shouldRunNonEssentialValidation}
  cGSHI[checkGetStringHashInsts]
  dce4["eliminateDeadCode (direct call)"]
  lTu[lowerTuples]
  eAPC[expandAutodiffParameterContexts]
  gAVMF[generateAnyValueMarshallingFunctions]
  ssGate{reqSet.specializeStageSwitch}
  sSS[specializeStageSwitch]
  lCV[lowerCooperativeVectors]
  pFI1[performForceInlining]
  minOptGate2{minimalOptimization}
  aSCCP[applySparseConditionalConstantPropagation]
  dceScp[eliminateDeadCode]
  s2b[simplifyIR default]
  tSCP[threadSwitchOnConstantPhi]
  cTDC[checkTargetDefinedConstantIntOps]
  cUCE[checkUnevaluableConstExprInsts]
  acsbGate{"target != HLSL and reqSet.appendConsumeStructuredBuffer"}
  lACSB[lowerAppendConsumeStructuredBuffers]
  ctsGate{reqSet.combinedTextureSamplers}
  lCTS[lowerCombinedTextureSamplers]
  vERGate{getBoolOption VulkanEmitReflection}
  aUTHD[addUserTypeHintDecorations]
  lEA[legalizeEmptyArray]
  lVT[legalizeVectorTypes]
  existGate{shouldLegalizeExistentialAndResourceTypes}
  iGC[inlineGlobalConstantsForLegalization]
  lRTP[legalizeRayTracingPayloads]
  lBETST_Metal["lowerBufferElementTypeToStorageType<br/>(MetalParameterBlock policy)"]
  etlGate{reqSet.existentialTypeLayout}
  lETL[legalizeExistentialTypeLayout]
  vSBRT[validateStructuredBufferResourceTypes]
  lRTR[legalizeResourceTypes]
  lET_Metal["legalizeEmptyTypes (Metal arm)"]
  lET_else["legalizeEmptyTypes (else path)"]
  gvvGate{reqSet.globalVaryingVar}
  tGVV[translateGlobalVaryingVar]
  fEPC[fixEntryPointCallsites]
  mGVI[moveGlobalVarInitializationToEntryPoints]
  lRGV[legalizeResourceGlobalVars]
  minOptGate3{"!minimalOptimization"}
  s2c[simplifyIR fast]
  dceMin3[eliminateDeadCode]
  urhGate{reqSet.untypedResourceHandle}
  lURH[lowerUntypedResourceHandleToUInt]
  drhGate{reqSet.dynamicResourceHeap}
  lDRH[lowerDynamicResourceHeap]
  sRU[specializeResourceUsage]
  sFBLA1[specializeFuncsForBufferLoadArgs]
  dBL[deferBufferLoad]
  sAP[specializeArrayParameters]
  cSA[checkStaticAssert]
  wCBE[wrapCBufferElementsForMetal]

  s1 --> vuGate
  vuGate -->|true| vu --> fscGate
  vuGate -->|false| fscGate
  fscGate -->|true| fSC --> adGate
  fscGate -->|false| adGate
  adGate -->|true| cAP --> dCC
  adGate -->|false| dCC
  dCC --> sdGate
  sdGate -->|true| sM --> vMG --> hofGate
  sdGate -->|false| vMG
  hofGate -->|true| sHOP --> adGate2
  hofGate -->|false| adGate2
  adGate2 -->|true| fADP --> mssGate
  adGate2 -->|false| sADD --> mssGate
  mssGate -->|true| lMSS --> dce1
  mssGate -->|false| dce1
  dce1 --> cUCT --> fS --> adGate3
  adGate3 -->|true| lDTI --> ctGate
  adGate3 -->|false| ctGate
  ctGate -->|true| lCT --> roGate
  ctGate -->|false| roGate
  roGate -->|true| lRO --> crGate
  roGate -->|false| crGate
  crGate -->|true| cSCRI --> nevGate1
  crGate -->|false| nevGate1
  nevGate1 -->|true| cONU --> otGate
  nevGate1 -->|false| otGate
  otGate -->|true| lOT --> cr2Gate
  otGate -->|false| cr2Gate
  cr2Gate -->|true| fFI --> rtGate
  cr2Gate -->|false| rtGate
  rtGate -->|true| lRT --> reqSet2
  rtGate -->|false| reqSet2
  reqSet2 --> dUR --> raidGate
  raidGate -->|true| rAIDD --> nevGate2
  raidGate -->|false| nevGate2
  nevGate2 -->|true| cRT --> cRF --> cOBA --> mrGate
  nevGate2 -->|false| iAVS
  mrGate -->|true| cMR --> cISPT
  mrGate -->|false| cISPT
  cISPT --> iAVS
  iAVS --> uPWT --> svmGate
  svmGate -->|true| lSVMI --> minOptGate1
  svmGate -->|false| minOptGate1
  minOptGate1 -->|true| s2a --> tuGate
  minOptGate1 -->|false| genGate
  genGate -->|true| dceGen --> tuGate
  genGate -->|false| tuGate
  tuGate -->|true| lTUT --> utGate
  tuGate -->|false| utGate
  utGate -->|true| lUUT --> reinterpretGate
  utGate -->|false| reinterpretGate
  reinterpretGate -->|true| lR --> lSIDC
  reinterpretGate -->|false| lSIDC
  lSIDC --> toGate
  toGate -->|true| lTI --> ttGate
  toGate -->|false| ttGate
  ttGate -->|true| lTT --> dce3
  ttGate -->|false| dce3
  dce3 --> lE --> rWUI --> pTIN --> dce4 --> nevGate3
  nevGate3 -->|true| cGSHI --> lTu
  nevGate3 -->|false| lTu
  lTu --> eAPC --> gAVMF --> ssGate
  ssGate -->|true| sSS --> lCV
  ssGate -->|false| lCV
  lCV --> pFI1 --> minOptGate2
  minOptGate2 -->|true| aSCCP --> dceScp --> tSCP
  minOptGate2 -->|false| s2b --> tSCP
  tSCP --> cTDC --> cUCE --> acsbGate
  acsbGate -->|true| lACSB --> ctsGate
  acsbGate -->|false| ctsGate
  ctsGate -->|true| lCTS --> vERGate
  ctsGate -->|false| vERGate
  vERGate -->|true| aUTHD --> lEA
  vERGate -->|false| lEA
  lEA --> lVT --> existGate
  existGate -->|true| iGC --> lRTP --> lBETST_Metal --> etlGate
  etlGate -->|true| lETL --> vSBRT
  etlGate -->|false| vSBRT
  vSBRT --> lRTR --> lET_Metal --> gvvGate
  existGate -->|false| lET_else --> gvvGate
  gvvGate -->|true| tGVV --> fEPC
  gvvGate -->|false| fEPC
  fEPC --> mGVI --> lRGV --> minOptGate3
  minOptGate3 -->|true| s2c --> urhGate
  minOptGate3 -->|false| dceMin3 --> urhGate
  urhGate -->|true| lURH --> drhGate
  urhGate -->|false| drhGate
  drhGate -->|true| lDRH --> sRU
  drhGate -->|false| sRU
  sRU --> sFBLA1 --> dBL --> sAP --> cSA --> wCBE
```

`validateIRModuleIfEnabled` checkpoints, omitted from the nodes above, sit at lines 1869, 2017, 2081, 2212 and 2240 (inside the existential/resource block), 2322, 2347, and 2365.

Diamonds are conditional gates: the `true` arm runs the gated pass
and the `false` arm falls through. Target-constant gates that are
always taken for Metal (e.g. `isMetalTarget`, `target != HLSL`,
`!isCpuLikeTarget`, the Metal arms of the legalization switches) are
drawn as unconditional nodes, per the filtered-branch convention for
target-pipeline diagrams. The companion table below lists every pass
with its exact gate expression.

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | `defaultIRSimplificationOptions`; line 1621. |
| 2 | `validateUniformity` | [slang-ir-uniformity.cpp](../../../../source/slang/ir-passes/slang-ir-uniformity.cpp) | `getBoolOption(ValidateUniformity)` | |
| 3 | `fuseCallsToSaturatedCooperation` | [slang-ir-fuse-satcoop.cpp](../../../../source/slang/ir-passes/slang-ir-fuse-satcoop.cpp) | `!shouldPerformMinimumOptimizations` | |
| 4 | `checkAutodiffPatterns` | [slang-ir-check-differentiability.cpp](../../../../source/slang/ir-passes/slang-ir-check-differentiability.cpp) | `reqSet.autodiff` | |
| 5 | `diagnoseCircularConformances` | [slang-ir-any-value-inference.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-inference.cpp) | (always) | |
| 6 | `specializeModule` | [slang-ir-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-specialize.cpp) | `!isSpecializationDisabled()` | |
| 7 | `validateMutableGlobalVariableTypes` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | Direct call at line 1693, not a `SLANG_PASS`; returns `SLANG_FAIL` on failure. |
| 8 | `specializeHigherOrderParameters` | [slang-ir-defunctionalization.cpp](../../../../source/slang/ir-passes/slang-ir-defunctionalization.cpp) | `reqSet.higherOrderFunc` | |
| 9 | `finalizeAutoDiffPass` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `reqSet.autodiff` (line 1714) | Builds an `AutoDiffSharedContext` over the whole module; skipped when no autodiff IR is present. Exactly one of this row and the next runs. |
| 10 | `stripAutoDiffDecorations` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `!reqSet.autodiff` (the `else` arm at line 1718) | Still has to strip the `Export`/`HLSLExport`/`KeepAlive` pins that the core module's `[__AutoDiffBuiltin]` types (e.g. `NullDifferential`) carry, or the DCE two rows below could not drop them. |
| 11 | `lowerMatrixSwizzleStores` | [slang-ir-lower-matrix-swizzle-store.cpp](../../../../source/slang/ir-passes/slang-ir-lower-matrix-swizzle-store.cpp) | `reqSet.matrixSwizzleStore` | |
| 12 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | |
| 12a | `checkUnsupportedClassTypes` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 1733; returns `SLANG_FAIL` when the sink holds errors. A class instance exists only on host C++ targets, so any class type that survives dead-code elimination is an error on Metal. Capability checking can be off, and it does not see a class reached only through a struct field type. |
| 13 | `finalizeSpecialization` | [slang-ir-specialize.cpp](../../../../source/slang/ir-passes/slang-ir-specialize.cpp) | (always) | |
| 14 | `lowerDiffTypeInfoInsts` | [slang-ir-autodiff.cpp](../../../../source/slang/ir-passes/slang-ir-autodiff.cpp) | `reqSet.autodiff` | Direct call, not a `SLANG_PASS` (line 1745). |
| 15 | `lowerConditionalType` | [slang-ir-lower-conditional-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-conditional-type.cpp) | `reqSet.conditionalType` | |
| 16 | `lowerReinterpretOptional` | [slang-ir-lower-reinterpret.cpp](../../../../source/slang/ir-passes/slang-ir-lower-reinterpret.cpp) | `reqSet.optionalType` | |
| 16a | `checkSpecializedClassReferenceInitialization` | [slang-ir-check-class-reference-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-check-class-reference-initialization.cpp) | `reqSet.classReferenceCheck` | Line 1761; the flag is set by `kIROp_ClassDataType` / `kIROp_DeferredClassReferenceCheck`. Removes every `DeferredClassReferenceCheck` of the specialized code. |
| 17 | `checkForOptionalNoneUsage` | [slang-ir-check-optional-none-usage.cpp](../../../../source/slang/ir-passes/slang-ir-check-optional-none-usage.cpp) | `shouldRunNonEssentialValidation()` | |
| 18 | `lowerOptionalType` | [slang-ir-lower-optional-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-optional-type.cpp) | `reqSet.optionalType` | |
| 18a | `foldFieldwiseInitialization` | [slang-ir-fold-fieldwise-initialization.cpp](../../../../source/slang/ir-passes/slang-ir-fold-fieldwise-initialization.cpp) | `reqSet.classReferenceCheck` | Line 1783; runs after `lowerOptionalType`. Promotes a struct variable that holds class references and is assigned field by field to one `makeStruct` value. |
| 19 | `lowerResultType` | [slang-ir-lower-result-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-result-type.cpp) | `reqSet.resultType` | Runs **after** `lowerOptionalType`: depends on accurate `getAnyValueSize()` results, which requires Optional lowering first. |
| 20 | `detectUninitializedResources` | [slang-ir-detect-uninitialized-resources.cpp](../../../../source/slang/ir-passes/slang-ir-detect-uninitialized-resources.cpp) | (always) | Line 1838, after the second `calcRequiredLoweringPassSet` scan (line 1818). |
| 21 | `removeAvailableInDownstreamModuleDecorations` | [slang-ir-redundancy-removal.cpp](../../../../source/slang/ir-passes/slang-ir-redundancy-removal.cpp) | `removeAvailableInDownstreamIR` | |
| 22 | `checkForRecursiveTypes` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation()` | |
| 23 | `checkForRecursiveFunctions` | [slang-ir-check-recursion.cpp](../../../../source/slang/ir-passes/slang-ir-check-recursion.cpp) | `shouldRunNonEssentialValidation()` | |
| 24 | `checkForOutOfBoundAccess` | [slang-check-out-of-bound-access.cpp](../../../../source/slang/ir-passes/slang-check-out-of-bound-access.cpp) | `shouldRunNonEssentialValidation()` | |
| 25 | `checkForMissingReturns` | [slang-ir-missing-return.cpp](../../../../source/slang/ir-passes/slang-ir-missing-return.cpp) | `shouldRunNonEssentialValidation() && reqSet.missingReturn` | Nested inside the non-essential-validation block (lines 1845-1863). |
| 26 | `checkForInvalidShaderParameterType` | [slang-ir-check-shader-parameter-type.cpp](../../../../source/slang/ir-passes/slang-ir-check-shader-parameter-type.cpp) | `shouldRunNonEssentialValidation()` | |
| 27 | `inferAnyValueSizeWhereNecessary` | [slang-ir-any-value-inference.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-inference.cpp) | (always) | |
| 28 | `unpinWitnessTables` | [slang-ir-strip-legalization-insts.cpp](../../../../source/slang/ir-passes/slang-ir-strip-legalization-insts.cpp) | (always) | |
| 29 | `lowerSumVectorMatrixInsts` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `reqSet.sumVectorMatrix` | Static helper (line 1021); gated at line 1889. `kIROp_SumVectorElements` / `kIROp_SumMatrixElements` are produced only by the autodiff transpose pass reached through row 9, which runs before the second `calcRequiredLoweringPassSet` scan. |
| 30 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` | `fastIRSimplificationOptions`. |
| 31 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `minimalOptimization && reqSet.generics` | `else if` arm of the simplify gate (line 1896); replaces row 30 on the minimal-optimization path. |
| 32 | `lowerTaggedUnionTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.taggedUnion` | Line 1909. The one gate whose pass **feeds back into the flag set**: when the pass changes something, the call site sets `reqSet.reinterpret = true` (line 1912) so row 34 runs. |
| 33 | `lowerUntaggedUnionTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.untaggedUnion` | Line 1916. The flag is set by `kIROp_UntaggedUnionType`, `kIROp_NoneTypeElement`, and by every tagged-union opcode. |
| 34 | `lowerReinterpret` | [slang-ir-lower-reinterpret.cpp](../../../../source/slang/ir-passes/slang-ir-lower-reinterpret.cpp) | `reqSet.reinterpret` | |
| 35 | `lowerSequentialIDTagCasts` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | (always) | |
| 36 | `lowerTagInsts` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.tagOps` | Line 1923. |
| 37 | `lowerTagTypes` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | `reqSet.tagType` | Line 1925. |
| 38 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | |
| 39 | `lowerExistentials` | [slang-ir-lower-dynamic-dispatch-insts.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-dispatch-insts.cpp) | (always) | |
| 40 | `removeWeakUseInsts` | [slang-ir-redundancy-removal.cpp](../../../../source/slang/ir-passes/slang-ir-redundancy-removal.cpp) | (always) | |
| 41 | `performTypeInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | `!isCpuLikeTarget` (true for Metal) | |
| 42 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | Direct call at line 1956, not a `SLANG_PASS`; uses `fastIRSimplificationOptions.deadCodeElimOptions`. |
| 43 | `checkGetStringHashInsts` | [slang-ir-string-hash.cpp](../../../../source/slang/ir-passes/slang-ir-string-hash.cpp) | `!isCpuLikeTarget && shouldRunNonEssentialValidation()` | Line 1963. |
| 44 | `lowerTuples` | [slang-ir-lower-tuple-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-tuple-types.cpp) | (always) | |
| 45 | `expandAutodiffParameterContexts` | [slang-ir-expand-autodiff-parameter-contexts.cpp](../../../../source/slang/ir-passes/slang-ir-expand-autodiff-parameter-contexts.cpp) | `target == CUDASource \|\| isMetalTarget(target)` (line 1986) | Expands captured parameters after tuple lowering and before aggregate parameters are converted to references. |
| 46 | `generateAnyValueMarshallingFunctions` | [slang-ir-any-value-marshalling.cpp](../../../../source/slang/ir-passes/slang-ir-any-value-marshalling.cpp) | (always) | |
| 47 | `specializeStageSwitch` | [slang-ir-specialize-stage-switch.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-stage-switch.cpp) | `reqSet.specializeStageSwitch` | |
| 48 | `lowerCooperativeVectors` | [slang-ir-lower-coopvec.cpp](../../../../source/slang/ir-passes/slang-ir-lower-coopvec.cpp) | (always, Metal via `default` arm at line 2033) | |
| 49 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | (always) | |
| 50 | `applySparseConditionalConstantPropagation` | [slang-ir-sccp.cpp](../../../../source/slang/ir-passes/slang-ir-sccp.cpp) | `minimalOptimization` | Minimal-optimization arm (line 2043); cleans up dead branches revealed by force-inlining. |
| 51 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `minimalOptimization` | Paired with the SCCP pass (line 2055). |
| 52 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` | `else` arm (line 2057); `defaultIRSimplificationOptions`. |
| 53 | `threadSwitchOnConstantPhi` | [slang-ir-thread-switch-on-constant-phi.cpp](../../../../source/slang/ir-passes/slang-ir-thread-switch-on-constant-phi.cpp) | (always) | Line 2068. Registered outside the optimization-level branch so it runs at every level; when the switch selector is not yet a phi the pass finds nothing to thread. |
| 53a | `checkTargetDefinedConstantIntOps` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 2087, after a `validateIRModuleIfEnabled` checkpoint. Reports an integer operation that SCCP left unfolded because its result is target-defined (for example a shift count out of range); it runs before target legalization. |
| 53b | `checkUnevaluableConstExprInsts` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always) | Line 2092; stops the pipeline (`SLANG_FAIL`) when it reports an error, because later passes such as buffer element type lowering need the values of constant expressions, for example an array size of `1 << 32`. |
| 54 | `lowerAppendConsumeStructuredBuffers` | [slang-ir-lower-append-consume-structured-buffer.cpp](../../../../source/slang/ir-passes/slang-ir-lower-append-consume-structured-buffer.cpp) | `target != HLSL && reqSet.appendConsumeStructuredBuffer` | Line 2117. Only the front end produces `AppendStructuredBuffer` / `ConsumeStructuredBuffer`; a stale-true flag just makes the walk a no-op. |
| 55 | `lowerCombinedTextureSamplers` | [slang-ir-lower-combined-texture-sampler.cpp](../../../../source/slang/ir-passes/slang-ir-lower-combined-texture-sampler.cpp) | `reqSet.combinedTextureSamplers` (Metal arm) | Line 2134. |
| 56 | `addUserTypeHintDecorations` | [slang-ir-user-type-hint.cpp](../../../../source/slang/ir-passes/slang-ir-user-type-hint.cpp) | `getBoolOption(VulkanEmitReflection)` (line 2138) | Not target-gated; it has no Metal-specific behavior. |
| 57 | `legalizeEmptyArray` | [slang-ir-legalize-empty-array.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-empty-array.cpp) | (always) | |
| 58 | `legalizeVectorTypes` | [slang-ir-legalize-vector-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-vector-types.cpp) | (always) | |
| 59 | `inlineGlobalConstantsForLegalization` | [slang-ir-legalize-global-values.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-global-values.cpp) | `shouldLegalizeExistentialAndResourceTypes \|\| !targetCanEmitGlobalInitializer` (first operand is `true` for Metal) | The gate is at lines 2149-2152 and the pass takes `target`. `canTargetEmitGlobalInitializers` is false for CUDA and CPU kernel targets, so those inline global constants even when legalization is off; Metal can emit initializers. |
| 60 | `legalizeRayTracingPayloads` | [slang-ir-ray-tracing-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-ray-tracing-legalize.cpp) | `shouldLegalizeExistentialAndResourceTypes` | Line 2162; first pass in the legalization block. Gives empty ray/callable payloads physical storage at native interfaces before type legalization erases their logical values. |
| 61 | `lowerBufferElementTypeToStorageType` | [slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp) | `isMetalTarget` | Inside the existential/resource block at lines 2164-2180; `loweringPolicyKind = MetalParameterBlock`. **Metal-only first invocation.** |
| 62 | `legalizeExistentialTypeLayout` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `reqSet.existentialTypeLayout` | |
| 63 | `validateStructuredBufferResourceTypes` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | Direct call (line 2214). |
| 64 | `legalizeResourceTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | (always) | |
| 65 | `legalizeEmptyTypes` (Metal arm) | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `case Metal / MetalLib / MetalLibAssembly` (lines 2231-2238) | **Metal-only**; the `true` arm of `shouldLegalizeExistentialAndResourceTypes`. Runs again unconditionally later. |
| 66 | `legalizeEmptyTypes` (else path) | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | `!shouldLegalizeExistentialAndResourceTypes` | `else` branch (line 2246); the only pass on the false arm, which skips rows 59-65 and rejoins before `translateGlobalVaryingVar`. |
| 67 | `translateGlobalVaryingVar` | [slang-ir-translate-global-varying-var.cpp](../../../../source/slang/ir-passes/slang-ir-translate-global-varying-var.cpp) | `reqSet.globalVaryingVar` | Line 2252. Materializes input parameters and their assignments before the entry point is cloned. |
| 68 | `fixEntryPointCallsites` | [slang-ir-fix-entrypoint-callsite.cpp](../../../../source/slang/ir-passes/slang-ir-fix-entrypoint-callsite.cpp) | (always) | Line 2258. Separates launch functions from ordinary callees before initializers are injected. |
| 69 | `moveGlobalVarInitializationToEntryPoints` | [slang-ir-explicit-global-init.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-global-init.cpp) | (always) | Line 2264; returns `SLANG_FAIL` on errors. It is no longer reached through a fallthrough into the `ShaderLLVMIR` arm; Metal runs it here. |
| 70 | `legalizeResourceGlobalVars` | [slang-ir-legalize-resource-globals.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-resource-globals.cpp) | (always) | Line 2272; takes `targetCaps` and `shouldRunNonEssentialValidation()`. Replaces the storage of selected resource globals with locals and generated parameters before resource specialization. |
| 71 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | `minimalOptimization` (the `if` arm at line 2305) | `deadCodeEliminationOptions`. Exactly one of this row and the next runs. |
| 72 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` (the `else` arm at line 2307) | `fastIRSimplificationOptions`. |
| 73 | `lowerUntypedResourceHandleToUInt` | [slang-ir-lower-dynamic-resource-heap.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-resource-heap.cpp) | `reqSet.untypedResourceHandle` | Line 2317; defined at line 96 of the linked file. Guarantees no untyped `ResourceDescriptorHeap[i]` / `SamplerDescriptorHeap[j]` handle reaches emit; lowers any the peephole did not already collapse to its `uint` index. |
| 74 | `lowerDynamicResourceHeap` | [slang-ir-lower-dynamic-resource-heap.cpp](../../../../source/slang/ir-passes/slang-ir-lower-dynamic-resource-heap.cpp) | `reqSet.dynamicResourceHeap` | Line 2320. |
| 75 | `specializeResourceUsage` | [slang-ir-specialize-resources.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-resources.cpp) | (always) | |
| 76 | `specializeFuncsForBufferLoadArgs` | [slang-ir-specialize-buffer-load-arg.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-buffer-load-arg.cpp) | (always) | |
| 77 | `deferBufferLoad` | [slang-ir-defer-buffer-load.cpp](../../../../source/slang/ir-passes/slang-ir-defer-buffer-load.cpp) | (always) | |
| 78 | `specializeArrayParameters` | [slang-ir-specialize-arrays.cpp](../../../../source/slang/ir-passes/slang-ir-specialize-arrays.cpp) | (always) | Line 2345. |
| 79 | `checkStaticAssert` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Direct helper call (line 2351), not a `SLANG_PASS`; evaluates `static_assert` after specialization. |
| 80 | `wrapCBufferElementsForMetal` | [slang-ir-wrap-cbuffer-element.cpp](../../../../source/slang/ir-passes/slang-ir-wrap-cbuffer-element.cpp) | `target == Metal \|\| target == MetalLib` (line 2368) | **`MetalLibAssembly` is omitted from the case list.** Definition at line 127 of the linked file. |

Filtered out for Metal in this phase: the CUDA / PyTorch passes and
derivative-wrapper arm; the `legalizeNonVectorCompositeSelect` HLSL-only
arm (line 1796); the CPP/Host CPP COM-interface and DLL import/export
arms; the HostVM early return (with its own
`checkUnevaluableConstExprInsts`, line 2007);
`legalizeOptiXReportIntersectionsForCUDA`; the HLSL
`wrapStructuredBuffersOfMatrices` arm; `validateBarrierFlagsForHLSL`
(line 2099, `(target == HLSL || isD3DTarget) && reqSet.barrierFlagValidation`);
the `isCPUTargetViaLLVM` `lowerBufferElementTypeToStorageType` at line
2289 (policy `LLVM`), which is **not** one of Metal's three
invocations; and the ownership passes of the
`doesTargetSupportClassInstances` targets (`materializeTempScopes` and
`removeUnobservableKeepAliveMarkers` at lines 1977-1980, then
`insertExplicitOwnership`, `foldRetainRelease`, `expandAggregateOps`).

## Phase C: Metal legalization, lowering, phi elimination

Spans roughly lines 2382-3190 of `slang-emit.cpp`. Metal's
central legalizer is `legalizeIRForMetal` (line 2596, defined at
line 433 of
[slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp)).
In the parameter-handling switch at lines 2696-2717, Metal goes through
`undoParameterCopy` and then **falls through** to the
`ShaderLLVMIR / ShaderObjectCode / ShaderHostCallable` arm, which runs
`introduceExplicitGlobalContext`. `transformByValueParamsToBorrows` runs
later, at line 2864, after `legalizeMatrixTypes`.

```mermaid
flowchart TD
  babbGate{reqSet.byteAddressBuffer}
  lBABOps["legalizeByteAddressBufferOps<br/>(Metal options)"]
  vAO[validateAtomicOperations]
  rvirGate{reqSet.resolveVaryingInputRef}
  rvir[resolveVaryingInputRef]
  lIRMetal[legalizeIRForMetal]
  fNRI[floatNonUniformResourceIndex]
  lLAO[legalizeLogicalAndOr]
  lISub[legalizeImageSubscript]
  iMTF[insertMetalTextureFences]
  uPC[undoParameterCopy]
  iEGC[introduceExplicitGlobalContext]
  sLOI[stripLegalizationOnlyInstructions]
  vVAM[validateVectorsAndMatrices]
  dce7[eliminateDeadCode]
  lrcGate{reqSet.lateRequireCapability}
  pLRC[processLateRequireCapabilityInsts]
  cUV[cleanUpVoidType]
  bqGate{reqSet.bindingQuery}
  lBQ[lowerBindingQueries]
  meshGate{reqSet.meshOutput}
  lMO[legalizeMeshOutputTypes]
  bcGate{reqSet.bitcast}
  lBC[lowerBitCast]
  lBETST_def["lowerBufferElementTypeToStorageType<br/>(Metal policy)"]
  lMT[legalizeMatrixTypes]
  tPCRef[transformByValueParamsToBorrows]
  sASMetal[specializeAddressSpaceForMetal]
  pFI2[performForceInlining]
  eMB[eliminateMultiLevelBreak]
  s2dGate{"!minimalOptimization"}
  s2d[simplifyIR with removeTrivialSingleIterationLoops]
  lET2[legalizeEmptyTypes]
  cUV2[cleanUpVoidType]
  livenessStartGate{shouldTrackLiveness}
  lStart["LivenessUtil::addVariableRangeStarts"]
  ePhi["eliminatePhis (default options)"]
  livenessEndGate{shouldTrackLiveness}
  lEnd["LivenessUtil::addRangeEnds"]
  sNSIR[simplifyNonSSAIR]
  lBETSTmp["lowerBufferElementTypeToStorageType<br/>(MetalPointerLowering policy)"]
  pFI3[performForceInlining]
  ePhi2["eliminatePhis (LivenessMode::Disabled)"]
  sNSIR2[simplifyNonSSAIR]
  aVSC[applyVariableScopeCorrection]
  ccmGate{cooperative_matrix or cooperative_vector caps}
  cCM[collectCooperativeMetadata]
  uneGate{EmbedDownstreamIR}
  uNEI[unexportNonEmbeddableIR]
  cM[collectMetadata]
  cURL[checkUnsupportedResourceLocals]
  cuiGate{"!shouldPerformMinimumOptimizations"}
  cUI[checkUnsupportedInst]

  babbGate -->|true| lBABOps --> vAO
  babbGate -->|false| vAO
  vAO --> rvirGate
  rvirGate -->|true| rvir --> lIRMetal
  rvirGate -->|false| lIRMetal
  lIRMetal --> fNRI --> lLAO --> lISub --> iMTF --> uPC --> iEGC --> sLOI --> vVAM --> dce7 --> lrcGate
  lrcGate -->|true| pLRC --> cUV
  lrcGate -->|false| cUV
  cUV --> bqGate
  bqGate -->|true| lBQ --> meshGate
  bqGate -->|false| meshGate
  meshGate -->|true| lMO --> bcGate
  meshGate -->|false| bcGate
  bcGate -->|true| lBC --> lBETST_def
  bcGate -->|false| lBETST_def
  lBETST_def --> lMT --> tPCRef --> sASMetal --> pFI2 --> eMB --> s2dGate
  s2dGate -->|true| s2d --> lET2
  s2dGate -->|false| lET2
  lET2 --> cUV2 --> livenessStartGate
  livenessStartGate -->|true| lStart --> ePhi
  livenessStartGate -->|false| ePhi
  ePhi --> livenessEndGate
  livenessEndGate -->|true| lEnd --> sNSIR
  livenessEndGate -->|false| sNSIR
  sNSIR --> lBETSTmp --> pFI3 --> ePhi2 --> sNSIR2 --> aVSC --> ccmGate
  ccmGate -->|true| cCM --> uneGate
  ccmGate -->|false| uneGate
  uneGate -->|true| uNEI --> cM
  uneGate -->|false| cM
  cM --> cURL --> cuiGate
  cuiGate -->|true| cUI
```

`validateIRModuleIfEnabled` checkpoints, omitted from the nodes above, follow the shared fallthrough arm (line 2714), the post-switch block (2747), the GLSL-inlining block (2783), line 3063, the final check (3139), and `applyVariableScopeCorrection` (3150).

| # | Pass | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `legalizeByteAddressBufferOps` | [slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp) | `reqSet.byteAddressBuffer` | Line 2495. Metal options (lines 2441-2448): `scalarizeVectorLoadStore=true`, `treatGetEquivalentStructuredBufferAsGetThis=true`, `translateToStructuredBufferOps=false`, `lowerBasicTypeOps=true`. Only 4-byte word accesses reach emit: `MetalSourceEmitter::tryEmitInstExprImpl` renders `ByteAddressBufferLoad` as `as_type<T>(buf[(offset)>>2])` and `ByteAddressBufferStore` as `buf[(offset)>>2] = as_type<uint32_t>(v)` ([slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp) lines 947-975). |
| 2 | `validateAtomicOperations` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | `target != SPIRV && target != SPIRVAssembly` | Line 2519; `skipFuncParamValidation = true`. |
| 3 | `resolveVaryingInputRef` | [slang-ir-resolve-varying-input-ref.cpp](../../../../source/slang/ir-passes/slang-ir-resolve-varying-input-ref.cpp) | `reqSet.resolveVaryingInputRef` | Line 2557. |
| 4 | `legalizeIRForMetal` | [slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp) | (`Metal` / `MetalLib` / `MetalLibAssembly` arm at line 2592) | The central Metal legalizer; call at line 2596. |
| 5 | `floatNonUniformResourceIndex` | [slang-ir-float-non-uniform-resource-index.cpp](../../../../source/slang/ir-passes/slang-ir-float-non-uniform-resource-index.cpp) | `!isSPIRV(target)` (true for Metal, line 2634) | `NonUniformResourceIndexFloatMode::Textual`, which only repositions the `NonUniformResourceIndex` wrapper onto the index expression. Both `NonUniformResourceIndex(index)` ([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 15352-15353, with a second `[require(cpp_cuda_metal_wgsl)]`) and `nonuniform(handle)` on a `DescriptorHandle<T>` (same file, line 29954) use `kIROp_NonUniformResourceIndex`, which `CLikeSourceEmitter` emits as its operand (`slang-emit-c-like.cpp` line 2901). |
| 6 | `legalizeLogicalAndOr` | [slang-ir-legalize-binary-operator.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-binary-operator.cpp) | `isD3DTarget \|\| isKhronosTarget \|\| isWGPUTarget \|\| isMetalTarget` (lines 2639-2641) | True for Metal through `isMetalTarget`. |
| 7 | `legalizeImageSubscript` | [slang-ir-legalize-image-subscript.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-image-subscript.cpp) | (`MetalLibAssembly` / `MetalLib` / `Metal` / `GLSL` / `SPIRV` / `SPIRVAssembly` arm at lines 2648-2664) | Metal needs this because MSL uses Metal-specific texture access patterns. |
| 7a | `insertMetalTextureFences` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `isMetalTarget(targetRequest)` (line 2661) | Static helper (line 851), called at line 2662 right after row 7. Emits `kIROp_MetalTextureFence` before and after every `ImageStore` and texture atomic write to a texture that is not write-only, because MSL orders a thread's writes to an `access::read_write` texture against its later reads only after `fence()`. It runs after `legalizeImageSubscript` so that the read-modify-write sequences it creates are fenced too. |
| 8 | `undoParameterCopy` | [slang-ir-undo-param-copy.cpp](../../../../source/slang/ir-passes/slang-ir-undo-param-copy.cpp) | (`Metal` / CPP / CUDA arm at lines 2696-2703) | Only `CodeGenTarget::Metal` appears in the case list — `MetalLib` / `MetalLibAssembly` never reach `linkAndOptimizeIR`. |
| 9 | `introduceExplicitGlobalContext` | [slang-ir-explicit-global-context.cpp](../../../../source/slang/ir-passes/slang-ir-explicit-global-context.cpp) | (via `[[fallthrough]]` from the Metal arm into the ShaderLLVMIR arm at line 2709) | `target = Metal`. |
| 10 | `stripLegalizationOnlyInstructions` | [slang-ir-strip-legalization-insts.cpp](../../../../source/slang/ir-passes/slang-ir-strip-legalization-insts.cpp) | (always) | Line 2721. |
| 11 | `validateVectorsAndMatrices` | [slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp) | (always) | |
| 12 | `eliminateDeadCode` | [slang-ir-dce.cpp](../../../../source/slang/ir-passes/slang-ir-dce.cpp) | (always) | |
| 13 | `processLateRequireCapabilityInsts` | [slang-ir-late-require-capability.cpp](../../../../source/slang/ir-passes/slang-ir-late-require-capability.cpp) | `reqSet.lateRequireCapability` | Line 2772. Only the front end produces `kIROp_LateRequireCapability`, so skipping the pass when the flag is false drops no diagnostic. |
| 14 | `cleanUpVoidType` | [slang-ir-cleanup-void.cpp](../../../../source/slang/ir-passes/slang-ir-cleanup-void.cpp) | (always) | Line 2774; first of two invocations on the Metal path. |
| 15 | `lowerBindingQueries` | [slang-ir-lower-binding-query.cpp](../../../../source/slang/ir-passes/slang-ir-lower-binding-query.cpp) | `reqSet.bindingQuery` | |
| 16 | `legalizeMeshOutputTypes` | [slang-ir-legalize-mesh-outputs.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-mesh-outputs.cpp) | `reqSet.meshOutput` | |
| 17 | `lowerBitCast` | [slang-ir-lower-bit-cast.cpp](../../../../source/slang/ir-passes/slang-ir-lower-bit-cast.cpp) | `reqSet.bitcast` | |
| 18 | `lowerBufferElementTypeToStorageType` | [slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp) | (always) (line 2827) | The call is unconditional; `isMetalTarget` (lines 2821-2823) only selects `BufferElementTypeLoweringPolicyKind::Metal` for it. `loweringPolicyKind = Metal` (the `MetalBufferElementTypeLoweringPolicy`) lowers matrices in `device` buffers to arrays of `packed_T<N>` (`IRMetalPackedVectorType`, catalogued on [../ir-reference/types.md](../ir-reference/types.md)) using Metal's natural scalar-aligned layout. |
| 19 | `legalizeMatrixTypes` | [slang-ir-legalize-matrix-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-matrix-types.cpp) | (always) | Line 2853; this pass was previously listed in Phase B. |
| 20 | `transformByValueParamsToBorrows` | [slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp) | `(isCPUTarget && !isCPUTargetViaLLVM) \|\| isCUDATarget \|\| isMetalTarget` (lines 2862-2864) | Takes `targetRequest` and the sink. Turns by-value struct and array `in` parameters of ordinary functions into `borrow in` parameters. The CUDA-only extension for entry-point uniforms does not apply to Metal. |
| 21 | `specializeAddressSpaceForMetal` | [slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp) | `isMetalTarget` (line 2881) | Call at line 2883. |
| 22 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | (always) | Line 2911. |
| 23 | `eliminateMultiLevelBreak` | [slang-ir-eliminate-multilevel-break.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-multilevel-break.cpp) | (always) | |
| 24 | `simplifyIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `!minimalOptimization` | With `removeTrivialSingleIterationLoops = true`. |
| 25 | `legalizeEmptyTypes` | [slang-ir-legalize-types.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-types.cpp) | (always; for AD 2.0) | Second invocation (line 2944); first ran in Phase B. |
| 26 | `cleanUpVoidType` | [slang-ir-cleanup-void.cpp](../../../../source/slang/ir-passes/slang-ir-cleanup-void.cpp) | (always) | Second invocation (line 2950); removes void placeholders that row 25 can introduce. |
| 27 | `LivenessUtil::addVariableRangeStarts` | [slang-ir-liveness.cpp](../../../../source/slang/ir-passes/slang-ir-liveness.cpp) | `codeGenContext->shouldTrackLiveness()` | Inserts `IRLiveRangeStart` markers immediately before `eliminatePhis` ([slang-emit.cpp line 2990](../../../../source/slang/slang-emit.cpp)). |
| 28 | `eliminatePhis` | [slang-ir-eliminate-phis.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-phis.cpp) | (always) | Line 3021; **default options** (`preserveScalarAndCompositePhis = false`, `useRegisterAllocation = true`). |
| 29 | `LivenessUtil::addRangeEnds` | [slang-ir-liveness.cpp](../../../../source/slang/ir-passes/slang-ir-liveness.cpp) | `codeGenContext->shouldTrackLiveness()` | Inserts `IRLiveRangeEnd` markers after phi elimination. |
| 30 | `simplifyNonSSAIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | Line 3066. |
| 31 | `lowerBufferElementTypeToStorageType` | [slang-ir-lower-buffer-element-type.cpp](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.cpp) | `isMetalTarget` (line 3097) | **Metal-only late block** (lines 3097-3133). `loweringPolicyKind = MetalPointerLowering`; converts pointer fields to `UIntPtr`. |
| 32 | `performForceInlining` | [slang-ir-inline.cpp](../../../../source/slang/ir-passes/slang-ir-inline.cpp) | `isMetalTarget` (inside the block at line 3097) | Line 3110. Materializes the `[ForceInline]` pack/unpack helpers created by row 31. |
| 33 | `eliminatePhis` | [slang-ir-eliminate-phis.cpp](../../../../source/slang/ir-passes/slang-ir-eliminate-phis.cpp) | `isMetalTarget` (inside the block at line 3097) | Line 3123; second invocation; `LivenessMode::Disabled`, default options; removes phis introduced by the array pack/unpack loops. |
| 34 | `simplifyNonSSAIR` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | `isMetalTarget` (inside the block at line 3097) | Line 3132; second invocation; `fastIRSimplificationOptions`; leaves IR non-SSA for emit. |
| 35 | `applyVariableScopeCorrection` | [slang-ir-variable-scope-correction.cpp](../../../../source/slang/ir-passes/slang-ir-variable-scope-correction.cpp) | `target != SPIRV && target != SPIRVAssembly` (line 3141) | Call at line 3149. |
| 36 | `collectCooperativeMetadata` | [slang-ir-metadata.cpp](../../../../source/slang/ir-passes/slang-ir-metadata.cpp) | `targetCaps implies cooperative_matrix or cooperative_vector` | Line 3163. |
| 37 | `unexportNonEmbeddableIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | `EmbedDownstreamIR` | Line 3169. |
| 38 | `collectMetadata` | [slang-ir-metadata.cpp](../../../../source/slang/ir-passes/slang-ir-metadata.cpp) | (always) | Takes `targetProgram` (line 3182). When `targetCaps` implies `descriptor_handle`, `linkAndOptimizeIR` first forces `targetProgram->getOrCreateLayout(sink)` (line 3178) so the layout exists before metadata collection. |
| 39 | `checkUnsupportedResourceLocals` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | (always; the pass itself returns early unless the target is compiled D3D or Metal) | Line 3186. Validates resource-typed locals after every pass that can create mutable storage, using Metal storage rules for Metal; it runs even in minimum-optimization mode. |
| 40 | `checkUnsupportedInst` | [slang-ir-check-unsupported-inst.cpp](../../../../source/slang/ir-passes/slang-ir-check-unsupported-inst.cpp) | `!shouldPerformMinimumOptimizations()` | Line 3190. |

Filtered out for Metal in this phase: `lowerCPUResourceTypes`
(CPU LLVM only); `synthesizeActiveMask` (CUDA only);
`resolveTextureFormat` (GLSL / SPIR-V / WGSL only);
`legalizeEntryPointsForGLSL` (GLSL/SPIR-V only);
`legalizeEntryPointVaryingParamsForCPU` /
`legalizeEntryPointVaryingParamsForCUDA` / `legalizeIRForWGSL`
(their respective targets); `legalizeDynamicResourcesForGLSL`
(Khronos only);
`performGLSLResourceReturnFunctionInlining`
(Khronos only, line 2781); `legalizeConstantBufferLoadForGLSL` /
`legalizeDispatchMeshPayloadForGLSL` (GLSL/SPIR-V only);
`legalizeUniformBufferLoad` / `invertYOfPositionOutput` /
`rcpWOfPositionInput` (Khronos / HLSL only); `lowerCopyLogical`
(GLSL only);
`legalizeArrayReturnType` (`!isMetalTarget && !isSPIRV` excludes
Metal, line 2870); `specializeFuncsForBufferLoadArgs` second
invocation (SPIR-V direct emit only); `lowerImmutableOrAlignedBufferLoadForCUDA`
(CUDA only); `performIntrinsicFunctionInlining` and
`eliminateUndefinedOpaqueHandles` (SPIR-V direct emit only);
`constructSSA` in the minimum-optimization arm (direct SPIR-V only);
`validateGroupSharedParamsForHLSL` (D3D only);
`legalizeModesOfNonCopyableOpaqueTypedParamsForGLSL` (via-GLSL
only); `applyGLSLLiveness` (Khronos only);
`replaceLocationIntrinsicsWithRaytracingObject` (SPIR-V only);
`removeRawDefaultConstructors` (SPIR-V direct emit and CPU via LLVM
only); `convertEntryPointPtrParamsToRawPtrs` (CPP only).

## Phase D: Metal emit and downstream tools

Phase D begins immediately after `linkAndOptimizeIR` returns to
`emitEntryPointsSourceFromIR`. The `MetalSourceEmitter`
(constructed at line 3297 of `slang-emit.cpp`) walks the IR and
produces Metal text. `MetalSourceEmitter::emitFuncParamLayoutImpl`
(line 171 of
[slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp))
unwraps `IRDescriptorHandleType` (through `unwrapDescriptorHandle`, line
138) before the per-resource-kind attribute selection (see
[`DescriptorHandle<T>` parameter-binding emission](#descriptorhandlet-parameter-binding-emission)),
and for an unlayout-decorated parameter that carries a
`TargetSystemValueDecoration` it falls through to `maybeEmitSystemSemantic`,
which emits the `[[color(N)]]` attribute for the fragment parameters
synthesized by `legalizeSubpassInputsForMetal`.
`MetalSourceEmitter::emitSimpleTypeImpl` (line 1276) renders the
`kIROp_MetalPackedVectorType` introduced by the Phase-C `Metal`
buffer-element policy as MSL `packed_T<N>` (e.g. `packed_float3`)
at line 1335. `tryEmitInstStmtImpl` (line 422) rejects any
surviving `kIROp_SubpassLoad`
with `SLANG_DIAGNOSE_UNEXPECTED("SubpassLoad should have been
lowered before Metal emission")` at line 460 (and again in
`tryEmitInstExprImpl` at line 1110) — by the time emit
runs, every `SubpassLoad` should already have been replaced by the
lowering pass above.

Four emitter behaviors change what valid Slang produces on Metal:

- **`printf` becomes MSL shader logging.** `tryEmitInstExprImpl`
  handles `kIROp_Printf` at line 924 by emitting `os_log_default.log(...)`
  and pulling in `<metal_logging>` through
  `ensurePrelude(kMetalBuiltinPreludeLogging)` (defined at line 85 of
  [slang-emit-metal-prelude.cpp](../../../../source/slang/emission/slang-emit-metal-prelude.cpp)),
  on demand because the header exists only from MSL 3.2. The emitter
  records the requirement on the shared `MetalExtensionTracker`
  ([slang-emit-metal.h](../../../../source/slang/emission/slang-emit-metal.h)
  line 9) via `requireMetalLanguageVersion(SemanticVersion(3, 2))` and
  `requireLogging()`. It gets the tracker from
  `codeGenContext->getExtensionTracker()` so the downstream compile step can
  read it back. The capability atom `metallib_3_2` is defined in
  [slang-capabilities.capdef](../../../../source/slang/slang-capabilities.capdef).
- **`precise` is dropped with a warning.**
  `MetalSourceEmitter::emitTempModifiers` (line 247) overrides
  `CLikeSourceEmitter::emitTempModifiers`
  ([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
  line 4845) because the Metal compiler rejects the HLSL/GLSL `precise`
  keyword. For an `IRPreciseDecoration` it reports
  `Diagnostics::PreciseQualifierUnsupportedOnTarget` (warning `56005`, in
  [slang-diagnostics.lua](../../../../source/slang/slang-diagnostics.lua))
  and emits nothing.
- **Half and float literals get an explicit suffix.**
  `MetalSourceEmitter::emitSimpleValueImpl` (line 1208) appends `h` for
  `BaseType::Half` and `f` for `BaseType::Float` to finite literals,
  because MSL otherwise types a bare decimal as `double` and breaks
  constructs such as `as_type<ushort>(h)`. Non-finite literals stay bare,
  spelled as divisions (`(0.0 / 0.0)`, `(1.0 / 0.0)`, `(-1.0 / 0.0)`, lines
  1216-1231). `double` is not an emittable Metal type: the `fp64` capability
  excludes Metal, so an entry-point-reachable `double` is rejected by capability
  checking (`E36107`) before emit. `emitSimpleTypeImpl` answers
  `kIROp_DoubleType` with `SLANG_UNEXPECTED("'double' type emitted")`
  (line 1322) as a backstop for a `double` that bypasses checking.
- **Texture writes are fenced.** `insertMetalTextureFences` (Phase C row
  7a) puts a `kIROp_MetalTextureFence` before and after each write to a
  readable texture. `tryEmitInstExprImpl` (line 1046) renders it as
  `_slang_textureFence(tex)` and pulls in `kMetalBuiltinPreludeTextureFence`
  ([slang-emit-metal-prelude.cpp](../../../../source/slang/emission/slang-emit-metal-prelude.cpp)
  line 92). The helper takes the texture by value because MSL declares
  `fence()` as a non-const member, and a texture in a parameter block is
  reached through a `constant` pointer.

The bare `Metal` target stops at this text artifact, unless the user passes
`-validate-with-downstream-compiler`. `MetalLib` and `MetalLibAssembly`
continue to Apple's tools; see
[Downstream Apple `metal` compiler](#downstream-apple-metal-compiler) and
`_emitEntryPoints` in
[slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp).

```mermaid
flowchart TD
  ent[emitEntryPointsSourceFromIR]
  newEmit[new MetalSourceEmitter]
  linkOpt2["linkAndOptimizeIR (Phases A-C)"]
  simpForEmit[simplifyForEmit]
  emitModule[sourceEmitter->emitModule]
  textOut[Metal text]
  artifact["wrap text as IArtifact"]
  libGate{"target?"}
  metalCC["(downstream) Apple metal compiler (MetalC)"]
  objdump["(downstream) metal-objdump --disassemble"]
  lib[".metallib"]
  done[final artifact]

  ent --> newEmit --> linkOpt2 --> simpForEmit --> emitModule --> textOut --> artifact --> libGate
  libGate -->|Metal| done
  libGate -->|MetalLib| metalCC --> done
  libGate -->|MetalLibAssembly| metalCC --> lib --> objdump --> done
```

| # | Pass / step | File | Gate | Notes |
| --- | --- | --- | --- | --- |
| 1 | `emitEntryPointsSourceFromIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (entry point) | |
| 2 | `new MetalSourceEmitter` | [slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp) | `case SourceLanguage::Metal` | Constructed at line 3297; takes its `MetalExtensionTracker` from `codeGenContext->getExtensionTracker()` rather than allocating its own. |
| 3 | `sourceEmitter->init` | [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) | (always) | |
| 4 | `linkAndOptimizeIR` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Runs Phases A-C. |
| 5 | `simplifyForEmit` | [slang-ir-ssa-simplification.cpp](../../../../source/slang/ir-passes/slang-ir-ssa-simplification.cpp) | (always) | |
| 6 | `sourceEmitter->emitModule` | [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) (+ overrides in `slang-emit-metal.cpp`) | (always) | Walks IR and writes Metal text; Metal prelude comes from `slang-emit-metal-prelude.cpp`. |
| 7 | wrap text as `IArtifact` | [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) | (always) | Inside `emitEntryPointsSourceFromIR` (lines 3417-3431): front matter, prelude and module text are concatenated and wrapped with `ArtifactUtil::createArtifactForCompileTarget`, with the post-emit metadata attached. `createArtifactFromIR` (line 3763) belongs to the direct SPIR-V path and is not used for Metal. |
| 8 | `compile` (Apple `metal`, `MetalC`) | (downstream) | `target == MetalLib \|\| target == MetalLibAssembly` | `Metal` → `MetalLib` transition; compiles the Metal text into a `.metallib`. Command-line construction lives in [slang-gcc-compiler-util.cpp](../../../../source/compiler-core/slang-gcc-compiler-util.cpp) lines 970-994 — see [Downstream Apple `metal` compiler](#downstream-apple-metal-compiler) for the `-std=metal*` / `-fmetal-enable-logging` selection. |
| 8a | `validateEmittedSourceWithDownstream` | [slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp) | `shouldValidateWithDownstreamCompiler()` (`-validate-with-downstream-compiler`) | Called from `CodeGenContext::emitEntryPoints` (lines 1437-1439) after the Metal text exists; defined at line 1277. Maps `Metal` to `MetalLib`, finds the compiler with `findDownstreamCompiler`, and runs `compileSourceWithDownstream` on the already emitted text, so the IR passes do not run again. The binary result is discarded and compile errors fail the request. |
| 9 | `metal-objdump --disassemble` | [slang-metal-compiler.cpp](../../../../source/compiler-core/slang-metal-compiler.cpp) | `target == MetalLibAssembly` | `MetalLib` → `MetalLibAssembly` transition; disassembles the intermediate `.metallib`. |

### Entry-point shape

Two emitter decisions shape every Metal signature.
`CLikeSourceEmitter::maybeMakeEntryPointNameValid`
([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
lines 1133-1147) renames an entry point named exactly `main` on Metal (and
on CPU / CUDA) to `main_0` through `_generateUniqueName`, and reports
`Diagnostics::MainEntryPointRenamed` (warning `40100`).

`MetalSourceEmitter::emitEntryPointAttributesImpl`
([slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp)
lines 270-331) writes the stage attribute: `[[vertex]]`, `[[fragment]]`,
`[[kernel]]`, `[[mesh]]`, or `[[object]]`; any other stage is a
`SLANG_ABORT_COMPILATION("unsupported stage.")`. The HLSL
`[numthreads(X,Y,Z)]` attribute is *not* emitted, because Metal takes the
threadgroup size from the dispatch call. It reappears only when `targetCaps`
implies `metallib_4_0`: the compute, mesh, and amplification arms then prefix
the stage attribute with `[[required_threads_per_threadgroup(X, Y, Z)]]`
built from `getComputeThreadGroupSize`. A compute entry point emits as
`[[kernel]] void main_0(...)` at the default language version.

### Resource-type spellings

`emitSimpleTypeImpl` and its `_emitHLSLTextureType` helper
([slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp)
lines 58-136 and 1276-1583) map Slang's resource types onto MSL
spellings, and `emitFuncParamLayoutImpl` (lines 171-245) picks the
attribute from the layout's resource kind, applying it only when
the parameter's type matches that kind.

In the table, `T` in an emitted MSL spelling means the **scalar
component** of the element type: `Texture2D<float4>` emits as
`texture2d<float, access::sample>`.

| Slang type | Emitted MSL | Attribute |
| --- | --- | --- |
| `Texture1D` / `Texture2D` / `Texture3D` / `TextureCube` | `texture1d` / `texture2d` / `texture3d` / `texturecube`, each `<T, access::sample>` — e.g. `Texture2D<float4>` becomes `texture2d<float, access::sample>` | `[[texture(N)]]` |
| `Texture2DMS<T>`, `Texture2DArray<T>` | the same stem plus `_ms` and/or `_array`, in that order — e.g. `texture2d_ms_array<T, ...>` | `[[texture(N)]]` |
| `RWTexture*<T>` (also the append / consume / feedback / rasterizer-ordered access modes) | the same stem with `access::read_write`; a write-only access mode gives `access::write` | `[[texture(N)]]` |
| a shadow / comparison texture | the `texture` prefix becomes `depth` — e.g. `depth2d<T, access::sample>` | `[[texture(N)]]` |
| `Buffer<T>` (`IRTextureBufferType`) | `texture_buffer<T>`; a read-access texture buffer or multisampled texture takes `access::read` rather than `access::sample` | `[[texture(N)]]` |
| `StructuredBuffer<T>` / `RWStructuredBuffer<T>` | `const T device*` / `T device*` (a read-only buffer is a `const` pointer so Metal knows the shader never writes it) | `[[buffer(N)]]` |
| `ByteAddressBuffer` and its RW / rasterizer-ordered forms | `const uint32_t device*` for the read-only forms (including the unsized ones), `uint32_t device*` otherwise | `[[buffer(N)]]` |
| `ConstantBuffer<T>` / `ParameterBlock<T>` | `T constant*` | `[[buffer(N)]]` |
| `RaytracingAccelerationStructure` | `metal::raytracing::acceleration_structure<metal::raytracing::instancing>` | `[[buffer(N)]]` |
| `SamplerState` / `SamplerComparisonState` | `sampler` | `[[sampler(N)]]` |
| `RayQuery` | `raytracing::intersection_query<raytracing::triangle_data, raytracing::instancing>` | — |

A temporary that holds an address into a read-only buffer must also
point to `const`, or Metal rejects its initialization:
`MetalSourceEmitter::emitTempModifiers` (line 247) emits `const ` for
such a temporary, found by `isAddressIntoReadOnlyBuffer` (line 148).

`LayoutResourceKind::VaryingInput` and `MetalPayload` put
`[[stage_in]]` and `[[payload]]` on the parameter instead of a
numbered slot.

For `[[texture(N)]]` and `[[sampler(N)]]`, `emitFuncParamLayoutImpl`
tests the element type of a fixed-size array parameter (one sized
array level, with `DescriptorHandle` unwrapped), so an array of
textures or samplers takes the attribute with its base slot. Nested
and unsized arrays get no attribute. For `[[buffer(N)]]` it tests
the whole parameter type, so an array of buffers is left unbound
(source comment at lines 211-213 cites issue #12291).

The `depth*` spelling does not come from declaring a depth texture. Only
`depth2d` offers `sample_compare`, so a `SampleCmp*` on an ordinary
`Texture2D` goes through the `MetalCastToDepthTexture` opcode, which
`tryEmitInstStmtImpl` renders as a depth-type local initialized through a
`thread*` cast (lines 676-691).

## Conditional gates

### `requiredLoweringPassSet.*` flags

Every flag below is a `bool` on `RequiredLoweringPassSet`
([slang-code-gen.h](../../../../source/slang/slang-code-gen.h)
lines 52-101). The struct declares 42 flags at `source_commit`; the
37 listed here gate at least one pass on the Metal path, and the
other five are called out underneath.

| Gate | Passes it controls |
| --- | --- |
| `assumeAddress` | `validateAndRemoveAssumeAddress` (Phase A). |
| `debugInfo` | `stripDebugInfo` (Phase A) with `DebugInfoLevel::None`. |
| `glslSSBO` | `lowerGLSLShaderStorageBufferObjectsToStructuredBuffers` (Phase A) — fires for Metal (non-Khronos). |
| `globalVaryingVar` | `translateGlobalVaryingVar` (Phase B). |
| `resolveVaryingInputRef` | `resolveVaryingInputRef`. |
| `bindExistential` | `bindExistentialSlots`. |
| `coverageTracing` | `instrumentCoverage` and `finalizeCoverageInstrumentationMetadata` (Phase A). |
| `lValueCast` | `lowerLValueCast` (Phase A). |
| `unresolvedMatrixLayout` | `specializeMatrixLayout` (Phase A). |
| `generateOrMapComposite` | `lowerGenerateAndMapComposite` (Phase A). |
| `classReferenceCheck` | `checkSpecializedClassReferenceInitialization` and `foldFieldwiseInitialization` (Phase B). |
| `enumType` | `lowerEnumType`. |
| `autodiff` | `checkAutodiffPatterns`; `finalizeAutoDiffPass` (whose `else` arm runs `stripAutoDiffDecorations`); `lowerDiffTypeInfoInsts`. |
| `higherOrderFunc` | `specializeHigherOrderParameters`. |
| `matrixSwizzleStore` | `lowerMatrixSwizzleStores`. |
| `resultType` | `lowerResultType`. |
| `conditionalType` | `lowerConditionalType`. |
| `optionalType` | `lowerReinterpretOptional`, `lowerOptionalType`. |
| `missingReturn` | `checkForMissingReturns`, nested under `shouldRunNonEssentialValidation()`. |
| `sumVectorMatrix` | `lowerSumVectorMatrixInsts`. |
| `generics` | The `eliminateDeadCode` that replaces `simplifyIR` on the minimal-optimization path (Phase B row 31). |
| `taggedUnion` | `lowerTaggedUnionTypes`. |
| `untaggedUnion` | `lowerUntaggedUnionTypes`. |
| `tagOps` | `lowerTagInsts`. |
| `tagType` | `lowerTagTypes`. |
| `reinterpret` | `lowerReinterpret`. Uniquely, this flag can be **set during** the pipeline: `lowerTaggedUnionTypes` sets it when it reports a change. |
| `specializeStageSwitch` | `specializeStageSwitch`. |
| `appendConsumeStructuredBuffer` | `lowerAppendConsumeStructuredBuffers` (together with `target != HLSL`). |
| `existentialTypeLayout` | `legalizeExistentialTypeLayout`. |
| `combinedTextureSamplers` | `lowerCombinedTextureSamplers`. |
| `untypedResourceHandle` | `lowerUntypedResourceHandleToUInt`. |
| `dynamicResourceHeap` | `lowerDynamicResourceHeap`. |
| `byteAddressBuffer` | `legalizeByteAddressBufferOps`. |
| `lateRequireCapability` | `processLateRequireCapabilityInsts` (Phase C). |
| `bindingQuery` | `lowerBindingQueries`. |
| `meshOutput` | `legalizeMeshOutputTypes`. |
| `bitcast` | `lowerBitCast`. |
| `shouldLegalizeExistentialAndResourceTypes` (`options`) | Branch at line 2155 (also admits `!targetCanEmitGlobalInitializer` for `inlineGlobalConstantsForLegalization`): `legalizeRayTracingPayloads`, `lowerBufferElementTypeToStorageType` (Metal policy), `legalizeExistentialTypeLayout`, `validateStructuredBufferResourceTypes`, `legalizeResourceTypes`, the Metal `legalizeEmptyTypes` arm; the false arm runs only `legalizeEmptyTypes`. Also gates `inlineGlobalConstantsForLegalization`. |
| `shouldEmitSeparateDebugInfo()` | Emit `IRBuildIdentifier`. |
| `getBoolOption(ValidateUniformity)` | `validateUniformity`. |
| `getBoolOption(PreserveParameters)` | DCE keep-alive option. |
| `getBoolOption(EmbedDownstreamIR)` | `unexportNonEmbeddableIR`. |
| `getBoolOption(EnableExperimentalPasses)` | (would gate `introduceExplicitGlobalContext` for SPIR-V; **Metal already runs the pass via fallthrough**). |
| `getBoolOption(VulkanEmitReflection)` | `addUserTypeHintDecorations` (Phase B, line 2138). Not target-gated, so technically reachable on a Metal compile. |
| `TraceCoverageCounterByteWidth` / `TraceCoverageBoolean` | Configure `instrumentCoverage`; Metal caps the counter width (see below). |
| `getBoolOption(ValidateWithDownstreamCompiler)` | `CodeGenContext::shouldValidateWithDownstreamCompiler()` (line 1550 of [slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp)) makes `emitEntryPoints` compile the emitted Metal text to a `.metallib` after emission (Phase D row 8a). |
| `shouldRunNonEssentialValidation()` | `checkForOptionalNoneUsage`, `checkForRecursive*`, `checkForOutOfBoundAccess`, `checkForInvalidShaderParameterType`, `checkForMissingReturns` (with `reqSet.missingReturn`), `checkGetStringHashInsts`. |
| `shouldPerformMinimumOptimizations()` | Gates `fuseCallsToSaturatedCooperation` and `checkUnsupportedInst`. `checkUnsupportedResourceLocals` is not gated by it. |
| `fastIRSimplificationOptions.minimalOptimization` | Selects between full `simplifyIR` and minimal SCCP+DCE. |
| `!codeGenContext->isSpecializationDisabled()` | `specializeModule`. |
| `codeGenContext->shouldTrackLiveness()` | `LivenessUtil::addVariableRangeStarts/addRangeEnds`. |
| `codeGenContext->removeAvailableInDownstreamIR` | `removeAvailableInDownstreamModuleDecorations`. |
| `targetCaps` implies `cooperative_matrix` or `cooperative_vector` | `collectCooperativeMetadata`. Metal supports cooperative matrices under specific extensions. |

Flags that **never gate a Metal pass**: `nonVectorCompositeSelect` (HLSL),
`derivativePyBindWrapper` (PyTorch), `dynamicResource` (Khronos),
`barrierFlagValidation` (HLSL / D3D), and `rayTracingLocationOperand`
(SPIR-V direct emit).

Metal-specific runtime predicates (gate, where evaluated, effect):

| Gate | Where evaluated | Effect |
| --- | --- | --- |
| `isMetalTarget(targetRequest)` | Multiple sites (lines 1454, 1986 (`isMetalTarget(target)`), 2164, 2640, 2661, 2821, 2863, 2870, 2881, 3097) | Selects the Metal arms: the coverage counter-width cap, `expandAutodiffParameterContexts`, the three `lowerBufferElementTypeToStorageType` policies, `legalizeLogicalAndOr`, `insertMetalTextureFences`, `transformByValueParamsToBorrows`, no `legalizeArrayReturnType`, `specializeAddressSpaceForMetal`, and the late pointer-lowering block. |
| `target == Metal / MetalLib` (lines 2368-2369) | `wrapCBufferElementsForMetal` switch | Fires for every Metal output: `linkAndOptimizeIR` always sees `CodeGenTarget::Metal` (see Phase B). |
| `target == Metal` (line 2696) | The `undoParameterCopy` / fallthrough arm | Naming only bare `Metal` is sufficient because `MetalLib` / `MetalLibAssembly` never reach `linkAndOptimizeIR`. |
| `MetalExtensionTracker::getRequiredMetalLanguageVersion()` / `getRequiresLogging()` | `CodeGenContext` → downstream `MetalC` options ([slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp) lines 822-839) | Emitter-driven, not IR-driven: what the Metal emitter actually emitted decides the `-std=metal*` and `-fmetal-enable-logging` flags. |
| `target == MetalLib / MetalLibAssembly` | Downstream compile | Triggers the Apple `metal` compile to `.metallib`; `MetalLibAssembly` also runs `metal-objdump`. |

## Loops in the pipeline

Metal has **no iterative passes** in `linkAndOptimizeIR`: no pass runs
inside a fixed-point loop, in contrast to SPIR-V's
`simplifyIRForSpirvLegalization`. The `legalizeIRForMetal` driver is
single-pass: the only loops in
[slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp)
are `for` loops that walk instruction and field lists once.

Two passes run twice on the Metal path, as distinct call sites:
`eliminatePhis` (Phase C rows 28 and 33) and `simplifyNonSSAIR` (rows 30
and 34), because the late `MetalPointerLowering` block introduces new
phis. `legalizeEmptyTypes`, `cleanUpVoidType`, and
`lowerBufferElementTypeToStorageType` also appear more than once; see
their callouts below.

## Notable passes

### `legalizeIRForMetal`

The single Metal-only legalization driver, defined at line 433
of
[slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp).
It calls `legalizeFuncBody` on each function, then runs
`legalizeSubpassInputsForMetal`,
`legalizeEntryPointVaryingParamsForMetal`, and a recursive
`processInst` walk over the module. It performs:

- **Subpass-input lowering for frame-buffer fetch** via
  `legalizeSubpassInputsForMetal`. Each `IRGlobalParam` of type
  `IRSubpassInputType` becomes an entry-point fragment parameter with a
  `[[color(N)]]` decoration (`N` is the `InputAttachmentIndex`), and every
  `kIROp_SubpassLoad` use is rewritten to that parameter. A subpass-input
  global that no fragment entry point reaches produces
  `Diagnostics::SubpassInputUsedOutsideEntryPoint` (line 325), as does a
  use with no lowered parameter (line 391) and a user that is not a
  `SubpassLoad` (line 416); multisampled loads produce
  `Diagnostics::MultisampledSubpassInputNotSupportedOnMetal` (line 408).
  The first is defence in depth: `SubpassLoad` carries
  `[require(glsl_hlsl_metal_spirv, subpass)]`
  ([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang)
  lines 24455-24456 and 24467) and `subpass` is fragment-only, so the
  capability check rejects a non-fragment use (`error 36107`) first.
- Entry-point varying-param legalization via
  `legalizeEntryPointVaryingParamsForMetal` (line 5558 of
  [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp)).
  Metal models stage outputs as fields of the entry point's return
  struct, so a pointer-typed `out` / `inout` parameter cannot survive to
  emit. `legalizeShaderOutputParamsForMetal` (line 5512) rewrites those
  parameters into a return struct and builds a wrapper that becomes the
  new entry point; `wrapReturnValueInStruct` / `fixFieldSemanticsOfFlatStruct`
  then map each field's semantic to the Metal attribute (`SV_Target` to
  `[[color(N)]]`).

  The dispatch at lines 5575-5576 calls the function for **both**
  `Stage::Vertex` and `Stage::Fragment`, because a fragment that writes
  its color through `out float4 : SV_Target` otherwise reached emit as a
  pointer with an unmapped address space ("Unknown addressspace
  encountered"). An `out` / `inout` parameter triggers the lowering on
  either stage, but a by-value struct return triggers it only for vertex:
  re-wrapping a fragment that already returns by value would strip the
  field semantics. The fragment result is a synthesized struct, for example
  `struct main_Result_0 { float4 color_0 [[color(0)]]; };` (see
  [Entry-point shape](#entry-point-shape)).

  Global `uniform` params hoisted in Phase A carry an
  `IREntryPointParamDecoration` naming the *original* function, so the
  wrapper swap calls `retargetEntryPointParamDecorations` (line 5487,
  called at line 5539). Without it, `introduceExplicitGlobalContext`
  drops the uniform and a `uniform T*` parameter gets no `[[buffer(N)]]`
  argument.
- It then constructs a `LegalizeMetalEntryPointContext` (class at line 4358
  of the same file) and calls `legalizeEntryPoints`; that context assigns
  Metal system-value names such as `position` and the `color(N)`
  decoration. It legalizes `SV_GroupIndex` after every other system value,
  because Metal computes it from the `SV_GroupThreadID` parameter and
  narrowing that parameter first would corrupt the computation. Both
  legalizers also call `remapDebugVarArgIndices` so that debug variables of
  replaced parameters stop being arguments.
- `legalizeFuncBody` (line 63) rewrites a call argument that takes the
  address of a vector element into a temporary with copy-in/copy-out, and
  widens an `IRImageStore` value to four components
  (`legalizeImageStoreValue`, line 19).
- `processInst` (line 236) calls `legalizeBinaryOp` for arithmetic,
  bitwise, shift, and comparison opcodes (see
  [slang-ir-legalize-binary-operator.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-binary-operator.cpp)),
  reports `Diagnostics::AssignToRefNotSupported` for
  `kIROp_MeshOutputRef`, splits a vector/pointer `kIROp_BitCast` through a
  `uint64_t` scalar (`legalizeVectorPointerBitCast`, line 219), and removes
  a `kIROp_MetalCastToDepthTexture` whose operand is already a depth
  texture.

### `specializeAddressSpaceForMetal`

Runs at line 2883 of `slang-emit.cpp`. Metal has explicit address spaces
(`device`, `constant`, `threadgroup`, `thread`) that must annotate IR
pointers before emit. Like WGSL, Metal does this in `linkAndOptimizeIR`,
whereas SPIR-V defers it to `legalizeIRForSPIRV`. The driver is
`MetalAddressSpaceAssigner` in
[slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp);
its `getAddressSpaceFromVarType` maps the abstract
`AddressSpace::StorageBuffer` to `AddressSpace::Global`, because Metal has
no storage-buffer address space: such pointers live in `device` memory,
which the emitter renders as `device*`.

### Metal's three `lowerBufferElementTypeToStorageType` invocations

Metal buffer-element-type lowering is split across **three**
`lowerBufferElementTypeToStorageType` calls, each with a distinct
`BufferElementTypeLoweringPolicyKind`
([slang-ir-lower-buffer-element-type.h](../../../../source/slang/ir-passes/slang-ir-lower-buffer-element-type.h)).
They target different field kinds and compose without conflict:

1. **`MetalParameterBlock`** runs in the
   `shouldLegalizeExistentialAndResourceTypes` block at lines 2164-2180
   (Phase B), **before** `legalizeResourceTypes`. It turns resource-typed
   fields inside parameter blocks into descriptor handles so resource
   legalization does not disturb them. Metal is "bindful for constant
   buffers, bindless for parameter blocks"; this is the bindless half
   (`MetalParameterBlockElementTypeLoweringPolicy`).
2. **`Metal`** is the main invocation at line 2827 (Phase C), chosen by
   the `isMetalTarget` arm at lines 2821-2823.
   `MetalBufferElementTypeLoweringPolicy` lowers matrices in `device`
   buffers into arrays of *packed* vectors (`IRMetalPackedVectorType`,
   emitted as `packed_T<N>`) and inserts pack/unpack helpers, which gives
   Metal's natural scalar-aligned device-buffer layout.
3. **`MetalPointerLowering`** is the late block at lines 3097-3133
   (Phase C). It converts pointer fields inside buffer pointee types to
   `UIntPtr`, because Metal rejects pointer-to-pointer (`device T* device*`)
   in buffer element types.

### `wrapCBufferElementsForMetal`

Metal disallows `constant T*` where `T` is a `StructuredBuffer<U>` directly
(among other restrictions on constant-buffer element types). The pass wraps
such elements into a separate `struct` so that the emitted MSL is valid. It
lives in
[slang-ir-wrap-cbuffer-element.cpp](../../../../source/slang/ir-passes/slang-ir-wrap-cbuffer-element.cpp)
(line 127), not in the Metal legalization file. The case list at lines
2368-2369 omits `MetalLibAssembly`, which is not a gap: see Phase B.

### `legalizeEmptyTypes` runs twice

Once at line 2236 inside the
`shouldLegalizeExistentialAndResourceTypes` block (Metal-only
arm), and again at line 2944 unconditionally (added for AD 2.0
empty types), followed by a second `cleanUpVoidType` (line 2950). Both invocations are real; the second is a
safety-net for empty types introduced by Phase-C passes.

### `undoParameterCopy` + `transformByValueParamsToBorrows`

`undoParameterCopy` runs at line 2703, inside the arm of the target switch
(lines 2696-2700) that lists `Metal`, CPP, and CUDA. It replaces variables
decorated with `TempCallArgImmutableVarDecoration` with direct references to
the original parameters
([slang-ir-undo-param-copy.cpp](../../../../source/slang/ir-passes/slang-ir-undo-param-copy.cpp)).
`transformByValueParamsToBorrows`
([slang-ir-transform-params-to-constref.cpp](../../../../source/slang/ir-passes/slang-ir-transform-params-to-constref.cpp))
runs separately, at line 2864 after `legalizeMatrixTypes`, under
`(isCPUTarget && !isCPUTargetViaLLVM) || isCUDATarget || isMetalTarget`. A
comment there says struct and array parameters become borrows for
performance, and that Metal needs array parameters created by
`legalizeMatrixTypes` passed by reference, hence the ordering. The source
does not state why `undoParameterCopy` groups Metal with CUDA.

### `legalizeImageSubscript`

Runs at line 2657 in the Metal / GLSL / SPIR-V arm. The pass
([slang-ir-legalize-image-subscript.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-image-subscript.cpp))
rewrites stores through an `IRImageSubscript` (`legalizeStore`)
into the target-appropriate form before emit. On Metal,
`insertMetalTextureFences` (line 2662) runs straight afterwards, so
the read-modify-write sequences that this pass creates for a partial
texel store such as `tex[p].x = 1` are fenced too.

### `eliminatePhis` with default options

Metal uses the default `PhiEliminationOptions`
(`preserveScalarAndCompositePhis = false`,
`useRegisterAllocation = true`, in
[slang-ir-eliminate-phis.h](../../../../source/slang/ir-passes/slang-ir-eliminate-phis.h)
lines 17-18), so every phi becomes a temporary; only the direct-SPIR-V
Khronos branch sets `preserveScalarAndCompositePhis = true`
(line 3019).

### `DescriptorHandle<T>` parameter-binding emission

`MetalSourceEmitter::emitFuncParamLayoutImpl` (line 171 of
[slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp))
unwraps `IRDescriptorHandleType` before the per-resource-kind
type tests. `DescriptorHandle<T>` is Slang's bindless wrapper for
resource types: on Metal it is laid out as if it were `T` and
must take the same `[[buffer(N)]]` / `[[texture(N)]]` /
`[[sampler(N)]]` attribute as `T` would. Without this unwrap,
the per-kind type tests would fall through and the
parameter would be emitted without any binding-slot annotation —
which the Apple `metal` compiler rejects or mis-binds.

### Metal caps coverage counters to 32 bits

Coverage instrumentation (`instrumentCoverage`, Phase A row 8) is
target-agnostic, but its counter width is not. Counting mode increments each
slot with a 64-bit atomic fetch-add by default, and MSL has none (its
`_valid_fetch_add_type` constraint rejects `device atomic_ulong*`), so the
Apple `metal` compiler fails every increment. Lines 1454-1459 of
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp) therefore clamp
`counterByteWidth` to 4 when `isMetalTarget(targetRequest)` holds, the width
exceeds 4, and boolean mode is off.

Unlike the validation block above it (lines 1424-1430), which *rejects*
invalid widths with `Diagnostics::CoverageCounterWidthBytesInvalid`, the cap
adjusts a *valid* width to a platform limit. The uncapped default of 8 is
clamped silently; an explicitly requested 8 produces the warning
`Diagnostics::CoverageCounterWidthCappedForMetal` (code `45115`, in
[slang-diagnostics.lua](../../../../source/slang/slang-diagnostics.lua)).
Boolean mode (`-trace-coverage-boolean`) is exempt: it writes plain
non-atomic stores, which MSL accepts at either width.

### Where the Metal-specific opcodes come from

Six value/resource opcodes in the IR are Metal-only: the five declared
together at lines 1524-1530 of
[slang-ir-insts.lua](../../../../source/slang/ir/slang-ir-insts.lua)
plus `MetalAtomicCast` at line 1859. Each arrives by a different route and
only five have a producer. `metalTextureFence` is the one that an IR pass
creates (`insertMetalTextureFences`, Phase C row 7a). The opcode catalog is
[../ir-reference/resources-and-atomics.md](../ir-reference/resources-and-atomics.md).

The mesh-output writes `metalSetVertex`, `metalSetPrimitive`, and
`metalSetIndices` come from the core module. `OutputVertices`,
`OutputIndices`, and `OutputPrimitives` in
[core.meta.slang](../../../../source/slang/core.meta.slang) each declare an
`__intrinsic_op($(kIROp_MetalSet...))` static helper (lines 2752, 2792,
2830) and call it from the `case metal:` arm of the `__subscript` setter
(lines 2770, 2809, 2844), so `verts[i] = v` lowers directly to the opcode.
`MetalSourceEmitter::tryEmitInstExprImpl` maps them to
`_slang_mesh.set_vertex` / `set_primitive` / `set_index` (lines 1054, 1064,
1074-1084). The `IRBuilder` factories `emitMetalSetVertex`,
`emitMetalSetPrimitive`, and `emitMetalSetIndices` (lines 6400-6426 of
[slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp)) have no callers.

`MetalCastToDepthTexture` comes from an `__intrinsic_op` in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 1345 and
is consumed by `legalizeIRForMetal` (line 267 of
[slang-ir-metal-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-metal-legalize.cpp))
and by the emitter.

`MetalAtomicCast` has no producer at `source_commit`.
`MetalSourceEmitter::tryEmitInstStmtImpl` (line 465) and `CLikeSourceEmitter`
(line 3387 of
[slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp))
handle it, but no `__intrinsic_op`, `IRBuilder` method, or IR pass
creates it, so those arms are unreachable today.

### Downstream Apple `metal` compiler

For `MetalLib`, Slang's downstream compile path invokes Apple's
`metal` command-line tool (`PassThroughMode::MetalC`) to translate
the emitted Metal text into a `.metallib`. For `MetalLibAssembly`,
that `.metallib` is disassembled with `metal-objdump --disassemble`
(implemented in
[slang-metal-compiler.cpp](../../../../source/compiler-core/slang-metal-compiler.cpp)).
By default Slang does not validate the Metal source it emits; the Apple
tool does all MSL checking. With `-validate-with-downstream-compiler`,
`CodeGenContext::emitEntryPoints`
([slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp)
lines 1437-1439) calls `validateEmittedSourceWithDownstream` (line 1277)
on the `Metal` artifact it is about to return. The function picks
`MetalLib` as the binary target, finds the compiler with
`findDownstreamCompiler` (line 364), and runs `compileSourceWithDownstream`
(line 542) on the emitted text. It does not emit source again, so the IR
passes report their diagnostics once. The `.metallib` is discarded, and an
error from the Apple compiler fails the compile. On Windows,
`locateMetalCompiler` in the same
`slang-metal-compiler.cpp` searches `PATH` for `metal.exe` and starts the
tools from that directory, because the Metal Developer Tools cannot find
their toolchain when started by bare name.

The language-standard flag is chosen from two inputs while
`CodeGenContext::emitWithDownstreamForEntryPoints` builds the downstream
`CompileOptions` ([slang-code-gen.cpp](../../../../source/slang/slang-code-gen.cpp)
lines 822-839). The target's capability set contributes a floor
(`metallib_4_0` implies `-std=metal4.0`), and the `MetalExtensionTracker`
contributes what the emitter actually needed; the maximum wins. When
neither is set,
[slang-gcc-compiler-util.cpp](../../../../source/compiler-core/slang-gcc-compiler-util.cpp)
falls back to `-std=metal3.1` (lines 984-988). The same block adds
`-fmetal-enable-logging` when the tracker recorded `requireLogging()`;
without it the `.metallib` carries no logging metadata and `os_log_default.log`
calls are dropped at runtime, so `printf` support needs both halves. The
capability atoms (`metallib_3_1`, `metallib_3_2`, `metallib_4_0`) are
defined in
[slang-capabilities.capdef](../../../../source/slang/slang-capabilities.capdef).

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
- [../../../user-guide/a2-02-metal-target-specific.md](../../../user-guide/a2-02-metal-target-specific.md)
  — user-facing Metal target documentation.
- [spirv.md](spirv.md), [hlsl.md](hlsl.md), [wgsl.md](wgsl.md),
  [cuda.md](cuda.md) — peer per-target pipeline pages.
- [index.md](index.md) — cross-target navigation hub.
