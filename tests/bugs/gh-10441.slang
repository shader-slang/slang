// TODO: Remove `no-downstream-validation` when the WGSL output is valid.
// The vertex shader has no `position` output, and Tint requires the `position` builtin.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target wgsl -entry vs_main -stage vertex -fvk-t-shift 10 0 -fvk-s-shift 20 0 -fvk-u-shift 30 0

// Regression test for https://github.com/shader-slang/slang/issues/10441
// Verify that -fvk-*-shift with WGSL target emits @binding/@group on
// resource declarations of various kinds (ShaderResource, UnorderedAccess, SamplerState).

// CHECK-DAG: @binding(10) @group(0){{.*}}vertices
// CHECK-DAG: @binding(11) @group(0){{.*}}myTexture
// CHECK-DAG: @binding(20) @group(0){{.*}}mySampler
// CHECK-DAG: @binding(30) @group(0){{.*}}outputBuffer

struct Vertex { float4 pos; };
struct VS_Out { float4 pos; };

StructuredBuffer<Vertex> vertices : register(t0);
Texture2D<float4> myTexture : register(t1);
SamplerState mySampler : register(s0);
RWStructuredBuffer<float4> outputBuffer : register(u0);

VS_Out vs_main(uint vid : SV_VertexID) {
    Vertex vert = vertices[vid];
    float4 sampled = myTexture.SampleLevel(mySampler, float2(0, 0), 0);
    VS_Out o;
    o.pos = vert.pos + sampled;
    outputBuffer[vid] = o.pos;
    return o;
}
