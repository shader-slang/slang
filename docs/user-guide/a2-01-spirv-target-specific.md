---
layout: user-guide
permalink: /user-guide/spirv-target-specific
---

# SPIR-V-Specific Functionalities

This chapter provides information for SPIR-V-specific functionalities and behaviors.

## Experimental support for the older versions of SPIR-V

Slang's SPIR-V backend is stable when emitting SPIR-V 1.3 and later; however, support for SPIR-V 1.0, 1.1 and 1.2 is still experimental.
When targeting the older SPIR-V profiles, Slang may produce SPIR-V that uses the instructions and keywords that were introduced in the later versions of SPIR-V.

## Memory model

By default, the Slang compiler produces SPIR-V code using the GLSL450 memory model. The user can opt in to the Vulkan Memory Model by specifying `-capability vk_mem_model`. When using the API, the following lines can be added to explicitly specify the capability.

```
    slang::CompilerOptionEntry entry;
    entry.name = slang::CompilerOptionName::Capability;
    entry.value.kind = slang::CompilerOptionValueKind::String;
    entry.value.stringValue0 = "vk_mem_model";

    slang::SessionDesc sessionDesc = {};
    sessionDesc.compilerOptionEntries = &entry;
    sessionDesc.compilerOptionEntryCount = 1;
```

If the shader uses `CoopVec` or `CoopMat` intrinsics, then the Slang compiler will automatically use `vk_mem_model` capability.

## Combined texture sampler

Slang supports combined texture samplers such as `Sampler2D`.
Slang emits SPIR-V code with `OpTypeSampledImage` instruction.

For SPIR-V targets, explicit bindings may be provided through a single `vk::binding` decoration.

```
[[vk::binding(1,2)]]
Sampler2D explicitBindingSampler;
```

For other targets (HLSL or others) where combined texture samplers are _not_ supported intrinsically, they are emulated by Slang using separate objects for Texture and Sampler.
For explicit binding on such targets, you can specify two different register numbers for each: one for the texture register and another for the sampler register.

```
Sampler2D explicitBindingSampler : register(t4): register(s3);
```

## System-Value semantics

The system-value semantics are translated to the following SPIR-V code.

| SV semantic name               | SPIR-V Code                                      |
| ------------------------------ | ------------------------------------------------ |
| `SV_Barycentrics`              | `BuiltIn BaryCoordKHR`                           |
| `SV_ClipDistance<N>`           | `BuiltIn ClipDistance`                           |
| `SV_CullDistance<N>`           | `BuiltIn CullDistance`                           |
| `SV_Coverage`                  | `BuiltIn SampleMask`                             |
| `SV_CullPrimitive`             | `BuiltIn CullPrimitiveEXT`                       |
| `SV_Depth`                     | `BuiltIn FragDepth`                              |
| `SV_DepthGreaterEqual`         | `BuiltIn FragDepth`                              |
| `SV_DepthLessEqual`            | `BuiltIn FragDepth`                              |
| `SV_DispatchThreadID`          | `BuiltIn GlobalInvocationId`                     |
| `SV_DomainLocation`            | `BuiltIn TessCoord`                              |
| `SV_DrawIndex`<sup>\*</sup>    | `BuiltIn DrawIndex`                              |
| `SV_DeviceIndex`               | `BuiltIn DeviceIndex`                            |
| `SV_FragInvocationCount`       | `BuiltIn FragInvocationCountEXT`                 |
| `SV_FragSize`                  | `BuiltIn FragSizeEXT`                            |
| `SV_GSInstanceID`              | `BuiltIn InvocationId`                           |
| `SV_GroupID`                   | `BuiltIn WorkgroupId`                            |
| `SV_GroupIndex`                | `BuiltIn LocalInvocationIndex`                   |
| `SV_GroupThreadID`             | `BuiltIn LocalInvocationId`                      |
| `SV_InnerCoverage`             | `BuiltIn FullyCoveredEXT`                        |
| `SV_InsideTessFactor`          | `BuiltIn TessLevelInner`                         |
| `SV_InstanceID`<sup>\*\*</sup> | `BuiltIn InstanceIndex` - `BuiltIn BaseInstance` |
| `SV_IntersectionAttributes`    | _Not supported_                                  |
| `SV_IsFrontFace`               | `BuiltIn FrontFacing`                            |
| `SV_OutputControlPointID`      | `BuiltIn InvocationId`                           |
| `SV_PointSize`<sup>\*</sup>    | `BuiltIn PointSize`                              |
| `SV_PointCoord`<sup>\*</sup>   | `BuiltIn PointCoord`                             |
| `SV_Position`                  | `BuiltIn Position/FragCoord`                     |
| `SV_PrimitiveID`               | `BuiltIn PrimitiveId`                            |
| `SV_RenderTargetArrayIndex`    | `BuiltIn Layer`                                  |
| `SV_SampleIndex`               | `BuiltIn SampleId`                               |
| `SV_ShadingRate`               | `BuiltIn PrimitiveShadingRateKHR`                |
| `SV_StartVertexLocation`       | `BuiltIn BaseVertex`                             |
| `SV_StartInstanceLocation`     | `BuiltIn BaseInstance`                           |
| `SV_StencilRef`                | `BuiltIn FragStencilRefEXT`                      |
| `SV_Target<N>`                 | `Location`                                       |
| `SV_TessFactor`                | `BuiltIn TessLevelOuter`                         |
| `SV_VertexID`<sup>\*\*</sup>   | `BuiltIn VertexIndex` - `BuiltIn BaseVertex`     |
| `SV_ViewID`                    | `BuiltIn ViewIndex`                              |
| `SV_ViewportArrayIndex`        | `BuiltIn ViewportIndex`                          |
| `SV_VulkanInstanceID`          | `BuiltIn InstanceIndex`                          |
| `SV_VulkanSamplePosition`      | `BuiltIn SamplePosition`                         |
| `SV_VulkanVertexID`            | `BuiltIn VertexIndex`                            |

_Note_ that `SV_DrawIndex`, `SV_FragInvocationCount`, `SV_FragSize`, `SV_PointSize`, `SV_PointCoord` and `SV_VulkanSamplePosition` are Slang-specific semantics that are not defined in HLSL.
Also _note_ that `SV_InstanceID`/`SV_VertexID` count all instances/vertices in a draw call, unlike how `InstanceIndex`/`VertexIndex` is relative to `BaseInstance`/`BaseVertex`.
See [Using SV_InstanceID/SV_VertexID with SPIR-V target](#using-sv_instanceid-and-sv_vertexid-with-spir-v-target)

## Using SV_InstanceID and SV_VertexID with SPIR-V target

When using `SV_InstanceID` and `SV_VertexID` with SPIR-V target, it is equivalent to the difference between the index and base builtins.
This matches the behavior of D3D where `SV_InstanceID` and `SV_VertexID` start from zero for each draw call, while in SPIR-V,
`InstanceIndex` and `VertexIndex` include the base instance.

If you need direct access to `InstanceIndex` and `VertexIndex` values, use `SV_VulkanInstanceID` and `SV_VulkanVertexID` semantic names. These are supported for all targets except HLSL.
Alternatively you can use parameters with `SV_InstanceID`(or `SV_VertexID`) and `SV_StartInstanceLocation`(or `SV_StartVertexLocation`) semantics:

```slang
void myVertexShader(
    uint instanceID : SV_InstanceID,               // InstanceIndex - BaseInstance
    uint baseInstance : SV_StartInstanceLocation)   // BaseInstance
{
    // If you need InstanceIndex, just add them:
    uint instanceIndex = instanceID + baseInstance;

    // Use instanceID, baseInstance, or instanceIndex as needed
}
```

## Behavior of `discard` after SPIR-V 1.6

`discard` is translated to OpKill in SPIR-V 1.5 and earlier. But it is translated to OpDemoteToHelperInvocation in SPIR-V 1.6.
You can use OpDemoteToHelperInvocation by explicitly specifying the capability, "spvDemoteToHelperInvocationEXT".

As an example, the following command-line arguments can control the behavior of `discard` when targeting SPIR-V.

```
slangc.exe test.slang -target spirv -profile spirv_1_5 # emits OpKill
slangc.exe test.slang -target spirv -profile spirv_1_6 # emits OpDemoteToHelperInvocation
slangc.exe test.slang -target spirv -capability spvDemoteToHelperInvocationEXT -profile spirv_1_5 # emits OpDemoteToHelperInvocation
```

## Supported HLSL features when targeting SPIR-V

Slang supports the following HLSL feature sets when targeting SPIR-V.

- ray tracing,
- inline ray tracing,
- mesh shader,
- tessellation shader,
- geometry shader,
- wave intrinsics,
- barriers,
- atomics,
- and more

## Unsupported GLSL keywords when targeting SPIR-V

Slang doesn't support the following precision qualifiers in Vulkan.

- lowp : RelaxedPrecision, on storage variable and operation
- mediump : RelaxedPrecision, on storage variable and operation
- highp : 32-bit, same as int or float

Slang ignores the keywords above and all of them are treated as `highp`.

## Supported atomic types for each target

Shader Model 6.2 introduced [16-bit scalar types](https://github.com/microsoft/DirectXShaderCompiler/wiki/16-Bit-Scalar-Types) such as `float16` and `int16_t`, but they didn't come with any atomic operations.
Shader Model 6.6 introduced [atomic operations for 64-bit integer types and bitwise atomic operations for 32-bit float type](https://microsoft.github.io/DirectX-Specs/d3d/HLSL_SM_6_6_Int64_and_Float_Atomics.html), but 16-bit integer types and 16-bit float types are not a part of it.

[GLSL 4.3](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.30.pdf) introduced atomic operations for 32-bit integer types.
GLSL 4.4 with [GL_EXT_shader_atomic_int64](https://github.com/KhronosGroup/GLSL/blob/main/extensions/ext/GL_EXT_shader_atomic_int64.txt) can use atomic operations for 64-bit integer types.
GLSL 4.6 with [GLSL_EXT_shader_atomic_float](https://github.com/KhronosGroup/GLSL/blob/main/extensions/ext/GLSL_EXT_shader_atomic_float.txt) can use atomic operations for 32-bit float type.
GLSL 4.6 with [GLSL_EXT_shader_atomic_float2](https://github.com/KhronosGroup/GLSL/blob/main/extensions/ext/GLSL_EXT_shader_atomic_float2.txt) can use atomic operations for 16-bit float type.

SPIR-V 1.5 with [SPV_EXT_shader_atomic_float_add](https://github.com/KhronosGroup/SPIRV-Registry/blob/main/extensions/EXT/SPV_EXT_shader_atomic_float_add.asciidoc) and [SPV_EXT_shader_atomic_float_min_max](https://github.com/KhronosGroup/SPIRV-Registry/blob/main/extensions/EXT/SPV_EXT_shader_atomic_float_min_max.asciidoc) can use atomic operations for 32-bit float type and 64-bit float type.
SPIR-V 1.5 with [SPV_EXT_shader_atomic_float16_add](https://github.com/KhronosGroup/SPIRV-Registry/blob/main/extensions/EXT/SPV_EXT_shader_atomic_float16_add.asciidoc) can use atomic operations for 16-bit float type

|        | 32-bit integer | 64-bit integer  | 32-bit float          | 64-bit float     | 16-bit float     |
| ------ | -------------- | --------------- | --------------------- | ---------------- | ---------------- |
| HLSL   | Yes (SM5.0)    | Yes (SM6.6)     | Only bit-wise (SM6.6) | No               | No               |
| GLSL   | Yes (GL4.3)    | Yes (GL4.4+ext) | Yes (GL4.6+ext)       | Yes (GL4.6+ext)  | Yes (GL4.6+ext)  |
| SPIR-V | Yes            | Yes             | Yes (SPV1.5+ext)      | Yes (SPV1.5+ext) | Yes (SPV1.5+ext) |

## ConstantBuffer, StructuredBuffer and ByteAddressBuffer

Each member in a `ConstantBuffer` will be emitted as `uniform` parameter in a uniform block.
StructuredBuffer and ByteAddressBuffer are translated to a shader storage buffer with `readonly` access.
RWStructuredBuffer and RWByteAddressBuffer are translated to a shader storage buffer with `read-write` access.
RasterizerOrderedStructuredBuffer and RasterizerOrderedByteAddressBuffer will use an extension, `SPV_EXT_fragment_shader_interlock`.

If you need to apply a different buffer layout for individual `ConstantBuffer` or `StructuredBuffer`, you can specify the layout as a second generic argument. E.g., `ConstantBuffer<T, Std430DataLayout>`, `StructuredBuffer<T, Std140DataLayout>`, `StructuredBuffer<T, Std430DataLayout>`, `StructuredBuffer<T, ScalarDataLayout>` or `StructuredBuffer<T, CDataLayout>`.

Note that there are compiler options, "-fvk-use-scalar-layout" / "-force-glsl-scalar-layout", "-fvk-use-dx-layout" and "-fvk-use-c-layout".
These options do the same but they are applied globally.

## ParameterBlock for SPIR-V target

`ParameterBlock` is a Slang generic type for binding uniform parameters.
In contrast to `ConstantBuffer`, a `ParameterBlock<T>` introduces a new descriptor set ID for resource/sampler handles defined in the element type `T`.

`ParameterBlock` is designed specifically for D3D12/Vulkan/Metal/WebGPU, so that parameters defined in `T` can be placed into an independent descriptor table/descriptor set/argument buffer/binding group.

For example, when targeting Vulkan, when a ParameterBlock doesn't contain nested parameter block fields, it will always map to a single descriptor set, with a dedicated set number and every resource is placed into the set with binding index starting from 0. This allows the user application to create and pre-populate the descriptor set and reuse it during command encoding, without explicitly specifying the binding index for each individual parameter.

When both ordinary data fields and resource typed fields exist in a parameter block, all ordinary data fields will be grouped together into a uniform buffer and appear as a binding 0 of the resulting descriptor set.

## Push Constants

By default, a `uniform` parameter defined in the parameter list of an entrypoint function is translated to a push constant in SPIR-V, if the type of the parameter is ordinary data type (no resources/textures).
All `uniform` parameters defined in global scope are grouped together and placed in a default constant buffer. You can make a global uniform parameter laid out as a push constant by using the `[vk::push_constant]` attribute
on the uniform parameter. All push constants follow the std430 layout by default.

Each entry point lays out its own `uniform` parameters starting at byte 0, so a vertex and a fragment entry point that are used in one pipeline share the same push-constant bytes by default.
To give the stages different bytes, put `[vk::offset(N)]` on an entry-point `uniform` parameter. The parameter starts at byte `N`, and the parameters after it follow it.
Reflection reports these parameter offsets, so a host that writes push constants through reflection writes the bytes that the shader reads. Reflection does not yet apply `[vk::offset]` to the fields of a struct.
The attribute has no effect on targets other than SPIR-V and GLSL.

```hlsl
[shader("vertex")]
VertexOutput vertexMain(uint vertexID : SV_VertexID, uniform float2* vertices) { ... } // bytes 0-7

[shader("fragment")]
float4 fragmentMain(VertexOutput input,
                    [vk::offset(8)] uniform uint textureIndex, // byte 8
                    uniform uint samplerIndex) : SV_Target      // byte 12
{ ... }
```

The compiler checks the offsets: error 31167 reports `[vk::offset]` on a varying entry-point parameter, error 31168 reports an `N` that is negative or larger than 2147483647, error 31169 reports an `N` that is not a multiple of the parameter's alignment, and error 31170 reports two `uniform` parameters of one entry point that share bytes.

Vulkan allows an entry point to statically use at most one push-constant block.
The compiler reports error 39033 when an entry point uses more than one, for example when a compute or rasterization entry point reads both a global `[vk::push_constant]` parameter and its own `uniform` parameters.
The check applies to SPIR-V and to GLSL output, including `-emit-spirv-via-glsl`.
A block counts as used when the entry point, or a function it calls, refers to it in code that Slang's own dead-code elimination keeps. A read inside a branch that a constant condition removes does not count, but a read in a function called with an argument that makes the read unreachable still counts. With `-g`, an entry point's `uniform` parameters count even when the code never reads them, because Slang loads their values so that a debugger can show them.
For GLSL output with `-preserve-params`, a module with two or more push-constant blocks omits the blocks that no code uses, because glslang counts every declared block; a module with a single push-constant block keeps it.

## Specialization Constants

You can specify a global constant to translate into a SPIR-V specialization constant with the `[SpecializationConstant]` attribute.
For example:

```csharp
[SpecializationConstant]
const int myConst = 1; // Maps to a SPIR-V specialization constant
```

By default, Slang will automatically assign `constant_id` number for specialization constants. If you wish to explicitly specify them, use `[vk::constant_id]` attribute:

```csharp
[vk::constant_id(1)]
const int myConst = 1;
```

Alternatively, the GLSL `layout` syntax is also supported by Slang:

```glsl
layout(constant_id = 1) const int MyConst = 1;
```

SPIR-V stores the default value of a specialization constant as a literal, so the default value must be a compile-time constant.
The compiler reports error 57008 when the default value depends on another specialization constant or on a call to a function.
The check applies to SPIR-V and to GLSL output, including `-emit-spirv-via-glsl`.
A value that is computed from specialization constants can be a `static const` instead:

```csharp
[SpecializationConstant]
const bool useHighQuality = true;

// error 57008: the default value depends on `useHighQuality`.
// [SpecializationConstant]
// const int sampleCount = useHighQuality ? 16 : 4;

// Computed from the value that `useHighQuality` is specialized to.
static const int sampleCount = useHighQuality ? 16 : 4;
```

## SPIR-V specific Attributes

DXC supports a few attributes and command-line arguments for targeting SPIR-V. Similar to DXC, Slang supports a few of the attributes as follows:

### [[vk]]

Similar to `binding` layout qualifier in Vulkan. It specifies the uniform buffer binding point, and the descriptor set for Vulkan.

This attribute may be placed on a global shader parameter or on an entry-point parameter. When placed on an entry-point resource parameter, the requested `binding` and `set` are honored on Khronos targets (SPIR-V and GLSL) and on WGSL; parameters without an explicit binding are allocated automatically into the default set, and an overlapping explicit binding is diagnosed just as for global parameters. On targets that do not support this (for example D3D/HLSL), the attribute on an entry-point parameter is ignored with a warning.

### [[vk]]

Same as `location` layout qualifier in Vulkan. For vertex shader inputs, it specifies the number of the vertex attribute from which input values are taken. For inputs of all other shader types, the location specifies a vector number that can be used to match against outputs from a previous shader stage.

### [[vk]]

Same as `index` layout qualifier in Vulkan. It is valid only when used with [[location(X)]]. For fragment shader outputs, the location and index specify the color output number and index receiving the values of the output. For outputs of all other shader stages, the location specifies a vector number that can be used to match against inputs in a subsequent shader stage.

### [[vk]]

Same as `input_attachment_index` layout qualifier in Vulkan. It selects which subpass input is being read from. It is valid only when used on subpassInput type uniform variables.

### [[vk]]

Same as `push_constant` layout qualifier in Vulkan. It is applicable only to a uniform block and it will be copied to a special memory location where the GPU may have more direct access.

### [vk::image_format(format : String)]

Same as `[[vk::image_format("XX")]]` layout qualifier in DXC. Vulkan/GLSL allows the format string to be specified without the keyword, `image_format`. Consider the following Slang code, as an example,

```csharp
[vk::image_format("r32f")] RWTexture2D<float> typicalTexture;
```

It will generate the following GLSL,

> layout(r32f) uniform image2D typicalTexture_0;

Or it will generate the following SPIR-V code,

> %18 = OpTypeImage %float 2D 2 0 0 2 R32f

### [vk::shader_record]

Same as `shaderRecordEXT` layout qualifier in [GL_EXT_ray_tracing extension](https://github.com/KhronosGroup/GLSL/blob/main/extensions/ext/GLSL_EXT_ray_tracing.txt).
It can be used on a buffer block that represents a buffer within a shader record as defined in the Ray Tracing API.

## Multiple entry points support

To use multiple entry points, you will need to use a compiler option, `-fvk-use-entrypoint-name`.

Because GLSL requires the entry point to be named, "main", a GLSL shader can have only one entry point.
The default behavior of Slang is to rename all entry points to "main" when targeting SPIR-V.

When there are more than one entry point, the default behavior will prevent a shader from having more than one entry point.
To generate a valid SPIR-V with multiple entry points, use `-fvk-use-entrypoint-name` compiler option to disable the renaming behavior and preserve the entry point names.

## Global memory pointers

Slang supports global memory pointers when targeting SPIR-V. See [an example and explanation](03-convenience-features.md#pointers-limited).

`float4*` in user code will be translated to a pointer in PhysicalStorageBuffer storage class in SPIR-V.
When a Slang module uses a pointer type, the resulting SPIR-V will use the SpvAddressingModelPhysicalStorageBuffer64 addressing mode. Modules that do not use pointers will use SpvAddressingModelLogical addressing mode.

## Matrix type translation

An m-row-by-n-column matrix in Slang, represented as float`m`x`n` or matrix<T, m, n>, is translated to OpTypeMatrix (OpTypeVector(T, n), m) in SPIR-V. Note that in SPIR-V terminology, this type is referred to as an m-column-by-n-row matrix.

The swap of row and column terminology may seem to be confusing at first, but this is the only translation without needing extra operations that may have negative performance consequences. For example, consider the following Slang code:

```
float3x4 v;
for (int i = 0; i < 3; ++i)
{
  for (int j = 0; j < 4; ++j)
  {
    v[i][j] = i * 4 + j;
  }
}
```

The Slang shader above can iterate each element of a `float3x4` matrix. This is similar to how a multi-dimensional array is handled in C and HLSL. When a matrix type is `float3x4`, the first dimension indexing, `i`, corresponds to the first value specified in the matrix type `3`. And the second dimension indexing, `j`, corresponds to the second value specified in the matrix type `4`.

A matrix in Slang can also be seen as an array of a vector type. And the following code is same as above.

```
float3x4 v;
for (int i = 0; i < 3; ++i)
{
  v[i] = float4(0, 1, 2, 3);
  v[i] += i * 4;
}
```

For the given example above, when targeting SPIR-V, Slang emits a matrix that consists of three vectors each of which has four elements,

```
%float = OpTypeFloat 32
%v4float = OpTypeVector %float 4 ; <= float4 type
%mat3v4float = OpTypeMatrix %v4float 3 ; <= three of float4
```

An alternative way to emit SPIR-V code is to emit four vectors, each with three elements. Slang doesn't do this, but it is a more direct translation because SPIR-V spec defines OpTypeMatrix to take "Column Count" not row.

```
; NOT SLANG EMITTED CODE
%v3float = OpTypeVector %float 3 ; <= float3 type
%mat4v3float = OpTypeMatrix %v3float 4 ; <= four of float3
```

However, this results in a more complicated access pattern to the elements in a matrix, because `v[i]` will no longer correspond to a vector natively when emitted to SPIR-V.

Another way to put it, Slang treats column as row and row as column when targeting GLSL or SPIR-V. This is the same as [how DXC handles a matrix when emitting SPIR-V](https://github.com/Microsoft/DirectXShaderCompiler/blob/main/docs/SPIR-V.rst#appendix-a-matrix-representation).

Due to the swap of row and column in terminology, the matrix multiplication needs to be performed a little differently. Slang translates a matrix multiplication, `mul(mat1, mat2)`, to `transpose(mul(transpose(mat2), transpose(mat1)))` when targeting SPIR-V.

Note that the matrix translation explained above is orthogonal to the memory layout of a matrix. The memory layout is related to how CPU places matrix values in the memory and how GPU reads them. It is like how `std140` or `std430` works. DXC by default uses `column_major` memory layout, and Slang uses row-major memory layout. For more information about the matrix memory layout, please see [a1-01-matrix-layout](a1-01-matrix-layout.md).

## Legalization

Legalization is a process where Slang applies a slightly different approach to translate the input Slang shader to the target.
This process allows Slang shaders to be written in a syntax that SPIR-V may not be able to achieve natively.

Slang allows using opaque resource types as members of a struct. These members will be hoisted out of struct types and become global variables.

Slang allows functions that return any resource types as a return type or `out` parameter as long as things are statically resolvable.

Slang allows functions that return arrays. These functions will be converted to return the array via an out parameter in SPIR-V.

Slang allows putting scalar/vector/matrix/array types directly as element type of a constant buffer or structured buffers. Such element types will be wrapped in a struct type when emitting to SPIR-V.

When RasterizerOrder resources are used, the order of the rasterization is guaranteed by the instructions from `SPV_EXT_fragment_shader_interlock` extension.

A `StructuredBuffer` with a primitive type such as `StructuredBuffer<int> v` is translated to a buffer with a struct that has the primitive type, which is more like `struct Temp { int v; }; StructuredBuffer<Temp> v;`. It is because, SPIR-V requires buffer variables to be declared within a named buffer block.

When `pervertex` keyword is used, the given type for the varying input will be translated into an array of the given type whose element size is 3. It is because each triangle consists of three vertices.

## Tessellation

In HLSL and Slang, Hull shader requires two functions: a Hull shader and patch function.
A typical example of a Hull shader will look like the following.

```
// Hull Shader (HS)
[domain("quad")]
[patchconstantfunc("constants")]
HS_OUT main(InputPatch<VS_OUT, 4> patch, uint i : SV_OutputControlPointID)
{
  ...
}
HSC_OUT constants(InputPatch<VS_OUT, 4> patch)
{
  ...
}
```

When targeting SPIR-V, the patch function is merged as a part of the Hull shader, because SPIR-V doesn't have the same concept as `patchconstantfunc`.
The function used for `patchconstantfunc` should be called only once for each patch.

As an example, the Hull shader above will be emitted as follows:

```
void main() {
    ...
    main(patch, gl_InvocationID);
    barrier(); // OpControlBarrier
    if (gl_InvocationID == 0)
    {
        constants(patch);
    }
}
```

This behavior is the same as [how DXC translates Hull shader from HLSL to SPIR-V](https://github.com/Microsoft/DirectXShaderCompiler/blob/main/docs/SPIR-V.rst#patch-constant-function).

## SPIR-V specific Compiler options

The following compiler options are specific to SPIR-V.

### -emit-spirv-directly

Generate SPIR-V output directly (default)
It cannot be used with -emit-spirv-via-glsl

### -emit-spirv-via-glsl

Generate SPIR-V output by compiling to GLSL source first, then using the glslang compiler to produce SPIR-V from the GLSL.
It cannot be used with -emit-spirv-directly

### -g

Include debug information in the generated code, where possible.
When targeting SPIR-V, this option emits [SPIR-V NonSemantic Shader DebugInfo Instructions](https://github.com/KhronosGroup/SPIRV-Registry/blob/main/nonsemantic/NonSemantic.Shader.DebugInfo.asciidoc).

### -O<optimization-level>

Set the optimization level.
Under `-O0` option, Slang will not perform extensive inlining for all function calls, instead it will preserve the call graph as much as possible to help with understanding the SPIR-V structure and diagnosing any downstream toolchain issues.

### -fvk-{b|s|t|u}-shift <N> <space>

For example '-fvk-b-shift <N> <space>' shifts by N the inferred binding
numbers for all resources in 'b' registers of space <space>. For a resource attached with :register(bX, <space>)
but not [vk::binding(...)], sets its Vulkan descriptor set to <space> and binding number to X + N. If you need to
shift the inferred binding numbers for more than one space, provide more than one such option. If more than one
such option is provided for the same space, the last one takes effect. If you need to shift the inferred binding
numbers for all sets, use 'all' as <space>.

For more information, see the following pages:

- [DXC description](https://github.com/Microsoft/DirectXShaderCompiler/blob/main/docs/SPIR-V.rst#implicit-binding-number-assignment)
- [GLSL wiki](https://github.com/KhronosGroup/glslang/wiki/HLSL-FAQ#auto-mapped-binding-numbers)

### -fvk-bind-globals <N> <descriptor-set>

Places the $Globals cbuffer at descriptor set <descriptor-set> and binding <N>.
It lets you specify the descriptor for the source at a certain register.

For more information, see the following pages:

- [DXC description](https://github.com/Microsoft/DirectXShaderCompiler/blob/main/docs/SPIR-V.rst#hlsl-global-variables-and-vulkan-binding)

### -fvk-use-scalar-layout, -force-glsl-scalar-layout

Make data accessed through ConstantBuffer, ParameterBlock, StructuredBuffer, ByteAddressBuffer and general pointers follow the 'scalar' layout when targeting GLSL or SPIR-V.

### -fvk-use-gl-layout

Use std430 layout instead of D3D buffer layout for raw buffer load/stores.

### -fvk-use-dx-layout

Pack members using FXC's member packing rules when targeting GLSL or SPIR-V.

### -fvk-use-c-layout

Make data accessed through ConstantBuffer, ParameterBlock, StructuredBuffer, ByteAddressBuffer and general pointers follow the C/C++ structure layout rules when targeting SPIR-V.

### -fvk-use-entrypoint-name

Uses the entrypoint name from the source instead of 'main' in the SPIR-V output.

### -fspv-reflect

Include reflection decorations in the resulting SPIR-V for shader parameters.

### -spirv-core-grammar

A path to a specific spirv.core.grammar.json to use when generating SPIR-V output
