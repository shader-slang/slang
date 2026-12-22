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

// CHECK-DAG: OpTypeImage %uint 2D 2 0 0 2 Rg32ui
// CHECK-DAG: OpTypeImage %uint 2D 2 0 0 2 R32ui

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
