//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=UNK): -target spirv -entry computeMain -stage compute -default-image-format-unknown

// An array of storage textures whose element type is a generic parameter gets its format from the
// specialized element type, through the array path of the texture-format pass.
// SPIR-V only: WGSL has no fixed-size array of storage textures without binding_array.
// GitHub issue: https://github.com/shader-slang/slang/issues/15270

struct ArrayWriter<T : ITexelElement>
{
    RWTexture2D<T> texs[2];
}

ParameterBlock<ArrayWriter<uint2>> wa2;

// CHECK: OpTypeImage %uint 2D 2 0 0 2 Rg32ui

// With -default-image-format-unknown nothing is inferred.
// UNK-NOT: Rg32ui
// UNK: OpTypeImage %uint 2D 2 0 0 2 Unknown
// UNK-NOT: Rg32ui

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    wa2.texs[1][id.xy] = uint2(1, 2);
}
