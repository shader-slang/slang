---
generated: true
model: claude-sonnet-5-5
generated_at: 2026-12-14T23:22:54Z
source_commit: c952aaa8327db8c55b9718e82f5434a6d52d9248
watched_paths_digest: 7e2ec34538e14f778f92ad84441a2f289ca196d4c7379abb25cc9e73d72fd99c
warning: "Auto-generated. May drift from source. Do not edit by hand."
---

# Resources and Atomics

This page is the per-opcode reference for the IR opcodes that *operate on*
GPU resources — texture and image access, structured / byte-address /
append / consume buffer access, sampling, atomics and synchronization
barriers, mesh-shader and varying-input plumbing, raytracing payload
accessors, wave-mask intrinsics, cooperative matrix/vector operations, and
the descriptor-heap and binding queries used by bindless backends.

The intended reader is a compiler engineer reading IR around a
resource-bound expression (a texture sample, a buffer load, an atomic
operation) or working on a backend that consumes these opcodes.

The resource *types* these opcodes operate on are not documented here. They
belong to [types.md](types.md) — see its
[resource and texture types](types.md#resource-and-texture-types),
[sampler and buffer-layout types](types.md#sampler-and-buffer-layout-types),
and [pointer types](types.md#pointer-types) sections.

## Source

Every opcode below is declared in
[slang-ir-insts.lua](../../../../source/slang/ir/slang-ir-insts.lua). The
family is not one contiguous block; it is spread across the file:

| Region | Lua lines | Contents |
| --- | --- | --- |
| Descriptor heaps | 1242-1262 | `LoadResourceDescriptorFromHeap`, `LoadSamplerDescriptorFromHeap`, `SPIRVLoadDescriptorFromHeap`, `SPIRVLoadTexelPointerFromHeap`, `SPIRVResourceHeap`, `SPIRVSamplerHeap` |
| Combined samplers | 1235, 1264, 1295-1296 | `makeCombinedTextureSampler`, `MakeCombinedTextureSamplerFromHandle`, `CombinedTextureSamplerGetTexture`/`GetSampler` |
| Entry-point introspection | 1316-1318 | `GetWorkGroupSize`, `GetCurrentStage` |
| `AtomicOperation` group | 1335-1361 | `atomicLoad` … `atomicDec` |
| Coverage markers | 1379-1405 | `IncrementCoverageCounter`, `IncrementFunctionCoverageCounter`, `IncrementBranchCoverageCounter` |
| Dynamic-resource cast | 1434 | `castDynamicResource` |
| Image access | 1440-1461 | `imageSubscript`, `imageLoad`, `imageStore`, `imageGatherOffset`, `ImageTexelPointer`, `SubpassLoad` |
| Buffer access | 1469-1514 | `byteAddressBuffer*`, `structuredBuffer*`, `rwstructuredBuffer*`, `StructuredBufferAppend`/`Consume`/`GetDimensions` |
| Queries, mesh output, Metal | 1516-1530 | `nonUniformResourceIndex`, `getNaturalStride`, `getNaturalAlignment`, `meshOutputRef`/`Set`, `metalSet*`, `MetalCastToDepthTexture`, `metalTextureFence` |
| Wave mask, sampling, barriers | 1779-1788 | `waveGetActiveMask`, `waveMaskBallot`, `waveMaskMatch`, `sample`, `sampleGrad`, `GroupMemoryBarrierWithGroupSync`, `ControlBarrier` |
| Raytracing payload | 1793-1840 | `getOptiX*`, `setOptiXPayloadRegister`, `reportOptiXIntersection`, `metalTraceRay`, `GetVulkanRayTracingPayloadLocation` |
| Varying-input helpers | 1842-1848 | `GetPerVertexInputArray`, `ResolveVaryingInputRef` |
| Texture-access helpers | 1859-1865 | `MetalAtomicCast`, `IsTexture*Access`, `Extract*FromTextureAccess` |
| Cooperative matrix/vector | 1871-1912 | `CoopMatMapElementIFunc`, `CoopMatMulAdd`, `CoopVecMatMulAdd`, `CoopVecOuterProductAccumulate`, `CoopVecReduceSumAccumulate` |
| `BindingQuery` group | 1916-1930 | `getRegisterIndex`, `getRegisterSpace` |
| Buffer-view helpers | 3147-3153 | `sizedBufferToUnsizedBuffer`, `getEquivalentStructuredBuffer`, `getStructuredBufferPtr`, `getUntypedBufferPtr` |
| Fragment-shader interlock | 3248-3250 | `BeginFragmentShaderInterlock`, `EndFragmentShaderInterlock` |
| `global_param` | 970 | Module-scope shader parameter |

C++ wrappers live in
[slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h) — see
[C++ wrappers and accessors](#c-wrappers-and-accessors) below for how
hand-written and generated wrappers differ. The `IRMemoryOrder` enum that
atomics use, and the `IRBuilder` helpers that construct many of these
opcodes, are in
[slang-ir.h](../../../../source/slang/ir/slang-ir.h) and
[slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp).

Most opcodes on this page have **no dedicated `visit*` method** in
[slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp).
They originate from `__intrinsic_op(...)` declarations in the core module —
[core.meta.slang](../../../../source/slang/core.meta.slang),
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang), and
[glsl.meta.slang](../../../../source/slang/glsl.meta.slang) — which
`slang-lower-to-ir.cpp` turns into the named opcode through
`emitIntrinsicInst` when it lowers the call (`emitCallToDeclRef`, line 1005,
takes the `IntrinsicOpModifier` branch). The remainder are synthesized
by IR passes. The "AST origin" column names the actual producer in each
case.

### C++ wrappers and accessors

Every opcode in this family has an `IRFoo` C++ wrapper. There is no such
thing as an opcode without one, so this page never writes an em-dash in
that column. The distinction that matters is *where the struct is
declared*:

- **Hand-written** — the struct is spelled out in
  [slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h) with a
  `FIDDLE()` / `FIDDLE(leafInst())` pair, so it can add extra members.
  Shown in **bold** in the tables below.
- **Generated** — the struct is emitted into
  `build/source/slang/fiddle/slang-ir-insts.h.fiddle` by the template near
  the end of [slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h)
  (line ~3198), driven by `getAllOtherInstStructsData()` in
  `source/slang/ir/slang-ir.h.lua`. Shown in plain text.

Named operand accessors are generated for **both** kinds, from the Lua
`operands` list: hand-written structs receive them as the body of the
`FIDDLE(leafInst())` macro, generated structs receive them inline. So
`IRImageStore` gets `getImage()`/`getCoord()`/`getValue()` even though its
struct body in the header shows only two hand-written members.

Both paths guard **optional** operands: the accessor returns `nullptr` when
`getOperandCount()` is too small (`slang-ir.h.lua` line 75;
`slang-ir-insts.h` lines 3214-3220). Only manually written accessors can be
unguarded, such as `IRImageStore::getAuxCoord1()` (line 2035), which returns
`getOperand(3)` and needs `hasAuxCoord1()` first. Of the 94 opcodes listed
on this page, 20 are hand-written.

The generated enumerator is `kIROp_` + the entry's `struct_name`, which is
*not* always the Lua key. In this family the differing pairs are
`global_param` → `kIROp_GlobalParam`, `getOptiXSbtDataPointer` →
`kIROp_GetOptiXSbtDataPtr`, and the lowercase mnemonics whose `struct_name`
is capitalized (`imageLoad` → `kIROp_ImageLoad`, `atomicAdd` →
`kIROp_AtomicAdd`, `rwstructuredBufferLoad` →
`kIROp_RWStructuredBufferLoad`, and so on).

### Reading the operand column

- A plain name (`buffer`) is declared in the Lua `operands` list, so a
  matching `getBuffer()` accessor exists.
- A trailing `?` marks an operand declared `optional = true`.
- `(N unnamed)` means the entry only sets `min_operands = N`, so no
  accessor is generated and consumers use `getOperand(i)`.
- A name in square brackets (`[order]`) is a runtime operand the Lua does
  not declare, named by its role in the producer.
- `—` means nullary.

## Family hierarchy

Only two entries on this page are Lua *grouping* parents, and neither has
its own `kIROp_` enumerator — they generate `kIROp_First…`/`kIROp_Last…`
range bounds instead.

```mermaid
flowchart TD
  IRInst --> ResAtom[Resources and Atomics]
  ResAtom --> Images[Texture and image]
  ResAtom --> Samplers["Sampling and combined samplers"]
  ResAtom --> Buffers["Structured / byte-address buffers"]
  ResAtom --> AppendConsume["Append / Consume buffers"]
  ResAtom --> Queries[Resource queries and modifiers]
  ResAtom --> ShaderIO[Shader IO]
  ResAtom --> MeshOut[Mesh-shader outputs]
  ResAtom --> AtomicOperation
  ResAtom --> Barriers[Barriers and synchronization]
  ResAtom --> Coop["Cooperative matrix / vector"]
  ResAtom --> WaveOps[Wave intrinsics]
  ResAtom --> RayTracing[Raytracing payload]
  ResAtom --> Descriptors[Descriptor heaps]
  ResAtom --> BindingQuery
  AtomicOperation --> atomicLoadStore["atomicLoad / atomicStore"]
  AtomicOperation --> atomicRMW["atomicAdd / Sub / And / Or / Xor / Min / Max / Inc / Dec"]
  AtomicOperation --> atomicCmpSwap["atomicExchange / atomicCompareExchange"]
  BindingQuery --> RegQueries["getRegisterIndex / getRegisterSpace"]
```

## Opcodes

### Texture and image

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `imageSubscript` | **`IRImageSubscript`** | `image, coord, sampleCoord?` | | `__intrinsic_op` on the `_Texture` subscript `__ref` accessors, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6115, 6256, 21173 | Pointer-like value for one texel, so `image[coord]` can appear as an lvalue. Stores through it are legalized before emit. |
| `imageLoad` | **`IRImageLoad`** | `image, coord, auxCoord1?, auxCoord2?` | | `IRBuilder::emitImageLoad` ([slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) line 5905), called only from [slang-ir-legalize-image-subscript.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-image-subscript.cpp) lines 160, 212 | Loads a texel. `auxCoord1` is the sample coord on GLSL/SPIR-V and the array-or-sample coord on Metal; `auxCoord2` is the Metal sample coord. |
| `imageStore` | **`IRImageStore`** | `image, coord, value` (+ up to two undeclared aux coords) | | `__intrinsic_op` on the Metal `__metalImageStore` / `__metalImageStoreArray` intrinsics, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 5980, 5976; also `IRBuilder::emitImageStore` from the image-subscript legalization pass | Stores a texel. See [`imageStore` carries undeclared operands](#imagestore-carries-undeclared-operands). |
| `imageGatherOffset` | `IRImageGatherOffset` | `sampledImage, location, component, offset` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 2811 | Gathers four texels at `location` shifted by a texel `offset`. See [`imageGatherOffset`](#imagegatheroffset). |
| `ImageTexelPointer` | `IRImageTexelPointer` | `image, coord, sample` | | `__intrinsic_op`, [glsl.meta.slang](../../../../source/slang/glsl.meta.slang) line 4504 | Forms a pointer to a texel so an atomic can target it; emits as `OpImageTexelPointer`. |
| `SubpassLoad` | `IRSubpassLoad` | `subpassInput, sample?` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 24468, 24480 | Reads a fragment-shader input attachment; the optional operand selects an MSAA sample. |
| `MetalCastToDepthTexture` | `IRMetalCastToDepthTexture` | `texture` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 1345 | Reinterprets a texture as a Metal depth texture. |
| `IsTextureAccess` | `IRIsTextureAccess` | (1 unnamed) | | (no producer at HEAD) | Declared but unreferenced; see [unused texture-access helpers](#unused-texture-access-helpers). |
| `IsTextureScalarAccess` | `IRIsTextureScalarAccess` | (1 unnamed) | | (no producer at HEAD) | Same. |
| `IsTextureArrayAccess` | `IRIsTextureArrayAccess` | (1 unnamed) | | (no producer at HEAD) | Same. |
| `ExtractTextureFromTextureAccess` | `IRExtractTextureFromTextureAccess` | (1 unnamed) | | core-module declaration only, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 12944 | Declared, never called; see [unused texture-access helpers](#unused-texture-access-helpers). |
| `ExtractCoordFromTextureAccess` | `IRExtractCoordFromTextureAccess` | (1 unnamed) | | core-module declaration only, line 12950 | Same. |
| `ExtractArrayCoordFromTextureAccess` | `IRExtractArrayCoordFromTextureAccess` | (1 unnamed) | | core-module declaration only, line 12956 | Same. |

### Sampling and combined samplers

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `sample` | `IRSample` | `texture, sampler, coord` | | (no producer at HEAD) | See [`sample` and `sampleGrad`](#sample-and-samplegrad). |
| `sampleGrad` | `IRSampleGrad` | `texture, sampler, coord, gradX` | | (no producer at HEAD) | Same. |
| `makeCombinedTextureSampler` | `IRMakeCombinedTextureSampler` | `texture, sampler` | | `IRBuilder::emitMakeCombinedTextureSampler` from [slang-ir-spirv-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-spirv-legalize.cpp) line 1929 and [slang-ir-float-non-uniform-resource-index.cpp](../../../../source/slang/ir-passes/slang-ir-float-non-uniform-resource-index.cpp) line 384 | Pairs a separate texture and sampler into one combined value. |
| `MakeCombinedTextureSamplerFromHandle` | `IRMakeCombinedTextureSamplerFromHandle` | `handle` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 29752 | Builds a combined texture/sampler from a descriptor handle. |
| `CombinedTextureSamplerGetTexture` | `IRCombinedTextureSamplerGetTexture` | `sampler` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 1445, 2804 | Projects the texture half. Note the Lua operand is named `sampler` even though it holds the *combined* value. |
| `CombinedTextureSamplerGetSampler` | `IRCombinedTextureSamplerGetSampler` | `sampler` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 1448, 1451 | Projects the sampler half; both are consumed and removed by [slang-ir-lower-combined-texture-sampler.cpp](../../../../source/slang/ir-passes/slang-ir-lower-combined-texture-sampler.cpp). |

### Buffer load and store

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `byteAddressBufferLoad` | `IRByteAddressBufferLoad` | `buffer, offset, alignment` | | `InvokeExpr` on the buffer's `Load` method, which calls `__byteAddressBufferLoad`; the call is lowered through `emitCallToDeclRef` ([slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 1005) using the `__intrinsic_op` at [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6634-6642 | Loads ordinary data of the result type at `offset` bytes. |
| `byteAddressBufferStore` | `IRByteAddressBufferStore` | `buffer, offset, value, alignment` | | `__intrinsic_op` on `__byteAddressBufferStore`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6646, 6650; also `IRBuilder::emitByteAddressBufferStore`, [slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) lines 3341, 3350 | Stores ordinary data at `offset` bytes. **The Lua order is `value, alignment`; the real order is `alignment, value`** — see [`byteAddressBufferStore` operand naming](#byteaddressbufferstore-operand-naming). |
| `structuredBufferLoad` | `IRStructuredBufferLoad` | (2 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6746, 6776 | Loads the element at `index`. |
| `structuredBufferLoadStatus` | `IRStructuredBufferLoadStatus` | `buffer, index, status` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 6764 | Load that also writes a residency-status output. |
| `rwstructuredBufferLoad` | `IRRWStructuredBufferLoad` | (2 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 8077 | Loads from a writable structured buffer. |
| `rwstructuredBufferLoadStatus` | `IRRWStructuredBufferLoadStatus` | (3 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 8095 | Load with status from a writable structured buffer. |
| `rwstructuredBufferStore` | **`IRRWStructuredBufferStore`** | `structuredBuffer, index, val` | | `emitIntrinsicInst` in [slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp) line 2096 | Stores `val` at `index`. Has no core-module origin — it is synthesized when a store through a buffer pointer is legalized back into a buffer operation, then rewritten again by the SPIR-V, CPU, and buffer-element-type lowering passes. |
| `rwstructuredBufferGetElementPtr` | **`IRRWStructuredBufferGetElementPtr`** | `base, index` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6670, 6674 (`__getStructuredBufferElementPtr`), and the subscript `__ref` accessor at line 8111 | Pointer to the `index`-th element; see [`rwstructuredBufferGetElementPtr`](#rwstructuredbuffergetelementptr). |
| `StructuredBufferGetDimensions` | **`IRStructuredBufferGetDimensions`** | `buffer` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 82, 87, 91, 95, 99 | Returns element count and stride. |

### Append and consume buffers

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `StructuredBufferAppend` | **`IRStructuredBufferAppend`** | `buffer, element?` | | `__intrinsic_op` on `AppendStructuredBuffer.Append`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 129 | Appends one element. The `element` operand is declared optional but every producer supplies it and the emitters read `getOperand(1)` unconditionally. |
| `StructuredBufferConsume` | **`IRStructuredBufferConsume`** | `buffer` | | `__intrinsic_op` on `ConsumeStructuredBuffer.Consume`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 6815 | Pops one element. |

### Resource queries and modifiers

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `nonUniformResourceIndex` | `IRNonUniformResourceIndex` | `index` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 15351, 29954 and [glsl.meta.slang](../../../../source/slang/glsl.meta.slang) line 10528 | Marks a resource index as divergent; see [`nonUniformResourceIndex`](#nonuniformresourceindex). |
| `getNaturalStride` | `IRGetNaturalStride` | `type` | | `__intrinsic_op` on `__naturalStrideOf_impl`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 4123 | Byte stride of the operand's natural layout; folded to a literal by peephole. |
| `getNaturalAlignment` | `IRGetNaturalAlignment` | `type` | | `__intrinsic_op` on `__naturalAlignmentOf_impl`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 4134 | Power-of-two alignment guaranteed by the natural layout; see [`getNaturalStride` and `getNaturalAlignment`](#getnaturalstride-and-getnaturalalignment). |
| `castDynamicResource` | `IRCastDynamicResource` | `resource` | | `__intrinsic_op` on `__DynamicResource.as` / `.asOpaqueDescriptor`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 29296, 29299, 29315 | Narrows a `__DynamicResource` to a concrete resource type. |
| `sizedBufferToUnsizedBuffer` | `IRSizedBufferToUnsizedBuffer` | `buffer` | | `__intrinsic_op` on the `__init` of each unsized buffer struct in [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) (lines 173, 6718, 6923, 8036), which is also an implicit conversion | Discards the length of a sized buffer and keeps its element type and access: the result has the matching unsized buffer type. See [Sized and unsized buffers](#sized-and-unsized-buffers). |
| `getEquivalentStructuredBuffer` | `IRGetEquivalentStructuredBuffer` | (1 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 11197-11204 | Views a byte-address buffer as a structured buffer; consumed and removed by [slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp). |
| `getStructuredBufferPtr` | `IRGetStructuredBufferPtr` | (1 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6662, 6666 | `LayoutPtr<T[], L>` pointer to a structured buffer's data. |
| `getUntypedBufferPtr` | `IRGetUntypedBufferPtr` | (1 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6654, 6658 | `Ptr<uint[]>` pointer to a byte-address buffer's data. |
| `getRegisterIndex` | **`IRGetRegisterIndex`** | (1 unnamed) | | `__intrinsic_op` on `__getRegisterIndex`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 28299-28300 | Register index the resource is bound to. Declared only for `_Texture` and `SamplerState`, so passing anything else — a `StructuredBuffer`, say — is a type error (`E30019`) rather than an unsupported query. Child of the `BindingQuery` group. |
| `getRegisterSpace` | **`IRGetRegisterSpace`** | (1 unnamed) | | `__intrinsic_op` on `__getRegisterSpace`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 28296-28297 | Register space the resource is bound to. Same two accepted resource kinds as `getRegisterIndex`. Child of the `BindingQuery` group. |

Several of these opcodes sit behind underscore-prefixed intrinsics
(`__getEquivalentStructuredBuffer`, `__getStructuredBufferPtr`,
`__getByteAddressBufferPtr` for `getUntypedBufferPtr`,
`__metal_asDepthTexture`, `__getRegisterIndex` / `__getRegisterSpace`) that
public code reaches in specific places: `ByteAddressBuffer.GetBufferPointer()`
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 34629-34634, and line 34649 for the writable buffer) calls the first two,
Metal `SampleCmp` (line 3518) calls `__metal_asDepthTexture`, and the
`queryFootprint*` methods (lines 28872-28892) call both register queries on
the HLSL/NVAPI path. A user calling the underscore name directly gets the
opcode but not a stable public API.

On a target that cannot resolve a register and space, such as
`-target cuda`, the register queries fail with `E81111`
(`opaque-reference-must-resolve-to-global`), not with a fallback value.

### Shader IO

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `global_param` | **`IRGlobalParam`** | — | G | `VarDecl` at module scope — `visitVarDecl` ([slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 12360) routes it to `lowerGlobalVarDecl` (line 12112) and then `lowerGlobalShaderParam` (line 11899, called at line 12119 when `isGlobalShaderParameter` holds), which calls `createGlobalParam` at line 11905 | Module-scope shader parameter. Its enumerator is `kIROp_GlobalParam`; see [`global_param` and `EntryPointParamDecoration` (cross-link)](#global_param-and-entrypointparamdecoration-cross-link). |
| `GetWorkGroupSize` | `IRGetWorkGroupSize` | — | H | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 8697 | Workgroup size of the calling entry point. Hoistable and nullary, so `materializeGetWorkGroupSize` in [slang-ir-translate-global-varying-var.cpp](../../../../source/slang/ir-passes/slang-ir-translate-global-varying-var.cpp) (line 34) replaces it once the referencing entry point is known. |
| `GetCurrentStage` | `IRGetCurrentStage` | — | | `IRBuilder::emitGetCurrentStage`, called from [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 9500, in `visitStageSwitchStmt`, as the value the lowered stage switch dispatches on | Pipeline stage of the calling entry point; folded away by `slang-ir-specialize-stage-switch.cpp`. |
| `GetPerVertexInputArray` | `IRGetPerVertexInputArray` | (1 unnamed) | H | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 12755 | Array view of a `nointerpolation` input across the primitive's vertices. |
| `ResolveVaryingInputRef` | `IRResolveVaryingInputRef` | (1 unnamed) | H | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 12752 | Placeholder reference to a varying input, rewritten to the real parameter by varying-param legalization. |

The last two rows share one user surface:
`GetAttributeAtVertex(attribute, vertexIndex)`
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 12782),
called from a `fragment` entry point on an input declared
`nointerpolation`. Which of the two opcodes you get is a target
decision, not a source one: the function's `__target_switch` produces
`ResolveVaryingInputRef` on its own for `hlsl` (which has its own
`GetAttributeAtVertex` to emit), and wraps that reference in
`GetPerVertexInputArray` before subscripting it for `glsl` / `spirv`.
The `fragment` requirement is enforced by capability checking — the
same call in a `vertex` entry point is rejected with `E36107`.

### Mesh-shader outputs

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `meshOutputRef` | **`IRMeshOutputRef`** | `base, index` | | `__intrinsic_op` on the mesh output-array subscript `__ref` accessors, [core.meta.slang](../../../../source/slang/core.meta.slang) lines 2780, 2818, 2853 | Reference to one slot of a mesh output array. The hand-written wrapper adds `getOutputType()`, which unwraps the result pointer type. |
| `meshOutputSet` | **`IRMeshOutputSet`** | `base, index, elementValue` | | `__intrinsic_op`, [core.meta.slang](../../../../source/slang/core.meta.slang) lines 2755, 2798, 2833 | Writes one element of a mesh output array. |
| `metalSetVertex` | **`IRMetalSetVertex`** | `index, elementValue` | | `__intrinsic_op`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 2752 | Metal `_slang_mesh.set_vertex` write. |
| `metalSetPrimitive` | **`IRMetalSetPrimitive`** | `index, elementValue` | | `__intrinsic_op($(kIROp_MetalSetPrimitive))`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 2830 | Metal primitive-output write; produced by the Metal arm of the output-primitive setter (line 2845) and consumed by [slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp); see [the `metalSet*` builder helpers](#the-metalset-builder-helpers). |
| `metalSetIndices` | **`IRMetalSetIndices`** | `index, elementValue` | | `__intrinsic_op($(kIROp_MetalSetIndices))`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 2792 | Metal index-output write; same origin. |
| `metalTextureFence` | `IRMetalTextureFence` | `texture` | | `insertMetalTextureFences` in [slang-emit.cpp](../../../../source/slang/slang-emit.cpp) (line 851; lines 887 and 891 build the instruction) | Orders this thread's accesses to an `access::read_write` texture across this point; the Metal emitter writes `_slang_textureFence(texture)` after ensuring the prelude (`slang-emit-metal.cpp` line 1046). See [`metalTextureFence`](#metaltexturefence). |

### Atomic operations

All thirteen atomics are children of the Lua `AtomicOperation` group (lines 1335-1361). Operand 0 is always the destination pointer, which is the only
thing `validateAtomicOperations` in
[slang-ir-validate.cpp](../../../../source/slang/ir/slang-ir-validate.cpp)
(line 617) checks. The **memory-order operand is real but undeclared**: the
Lua `operands` lists stop at the value operands, so the trailing
`MemoryOrder` argument that every core-module declaration passes has no
generated accessor and is read positionally by the backends. See
[the atomic memory-order operand](#the-atomic-memory-order-operand).

The ordering value is the `IRMemoryOrder` enum from
[slang-ir.h](../../../../source/slang/ir/slang-ir.h) line 72:

```cpp
enum IRMemoryOrder
{
    kIRMemoryOrder_Relaxed = 0,
    kIRMemoryOrder_Acquire = 1,
    kIRMemoryOrder_Release = 2,
    kIRMemoryOrder_AcquireRelease = 3,
    kIRMemoryOrder_SeqCst = 4,
};
```

The Slang-level spelling a user writes is the `MemoryOrder` enum in
[core.meta.slang](../../../../source/slang/core.meta.slang) (lines 4182-4194), whose enumerators are `Relaxed`, `Acquire`, `Release`,
`AcquireRelease` and `SeqCst` — so `MemoryOrder.AcquireRelease` is what
produces `kIRMemoryOrder_AcquireRelease = 3`. The two cannot drift: each
Slang enumerator is defined by a `$(kIRMemoryOrder_*)` splice of the C++
constant above.

There is no memory-*scope* operand. The SPIR-V backend hard-codes
`SpvScopeDevice` in every atomic case
([slang-emit-spirv.cpp](../../../../source/slang/emission/slang-emit-spirv.cpp),
`emitMemorySemanticMask` at line 4528 and its call sites).

All thirteen atomics have `Atomic<T>` methods; all but `atomicLoad` and
`atomicStore` also have free intrinsics. Both surfaces are in the core module
and declared with the same `__intrinsic_op`:

- The free `__atomic_*<T>` intrinsics in
  [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6419-6445 (no load or store). These are what the HLSL-compatible `Interlocked*` functions
  call; see [`Interlocked*` is a wrapper, not an opcode](#interlocked-is-a-wrapper-not-an-opcode).
- The `Atomic<T>` methods in
  [core.meta.slang](../../../../source/slang/core.meta.slang) lines 4233-4373, split across the base `struct Atomic<T : IAtomicable>` and two
  extensions. `load`, `store`, `exchange`, and `compareExchange` are
  available for every `IAtomicable` `T`; `add`, `sub`, `max`, `min` require
  `IArithmeticAtomicable`; `and`, `or`, `xor`, `increment`, `decrement`
  require `IBitAtomicable`. That last split is why `Atomic<float>.and(v)`
  is rejected as a missing member rather than as a bad argument type.

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `atomicLoad` | **`IRAtomicLoad`** | (1 unnamed), `[order]` | | `Atomic<T>.load`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 4234 | Atomically reads `*ptr`. |
| `atomicStore` | **`IRAtomicStore`** | (2 unnamed), `[order]` | | `Atomic<T>.store`, line 4238 | Atomically writes `*ptr`. |
| `atomicExchange` | **`IRAtomicExchange`** | (2 unnamed), `[order]` | | `Atomic<T>.exchange` (line 4243) and `__atomic_exchange` | Writes and returns the previous value. |
| `atomicCompareExchange` | `IRAtomicCompareExchange` | `ptr, expected, desired`, `[successOrder]`, `[failOrder]` | | `Atomic<T>.compareExchange` (line 4256) and `__atomic_compare_exchange` | CAS; see [`atomicCompareExchange`](#atomiccompareexchange). |
| `atomicAdd` | `IRAtomicAdd` | `ptr, val`, `[order]` | | `Atomic<T>.add` (line 4269) and `__atomic_add` | Atomic add, returning the old value. |
| `atomicSub` | `IRAtomicSub` | `ptr, val`, `[order]` | | `Atomic<T>.sub` (line 4274) and `__atomic_sub` | Atomic subtract. |
| `atomicAnd` | `IRAtomicAnd` | `ptr, val`, `[order]` | | `Atomic<T>.and` (line 4351) and `__atomic_and` | Atomic bitwise AND. |
| `atomicOr` | `IRAtomicOr` | `ptr, val`, `[order]` | | `Atomic<T>.or` (line 4357) and `__atomic_or` | Atomic bitwise OR. |
| `atomicXor` | `IRAtomicXor` | `ptr, val`, `[order]` | | `Atomic<T>.xor` (line 4363) and `__atomic_xor` | Atomic bitwise XOR. |
| `atomicMin` | `IRAtomicMin` | `ptr, val`, `[order]` | | `Atomic<T>.min` (line 4284) and `__atomic_min` | Atomic minimum. |
| `atomicMax` | `IRAtomicMax` | `ptr, val`, `[order]` | | `Atomic<T>.max` (line 4279) and `__atomic_max` | Atomic maximum. |
| `atomicInc` | `IRAtomicInc` | `ptr`, `[order]` | | `Atomic<T>.increment` (line 4368) and `__atomic_increment` | Atomic increment; emits `OpAtomicIIncrement` on SPIR-V. |
| `atomicDec` | `IRAtomicDec` | `ptr`, `[order]` | | `Atomic<T>.decrement` (line 4373) and `__atomic_decrement` | Atomic decrement. |
| `MetalAtomicCast` | `IRMetalAtomicCast` | (1 unnamed) | | (no producer at HEAD) | Reinterprets a value as Metal's `atomic<T>`; consumed by [slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp) line 465 and [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) line 3387 but never emitted. |

The `atomic_reduce` family in the core module
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 6457
onward, and the `Atomic<T>.reduce*` methods from
[core.meta.slang](../../../../source/slang/core.meta.slang) line 4289)
adds **no** opcodes. Each is a `[ForceInline]` function whose
`__target_switch` uses `__intrinsic_asm` to call a `__slang_atomic_reduce_*`
helper for CUDA and otherwise falls through to the matching `__atomic_*`
intrinsic (or `Atomic<T>` method), so the IR ends up with an ordinary
`atomicAdd` and friends whose result is unused.

Coverage markers also lower to atomic adds, but only after the coverage
instrumentation pass runs:

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `IncrementCoverageCounter` | `IRIncrementCoverageCounter` | — | | `IRBuilder::emitIncrementCoverageCounter` from [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 10284 | Line-coverage marker. Carries no operands — its position is the standard per-instruction `sourceLoc`, which `stripDebugInfo` never removes. `slang-ir-coverage-instrument.cpp` rewrites it into an atomic add on the synthesized `__slang_coverage` buffer (or a plain store under `-trace-coverage-boolean`); markers that provably execute together are coalesced, so the rewrite is not one-to-one. |
| `IncrementFunctionCoverageCounter` | `IRIncrementFunctionCoverageCounter` | `functionName, functionMangledName` (both `IRStringLit`) | | `IRBuilder::emitIncrementFunctionCoverageCounter` from [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 15068 (function-entry lowering when function coverage is on) | Function-entry marker; names are operands so later passes need no AST access. |
| `IncrementBranchCoverageCounter` | `IRIncrementBranchCoverageCounter` | `branchSiteID, branchArmID, branchArmKind` (all `IRIntLit`) | | `IRBuilder::emitIncrementBranchCoverageCounter` from [slang-lower-to-ir.cpp](../../../../source/slang/lower-to-ir/slang-lower-to-ir.cpp) line 4277 (branch lowering when branch coverage is on) | Branch-arm marker; the arm kind lets LCOV export distinguish true/false/case arms. |

### Barriers and synchronization

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `ControlBarrier` | `IRControlBarrier` | — | | `IRBuilder::emitIntrinsicInst` in [slang-ir-glsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-glsl-legalize.cpp) line 1350 | Execution-plus-memory barrier synthesized when GLSL legalization needs a sync point; emitted as `barrier()` / `OpControlBarrier`. |
| `GroupMemoryBarrierWithGroupSync` | `IRGroupMemoryBarrierWithGroupSync` | — | | (no producer at HEAD) | See [`ControlBarrier` vs `GroupMemoryBarrierWithGroupSync`](#controlbarrier-vs-groupmemorybarrierwithgroupsync). |
| `BeginFragmentShaderInterlock` | `IRBeginFragmentShaderInterlock` | — | | `__intrinsic_op`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 3653 | Opens a rasterizer-ordered critical section. |
| `EndFragmentShaderInterlock` | `IREndFragmentShaderInterlock` | — | | `__intrinsic_op`, [core.meta.slang](../../../../source/slang/core.meta.slang) line 3658 | Closes the section opened above. |

The Slang a user writes to reach these: the two interlock opcodes are
`beginInvocationInterlock()` and `endInvocationInterlock()`
([core.meta.slang](../../../../source/slang/core.meta.slang) lines 3654 and 3659), and they require a `fragment` entry point — the
rasterizer ordering they request has no meaning in another stage.
`ControlBarrier` has no direct spelling at all; it is synthesized by
GLSL legalization. The HLSL barrier family a user does call —
`AllMemoryBarrier`, `GroupMemoryBarrier`, `DeviceMemoryBarrier`, each
also in a `WithGroupSync` form, plus the `AllMemoryBarrierWithWaveMaskSync`
and `GroupMemoryBarrierWithWaveMaskSync` variants
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 8658, 8678, 10819, 10839, 12884, 12922, 17085, 17120) — does not lower to these opcodes; see
[`ControlBarrier` vs `GroupMemoryBarrierWithGroupSync`](#controlbarrier-vs-groupmemorybarrierwithgroupsync).

The general-purpose `Barrier(memoryType, semantics)` intrinsic is not on
this page: its flag arguments are carried by the
`getEnumBarrierMemoryTypeFlags` / `getEnumBarrierSemanticFlags` opcodes,
documented in
[misc.md](misc.md#getenumbarriermemorytypeflags-and-getenumbarriersemanticflags).

### Cooperative matrix and vector

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `CoopMatMapElementIFunc` | **`IRCoopMatMapElementIFunc`** | (3 unnamed) | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 30898, 32366, 32369 | Applies an `IFunc` element-wise over a cooperative matrix. The hand-written wrapper exposes `getCoopMat()`, `getIFuncCall()`, `getIFuncThis()`, and `hasIFuncThis()`; `getTuple()` is an alias for operand 0 for the multi-matrix overload. |
| `CoopMatMulAdd` | `IRCoopMatMulAdd` | `matA, matB, matC, saturatingAccumulation` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 32306 | Fused multiply-add on cooperative matrices. |
| `CoopVecMatMulAdd` | `IRCoopVecMatMulAdd` | `input, inputInterpretation, inputInterpretationPackingFactor, matrixPtr, matrixOffset, matrixInterpretation, k, memoryLayout, transpose, matrixStride, biasPtr?, biasOffset?, biasInterpretation?` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 34886, 34900, 34914, 34931, 35582, 35596 | Cooperative-vector matrix-multiply-add with optional bias. |
| `CoopVecOuterProductAccumulate` | `IRCoopVecOuterProductAccumulate` | `matrixPtr, matrixOffset, a, b, memoryLayout, matrixInterpretation, matrixStride` | | `__intrinsic_op` on the cooperative-vector outer-product intrinsic, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 34948, 34959, 35613 | Accumulates the outer product of `a` and `b` into a matrix in memory. |
| `CoopVecReduceSumAccumulate` | `IRCoopVecReduceSumAccumulate` | `bufferPtr, offset, value` | | `__intrinsic_op` on the cooperative-vector reduce-sum intrinsic, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 34970, 34977, 35624 | Accumulates a reduce-sum into a memory location. |

### Wave intrinsics

Only the three *mask* opcodes live here; the rest of the wave intrinsics
stay as core-module calls until backend emit.

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `waveGetActiveMask` | `IRWaveGetActiveMask` | — | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 16939 | Mask of currently active lanes. |
| `waveMaskBallot` | `IRWaveMaskBallot` | `mask, condition` | | `IRBuilder::emitWaveMaskBallot` from [slang-ir-synthesize-active-mask.cpp](../../../../source/slang/ir-passes/slang-ir-synthesize-active-mask.cpp) lines 750, 1217, 1796, 1833 | Mask of lanes in `mask` for which `condition` holds; the active-mask synthesis pass threads these through control flow for CUDA. |
| `waveMaskMatch` | `IRWaveMaskMatch` | `mask, value` | | `IRBuilder::emitWaveMaskMatch` from the same pass, line 1450 | Mask of lanes in `mask` sharing the same `value`. |

### Raytracing payload

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `getOptiXRayPayloadPtr` | `IRGetOptiXRayPayloadPtr` | — | H | [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) lines 2560, 2575 | Pointer to the OptiX payload struct reassembled from payload registers. |
| `getOptiXHitAttribute` | `IRGetOptiXHitAttribute` | (2 unnamed) | | [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) line 2184 | Reads one hit attribute. Operand 0 is the *type* inst to fetch and operand 1 the attribute index — an unusual shape, since the type is normally the result type rather than an operand. |
| `getOptiXSbtDataPointer` | `IRGetOptiXSbtDataPtr` | — | | [slang-ir-optix-entry-point-uniforms.cpp](../../../../source/slang/ir-passes/slang-ir-optix-entry-point-uniforms.cpp) line 230 | Pointer to the shader-binding-table record holding entry-point uniforms. Enumerator is `kIROp_GetOptiXSbtDataPtr`. |
| `getOptiXPayloadRegister` | `IRGetOptiXPayloadRegister` | (1 unnamed) | | [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) lines 1325-1432 and 1567-1615 | Reads one 32-bit OptiX payload register. |
| `setOptiXPayloadRegister` | `IRSetOptiXPayloadRegister` | (2 unnamed) | | [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) lines 1580-1700 | Writes one 32-bit OptiX payload register. |
| `reportOptiXIntersection` | `IRReportOptiXIntersection` | (variadic) | | `__intrinsic_op` on `__reportOptiXIntersection`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 21685, called from the `cuda` arm of `ReportHit`; rewritten by `legalizeOptiXReportIntersections`, [slang-ir-legalize-varying-params.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-varying-params.cpp) line 2320 | Write side of a portable `ReportHit` on OptiX. The core-module call has three operands (`tHit`, `hitKind`, one `attributes` aggregate); the legalization pass replaces it with one whose operands 2..N are the aggregate's scalar leaves, and `slang-emit-cuda.cpp` (line 1452) emits `optixReportIntersection(tHit, hitKind, a0..aN)`. |
| `metalTraceRay` | `IRMetalTraceRay` | `accelerationStructure, descriptor, rayFlags, instanceMask, sbtOffset, sbtStride, missIndex, rayOrigin, rayTMin, rayDirection, rayTMax, payload`, optional `time` | | `__intrinsic_op(metalTraceRay)` on the internal `__metalTraceRay` and `__metalTraceRayMotion` of the portable ray-tracing module ([trace.slang](../../../../source/standard-modules/raytracing/portable/trace.slang) lines 40 and 82), reached from the `RayTracer<Schema>` extensions | Portable Metal trace operation. No `time` operand means traversal without motion, and a present `time`, including zero, means motion. The `descriptor` is a `TraceProgramDescriptor<Schema>` (see [types.md](types.md)), whose type keeps the schema and its witness, and the `payload` pointer keeps its concrete type. See [`metalTraceRay`](#metaltraceray). |
| `GetVulkanRayTracingPayloadLocation` | `IRGetVulkanRayTracingPayloadLocation` | (1 unnamed) | | `__intrinsic_op` on `__callablePayloadLocation`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 21353 | Location index assigned to a Vulkan raytracing / callable payload. |

What produces `getOptiXSbtDataPointer` is *where* a uniform is
declared, not how large it is. Only an entry-point `uniform`
**parameter**, on a stage other than compute, is collected into the SBT
record; one scalar is enough:

```slang
struct Payload { float3 color; };

[shader("closesthit")]
void ch(inout Payload p, uniform float scale)
{
    p.color = float3(scale, scale, scale);
}
```

With `-target cuda -stage closesthit -entry ch`, the opcode first
appears in the dump after `collectOptiXEntryPointUniformParams`, as
`getOptiXSbtDataPointer` typed
`ConstantBuffer(%ShaderRecordParams, DefaultLayout)`, and the emitted
CUDA reads
`((ShaderRecordParams_0*)optixGetSbtDataPointer())->scale_0`. Two
nearby shapes do *not* produce it: a module-scope `uniform` global
becomes an ordinary `global_param` read out of the CUDA global
parameter block, and a `compute` entry point is skipped by the pass —
its `uniform` parameter becomes a kernel launch argument.

### Descriptor heaps

| Opcode | C++ wrapper | Operands | Flags | AST origin | Summary |
| --- | --- | --- | --- | --- | --- |
| `LoadResourceDescriptorFromHeap` | `IRLoadResourceDescriptorFromHeap` | `index` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 29737 | Loads a resource descriptor by heap index; see [`LoadResourceDescriptorFromHeap`](#loadresourcedescriptorfromheap). |
| `LoadSamplerDescriptorFromHeap` | `IRLoadSamplerDescriptorFromHeap` | `index` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 29733 | Loads a sampler descriptor by heap index. |
| `SPIRVLoadDescriptorFromHeap` | `IRSPIRVLoadDescriptorFromHeap` | `heap, index` | | `__intrinsic_op`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 29741 (`__spirvLoadDescriptorFromHeap`), plus `IRBuilder::emitLoadDescriptorFromHeap` ([slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) line 3360; callers include [slang-ir-spirv-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-spirv-legalize.cpp) lines 1393, 1920, 1924 and [slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp) line 1436) | Loads a descriptor out of an explicit SPIR-V heap array. |
| `SPIRVLoadTexelPointerFromHeap` | `IRSPIRVLoadTexelPointerFromHeap` | `heap, index, textureType, coord, sampleIndex` | | `IRBuilder::emitSPIRVLoadTexelPointerFromHeap` from [slang-ir-spirv-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-spirv-legalize.cpp) line 1549 | Forms a texel pointer directly from a heap descriptor so an atomic can target a bindless image. |
| `SPIRVResourceHeap` | `IRSPIRVResourceHeap` | — | H | `__intrinsic_op` on `__spirvResourceHeap`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 29747; also `IRBuilder::emitSPIRVResourceDescriptorHeap` from [slang-ir-spirv-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-spirv-legalize.cpp) line 1922 | The implicit SPIR-V resource-descriptor array. |
| `SPIRVSamplerHeap` | `IRSPIRVSamplerHeap` | — | H | `__intrinsic_op` on `__spirvSamplerHeap`, hlsl.meta.slang line 29744; also `IRBuilder::emitSPIRVSamplerDescriptorHeap` from the same site, line 1926 | The implicit SPIR-V sampler-descriptor array. |

The surface behind these rows is `DescriptorHandle<T>`, dereferenced through
`defaultGetDescriptorFromHandle`
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 29904-29943). Under `-capability spvDescriptorHeapEXT` its heap case calls
`__spirvLoadDescriptorFromHeap(__spirvResourceHeap(), handle.x)` (or
`__spirvSamplerHeap()`), so the heap opcodes are core-module intrinsics
(lines 29741-29748) present from linking onward. SPIR-V legalization
([slang-ir-spirv-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-spirv-legalize.cpp))
is a second producer: `processMakeCombinedTextureSamplerFromHandle`
(line 1909) and the image-subscript atomic path (line 1549). Backend
behavior is covered in [../pipeline/06-emit.md](../pipeline/06-emit.md).

The conversions between descriptor handles and integers
(`CastUInt2ToDescriptorHandle`, `CastDescriptorHandleToUInt64`,
`CastDescriptorHandleToResource`, and their inverses) are documented in
[values.md](values.md#conversions). The four untyped-handle casts
(`CastUIntToUntypedResourceHandle` and friends) are documented in
[misc.md](misc.md#untyped-descriptor-heap-handle-casts).

## Notable opcodes

### `imageSubscript`, `imageLoad`, and `imageStore`

`imageSubscript(image, coord, sampleCoord?)` is what the front end produces
for `image[coord]`. It is not the load itself — it models a *pointer to a
texel*, which is what makes `image[coord] = v` and `image[coord] += v` type
as lvalues. It comes from the `__ref` subscript accessor on `_Texture` in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) (line 6115 for
the single-coordinate form, line 6256 for the `[coord, sampleIndex]`
multi-sample form, and line 21173 for the buffer-shape extension), not from a dedicated `visitIndexExpr` case.

Most targets have no such pointer, so
[slang-ir-legalize-image-subscript.cpp](../../../../source/slang/ir-passes/slang-ir-legalize-image-subscript.cpp)
legalizes `Store` and `SwizzledStore` instructions whose address roots at an
`imageSubscript` (lines 250-260): a component or swizzle store emits
`imageLoad` (lines 160, 212) to fetch the original texel, applies the
update, then emits `imageStore` (lines 197, 225). The subscript is removed
only once it has no remaining uses (lines 200-203).
`imageLoad` therefore has **no** core-module origin at all — the only
caller of `IRBuilder::emitImageLoad` is that pass.

### `imageStore` carries undeclared operands

The Lua entry for `imageStore` declares exactly three operands, `image`,
`coord`, and `value`. The real instruction can be longer.
`IRBuilder::emitImageStore` ([slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp)
line 5919) takes a `ShortList<IRInst*>` and its doc comment spells the shape
out as `image, coord, value`, then an optional separate array coordinate and an
optional separate sample coordinate,
and the hand-written `IRImageStore` in
[slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h) (line 2028)
adds `hasAuxCoord1()` / `getAuxCoord1()` reading operand 3 — an operand the
Lua never mentions.

The producer that actually supplies it is the core module's Metal array
store, `__metalImageStoreArray(This val, vector<uint,N> location, T value,
uint arrayIndex)` at
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 5976,
whose fourth argument lands in operand 3. The Metal backend then emits
`tex.write(value, coord, auxCoord1)`
([slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp)
lines 1030-1041). Reading operand counts off the Lua
declaration alone will therefore understate this opcode.

### `imageGatherOffset`

`imageGatherOffset(sampledImage, location, component, offset)` gathers the
same `component` of the four texels surrounding `location`, displaced by a
whole-texel `offset`. The interesting operand is `offset`: it may be either
a compile-time constant or a runtime value, and the backends distinguish the
two cases (see [../pipeline/06-emit.md](../pipeline/06-emit.md)). It is the
its only producer is the `__intrinsic_op`
declaration at
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 2811.

### `sample` and `sampleGrad`

`sample(texture, sampler, coord)` and
`sampleGrad(texture, sampler, coord, gradX)` are declared in the Lua at
lines 1785-1786 and have full generated wrappers, but at this commit **no
code creates them**, and no emitter consumes them: `rg kIROp_Sample` finds
the Lua entry, the stable-name table, the generated files, and one
classification, `doesOpReadResourceContents` in
[slang-ir-util.cpp](../../../../source/slang/ir/slang-ir-util.cpp) (lines 3865-3866), which lists them among the dedicated resource-reading opcodes. Texture sampling
reaches the backends as ordinary core-module calls with a
`TargetIntrinsicDecoration`, not through these opcodes. A `sample` in an IR dump
therefore indicates a producer outside the core module.

### Unused texture-access helpers

The same holds for the six texture-access helpers at Lua lines 1860-1865.
`IsTextureAccess`, `IsTextureScalarAccess`, and `IsTextureArrayAccess` have
no reference anywhere outside the Lua and generated files.
`ExtractTextureFromTextureAccess`, `ExtractCoordFromTextureAccess`, and
`ExtractArrayCoordFromTextureAccess` do have core-module declarations
(`__extractTextureFromTextureAccess` and friends,
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 12944-12956), but nothing in the core module or the compiler calls them, so
they can only appear if user code names the underscore-prefixed intrinsic
directly. No backend consumes any of the six.

### `byteAddressBufferStore` operand naming

The Lua entry (line 1477) reads
`operands = { { "buffer" }, { "offset" }, { "value" }, { "alignment" } }`,
but the comment two lines above it, `IRBuilder::emitByteAddressBufferStore`
([slang-ir.cpp](../../../../source/slang/ir/slang-ir.cpp) lines 3341 and 3350), and every consumer all agree on the opposite order —
`buffer, offset, alignment, value`. The builder's three-argument overload
inserts a literal `0` alignment at index 2 and puts the value at index 3;
the C-like emitter
([slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) line 3123) writes `.Store(getOperand(1), getOperand(count - 1))`.

Because the FIDDLE accessors are generated straight from the Lua names,
`IRByteAddressBufferStore::getValue()` returns the **alignment** and
`getAlignment()` returns the **value**. Nothing calls either accessor
today, so the mismatch is latent rather than an active miscompile, but the
first caller to trust the names will get the wrong operand. Use
`getOperand(2)` for alignment and `getOperand(3)` for the value.

### `rwstructuredBufferGetElementPtr`

`rwstructuredBufferGetElementPtr(base, index)` is the lvalue counterpart of
`rwstructuredBufferLoad`, returning a pointer to element `index` so that
ordinary `Store`, `FieldAddress`, and `GetElementPtr` opcodes can be
chained onto it. Without it, mutating one field of a struct held in a
`RWStructuredBuffer<S>` would require reading the whole struct, editing it,
and writing it all back. It has two origins: the explicit
buffer-pointer intrinsics at
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 6670 and 6674, and the `__ref` subscript accessor at line 8111 that makes
`buf[i].field = v` work.

### The atomic memory-order operand

The Lua `operands` list for `atomicAdd` is just `{ ptr, val }`, yet every
core-module declaration takes a third argument —
`__atomic_add<T>(__ref T val, T value, MemoryOrder order = MemoryOrder.Relaxed)`.
Because the default is materialized at the call site during checking, the
operand is always present in the lowered IR; it simply has no name in the
Lua, so no `getMemoryOrder()` accessor is generated and the hand-written
wrappers in [slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h)
(`IRAtomicOperation` at line 1859 through `IRAtomicExchange` at line 1901)
do not add one either.

Backends therefore index it positionally. The layout is: `atomicLoad`,
`atomicInc`, and `atomicDec` put the order at operand 1; `atomicStore`,
`atomicExchange`, and the seven read-modify-write atomics put it at operand
2; `atomicCompareExchange` puts the success order at operand 3 and the
failure order at operand 4. Those positions are exactly what
[slang-emit-spirv.cpp](../../../../source/slang/emission/slang-emit-spirv.cpp)
passes to `emitMemorySemanticMask` at lines 5691, 5711, 5734, 5763, 5787,
5778, 5780, and 5809.

### `atomicCompareExchange`

`atomicCompareExchange` is the only atomic with two memory orders. The Lua
names the first three operands `ptr`, `expected`, and `desired`; operands 3
and 4 are the success and failure orders, matching the core-module
signature `compareExchange(T compareValue, T newValue, MemoryOrder
successOrder, MemoryOrder failOrder)` at
[core.meta.slang](../../../../source/slang/core.meta.slang) line 4256. The
core module documents two constraints the IR does not enforce:
`successOrder` must be at least as strong as `failOrder`, and `failOrder`
may not be `Release` or `AcquireRelease`. The result is the value that was
previously stored, so callers compare it against `expected` to learn
whether the swap happened.

### `Interlocked*` is a wrapper, not an opcode

HLSL's `InterlockedAdd`, `InterlockedAnd`, `InterlockedOr`,
`InterlockedXor`, `InterlockedMax`, `InterlockedMin`, and
`InterlockedExchange` are not `__intrinsic_op` declarations. They are
`[ForceInline]` Slang functions generated by a loop in
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) (lines 12959-13025) whose bodies call the corresponding `__atomic_*` intrinsic:

For example, `InterlockedAdd` is a function whose body is
`original_value = __atomic_add(dest, value);`. The practical consequence when reading a dump: immediately after AST
lowering you see `call %InterlockedAdd(...)`, not `atomicAdd`. The opcode
appears only once inlining has run. If you want a surface that lowers
straight to the opcode, use `Atomic<T>` — `counter.add(1)` becomes an
`atomicAdd` with no intervening call.

#### The same pattern, elsewhere on this page

`Interlocked*` is the clearest case but not the only one. Whenever the
`__intrinsic_op` sits on an underscore-prefixed declaration and the
public name is an ordinary Slang function that calls it, the opcode is
absent from the lowering snapshot and appears only after inlining:

| Opcode | Public surface | Where the `__intrinsic_op` actually sits |
| --- | --- | --- |
| `waveGetActiveMask` | `WaveGetActiveMask()` | `__WaveGetActiveMask()`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 16939-16940, called from the wrapper at 16945-16963 |
| `imageSubscript` | `rwtex[coord]` | the core-module `__ref` subscript accessor, so the subscript is still a call until that accessor is inlined |
| `StructuredBufferGetDimensions` | `sBuf.GetDimensions(count, stride)` | inside the core-module `GetDimensions` body, never at the call site |
| `atomicAdd` and friends, from `atomic_reduce` | the `[ForceInline]` `__target_switch` body | the switch body is still a call immediately after lowering; the unused-result `atomicAdd` the section describes appears once inlining has run |

An `AST origin` cell naming an `__intrinsic_op` line tells you where the
opcode is *declared*, not the earliest IR in which you can observe it.

### `getNaturalStride` and `getNaturalAlignment`

These two form a family and are documented together here because their
shared operand name is misleading. The Lua names the single operand `type`,
but it is a **value**, not a type inst: the core-module declarations are
`int __naturalStrideOf_impl(T v)` and `int __naturalAlignmentOf_impl(T v)`
([core.meta.slang](../../../../source/slang/core.meta.slang) lines 4124 and 4135), and the `[__unsafeForceInlineEarly]` wrappers `__naturalStrideOf<T>()`
and `__naturalAlignmentOf<T>()` pass `__declVal<T>()` — a placeholder value
of the type. The opcode inspects the operand's type, not the operand.

`getNaturalStride` yields the byte stride of `T`'s natural layout;
`getNaturalAlignment` yields the largest power-of-two alignment that layout
guarantees, so `float4` gives 16, `float2` and `half4` give 8, and `float3`
gives 4 because its 12-byte stride is not a power of two. Both are folded
to literals by
[slang-ir-peephole.cpp](../../../../source/slang/ir-passes/slang-ir-peephole.cpp)
(lines 2008 and 2034) and neither survives to emit.

`getNaturalAlignment` is documented here rather than on
[misc.md](misc.md#size-alignment-count) because it is the same family as
`getNaturalStride`, which this page already owns. Its Lua neighbour
`nodeOutputRecordGetElementPtr` (line 1520) belongs to the work-graph
record machinery and stays on
[misc.md](misc.md#work-graph-records-and-barrier-flags).

### `nonUniformResourceIndex`

`nonUniformResourceIndex(index)` is the IR form of HLSL's
`NonUniformResourceIndex`. It is a value-level identity — result and
operand share a type — that exists purely to carry the information that
the index diverges across lanes, so backends can scalarize the access
correctly (SPIR-V attaches a `NonUniform` decoration; HLSL re-emits the
intrinsic). It has three `__intrinsic_op` declaration sites:
[hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 15351 for
`NonUniformResourceIndex` on `__BuiltinArithmeticType`, line 29954 for
`nonuniform` on `DescriptorHandle<T>`, and
[glsl.meta.slang](../../../../source/slang/glsl.meta.slang) line 10528 for
the GLSL spelling. HLSL's permission to wrap non-integer types is a separate,
deprecated overload (`hlsl.meta.slang` line 15362) that returns its argument
unchanged and creates no opcode.

### `LoadResourceDescriptorFromHeap`

`LoadResourceDescriptorFromHeap(index)` indexes a bindless resource heap.
The single operand is the heap index; the *result type* carries the
resource type the descriptor is to be interpreted as, which is how the
backend knows which descriptor cast to emit. On D3D12 that is enough,
because the heap is implicit. SPIR-V needs the heap array to be named, so
`SPIRVLoadDescriptorFromHeap(heap, index)` takes it as an explicit operand
and `SPIRVResourceHeap` / `SPIRVSamplerHeap` are the hoistable
nullary opcodes that stand for the two implicit arrays.

### `global_param` and `EntryPointParamDecoration` (cross-link)

The shader-IO hierarchy bottoms out at `global_param`, whose enumerator is
`kIROp_GlobalParam` — the one place in this family where the Lua key and
the `struct_name` differ enough to trip up a search. Its structural role is
covered in [structure.md](structure.md#global-state). Entry-point
provenance is not a separate opcode: it is an `EntryPointParamDecoration`
attached to the `global_param`. A shader parameter's layout is likewise
referenced by a child `IRLayoutDecoration` whose operand 0 is the
`IRVarLayout` ([slang-ir-insts.h](../../../../source/slang/ir/slang-ir-insts.h)
lines 1798-1810); see [metadata.md](metadata.md#varlayout-and-entrypointlayout).
An `IREntryPointLayout` is attached to the entry-point function instead.

### `ControlBarrier` vs `GroupMemoryBarrierWithGroupSync`

These two look like a matched pair but only one of them is live.
`ControlBarrier` is synthesized by
[slang-ir-glsl-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-glsl-legalize.cpp)
(line 1350) when legalization needs to insert a sync point, and both the
GLSL and SPIR-V backends emit it.

`GroupMemoryBarrierWithGroupSync` has **no producer** at this commit. The
core-module function of the same name
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) line 12922)
is implemented with `__intrinsic_asm` per target, not `__intrinsic_op`, so
calling it never creates the opcode. The only reference is a consumer arm
in [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp)
(line 2897) that cannot currently be reached.

### The `metalSet*` builder helpers

All three Metal mesh-output opcodes have a core-module producer: the
`__intrinsic_op` declarations at
[core.meta.slang](../../../../source/slang/core.meta.slang) lines 2752
(`MetalSetVertex`), 2779 (`MetalSetIndices`) and 2817
(`MetalSetPrimitive`). A `-target metal -stage mesh` compile puts all
three in the IR dump, and
[slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp)
consumes them.

What *is* unused is the pair of `IRBuilder` helpers, and they are worth
a warning on their own. The `IRBuilder::emitMetalSetPrimitive` and
`emitMetalSetIndices` helpers that would create them are declared and
defined but never called, and both pass `kIROp_MetalSetVertex` to
`createInst` rather than their own opcode, so they would produce the wrong
instruction if they were called. Since the opcodes themselves are produced
from the core module rather than through these helpers, the defect is
latent; it is noted here so a reader is not misled by the helper names into
using them.

### `metalTextureFence`

`metalTextureFence(texture)` orders one thread's accesses to an
`access::read_write` Metal texture. MSL makes a thread's write to such a
texture visible to its later reads only after a `fence()` on it (MSL 4.1
section 6.13.17), whereas HLSL, SPIR-V and WGSL order these accesses
implicitly. No source construct names the opcode.
`insertMetalTextureFences` in
[slang-emit.cpp](../../../../source/slang/slang-emit.cpp) (line 851)
inserts one fence after and one before each write, that is, each
`imageStore` and each texture atomic other than `atomicLoad` (for an
atomic, the texture comes from its `imageSubscript` operand, and the
leading fence goes before that address). The fence after the write is the
one MSL requires; the one before keeps the write from moving ahead of an
earlier read of the same texel, a write-after-read failure that Dawn
observed on Apple M1 hardware. A write-only texture is emitted as
`access::write`, which has no `fence()`, so the pass skips it.

The pass runs for Metal targets only (`slang-emit.cpp` line 2662), right
after `legalizeImageSubscript`, so that the read-modify-write sequence
for a partial texel store such as `tex[p].x = 1` gets fences too. It
sees every write because Metal texture stores in the core module lower
to `imageStore` or a texture atomic, never to an `__intrinsic_asm` string
(comment above `__metalImageStore`, [hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang)
line 5973). The Metal emitter writes `_slang_textureFence(texture)`
([slang-emit-metal.cpp](../../../../source/slang/emission/slang-emit-metal.cpp)
line 1046).

### `metalTraceRay`

`metalTraceRay` is the IR form of a portable Metal ray-trace call. The
portable ray-tracing module declares `__metalTraceRay` (no motion) and
`__metalTraceRayMotion` (extra `float time`), both with
`__intrinsic_op(metalTraceRay)`
([trace.slang](../../../../source/standard-modules/raytracing/portable/trace.slang)
lines 40 and 82). The `metal` arm of each `RayTracer<Schema>.trace`
overload calls them (lines 164 and 248), so `emitCallToDeclRef` lowers
the call straight to the opcode.

The Lua entry names twelve operands and one optional `time`. An absent
`time` means no motion, and a present one, even zero, means motion. The
`descriptor` operand has type `TraceProgramDescriptor<Schema>`, so its
type keeps the schema and its witness, including the motion model, and
the `payload` pointer keeps its concrete type. The Lua comment says a
later Metal lowering consumes the operation before native entry-point
legalization. At this commit no pass or emitter does, and the module
marks the intersector dispatch as a to-do, so the opcode is not yet
emitted.

### Sized and unsized buffers

Each of `StructuredBuffer<T>`, `RWStructuredBuffer<T>`,
`ByteAddressBuffer` and `RWByteAddressBuffer` has an unsized twin in the
core module (`__UnsizedStructuredBuffer<T>`, `__UnsizedRWStructuredBuffer<T>`,
`__UnsizedByteAddressBuffer`, `__UnsizedRWByteAddressBuffer`) with its own
IR type (see [types.md](types.md)). The low-level `__byteAddressBufferLoad`
and `__byteAddressBufferStore` intrinsics take the unsized type, so
`ByteAddressBuffer.Load` passes `this` through the implicit conversion
that is the `__init` carrying
`__intrinsic_op($(kIROp_SizedBufferToUnsizedBuffer))`
([hlsl.meta.slang](../../../../source/slang/hlsl.meta.slang) lines 173,
6718, 6923, 8036). The result has the matching unsized type and the same
element type, layout and access. The two types differ only in the retained
length, so the opcode disappears late:

| Stage | Behavior |
| --- | --- |
| Byte-address legalization ([slang-ir-byte-address-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-byte-address-legalize.cpp) line 1457) | A conversion of a byte-address buffer becomes a conversion of its equivalent structured buffer. |
| C-like emitters (`getFoldPolicy`, [slang-emit-c-like.cpp](../../../../source/slang/emission/slang-emit-c-like.cpp) line 1584; `defaultEmitInstExpr`, line 2721) | Except on CPU and CUDA, the instruction folds into its uses and the emitter writes its operand. WGSL cannot copy a storage buffer's runtime-sized array into a local variable. |
| CPU and CUDA | The buffers are prelude aggregates. `lowerCPUResourceTypes` ([slang-ir-lower-cpu-resource-types.cpp](../../../../source/slang/ir-passes/slang-ir-lower-cpu-resource-types.cpp) line 170) replaces the instruction with a `makeStruct` of the data pointer, and the C++ emitter ([slang-emit-cpp.cpp](../../../../source/slang/emission/slang-emit-cpp.cpp) line 1539) has a matching case that initializes the unsized aggregate from the `data` member. |
| SPIR-V | After type lowering gives both views one physical pointer type, the legalizer replaces each conversion with its operand ([slang-ir-spirv-legalize.cpp](../../../../source/slang/ir-passes/slang-ir-spirv-legalize.cpp) line 3056). |

## See also

- [../cross-cutting/ir-instructions.md](../cross-cutting/ir-instructions.md)
  — the IR schema, the op-flag bits (`H` hoistable, `P` parent, `G`
  global), how FIDDLE generates wrappers, and the workflow for adding an
  opcode. Note that opcodes serialize through the stable-name table in
  `slang-ir-insts-stable-names.lua`, so inserting a new opcode does not
  change what reaches disk.
- [types.md](types.md) — the resource, sampler, and buffer *types* these
  opcodes operate on, including the
  [nine-operand `TextureType`](types.md#texturetype-nine-operands) and the
  warning that `TextureFootprintType`'s operand named `elementType`
  actually holds the dimension count.
- [values.md](values.md) — `Var`, `FieldAddress`, `GetElementPtr`, `Store`
  and the rest of the [memory machinery](values.md#memory) that surrounds
  buffer and texture access, plus the
  [descriptor-handle conversions](values.md#conversions).
- [misc.md](misc.md) — the
  [untyped descriptor-heap handle casts](misc.md#untyped-descriptor-heap-handle-casts),
  the [barrier flag opcodes](misc.md#getenumbarriermemorytypeflags-and-getenumbarriersemanticflags),
  and the [work-graph record opcodes](misc.md#work-graph-records-and-barrier-flags)
  including `nodeOutputRecordGetElementPtr`.
- [metadata.md](metadata.md) — `varLayout`, `EntryPointLayout`,
  `userSemantic`, and `systemValueSemantic`, the layout opcodes that
  `IRLayoutDecoration` references.
- [decorations.md](decorations.md) —
  [`TargetIntrinsicDecoration`](decorations.md#targetintrinsic--targetintrinsicdecoration),
  which is how the sampling and wave intrinsics that have no opcode reach
  the backends, and the
  [binding decorations](decorations.md#layout-and-binding).
- [../pipeline/04-ast-to-ir.md](../pipeline/04-ast-to-ir.md) — how a
  resource method call becomes an `__intrinsic_op`-declared opcode.
- [../ast-reference/expressions.md](../ast-reference/expressions.md) — the
  `IndexExpr` and `InvokeExpr` nodes behind subscript and method-call
  lowering.
- [../pipeline/06-emit.md](../pipeline/06-emit.md) — how each backend
  consumes these opcodes.
- [../glossary.md](../glossary.md) — `target intrinsic`, `entry point`,
  `hoistable instruction`.
