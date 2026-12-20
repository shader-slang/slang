//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry computeMain -stage compute

// A storage texture whose element type is `unorm` gets its format from that attribute (Rgba8), not
// the format inferred for the plain element type (Rgba16f for `half4`). The texture-format pass
// must leave such an element type alone.
// GitHub issue: https://github.com/shader-slang/slang/issues/15270

RWTexture2D<unorm half4> unormTex;

// CHECK: OpTypeImage {{.*}} 2D 2 0 0 2 Rgba8{{$}}
// CHECK-NOT: Rgba16f

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    unormTex[id.xy] = half4(1, 0, 0, 1);
}
