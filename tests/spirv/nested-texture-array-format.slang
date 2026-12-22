//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target spirv -skip-spirv-validation -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=UNK,no-downstream-validation): -target spirv -skip-spirv-validation -entry computeMain -stage compute -default-image-format-unknown

// A nested array of storage textures gets its format the same way a one-level array does: the
// texture-format pass unwraps every array level to reach the texture.
// SPIR-V validation (and downstream validation) is skipped because it rejects a UniformConstant array of arrays of images,
// which is a separate limit; this test checks only the image format. The GLSL and WGSL emitters
// apply their own format fallback, so only SPIR-V shows whether the pass reached the texture.

// The element type is a generic parameter, so the format is inferred after specialization.
struct NestedWriter<T : ITexelElement>
{
    RWTexture2D<T> texs[2][3];
}

ParameterBlock<NestedWriter<uint2>> wn;

// An explicit `[format]` on a nested array wins over the element type.
[format("r32ui")]
RWTexture2D<uint4> explicitTexs[2][2];

// Follow each variable to its image type, so a swap of the two formats fails:
// variable -> pointer -> outer array -> inner array -> image.
// CHECK-DAG: %wn_texs = OpVariable [[WN_PTR:%[A-Za-z0-9_]+]] UniformConstant
// CHECK-DAG: [[WN_PTR]] = OpTypePointer UniformConstant [[WN_OUTER:%[A-Za-z0-9_]+]]
// CHECK-DAG: [[WN_OUTER]] = OpTypeArray [[WN_INNER:%[A-Za-z0-9_]+]] %int_2
// CHECK-DAG: [[WN_INNER]] = OpTypeArray [[WN_IMG:%[A-Za-z0-9_]+]] %int_3
// CHECK-DAG: [[WN_IMG]] = OpTypeImage %uint 2D 2 0 0 2 Rg32ui

// CHECK-DAG: %explicitTexs = OpVariable [[EX_PTR:%[A-Za-z0-9_]+]] UniformConstant
// CHECK-DAG: [[EX_PTR]] = OpTypePointer UniformConstant [[EX_OUTER:%[A-Za-z0-9_]+]]
// CHECK-DAG: [[EX_OUTER]] = OpTypeArray [[EX_INNER:%[A-Za-z0-9_]+]] %int_2
// CHECK-DAG: [[EX_INNER]] = OpTypeArray [[EX_IMG:%[A-Za-z0-9_]+]] %int_2
// CHECK-DAG: [[EX_IMG]] = OpTypeImage %uint 2D 2 0 0 2 R32ui

// With -default-image-format-unknown nothing is inferred, but the explicit format still applies.
// UNK-NOT: Rg32ui
// UNK-DAG: OpTypeImage %uint 2D 2 0 0 2 Unknown
// UNK-DAG: OpTypeImage %uint 2D 2 0 0 2 R32ui
// UNK-NOT: Rg32ui

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    wn.texs[1][2][id.xy] = uint2(1, 2);
    explicitTexs[1][0][id.xy] = uint4(3, 4, 5, 6);
}
