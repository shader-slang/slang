//TEST:SIMPLE(filecheck=CHECK): -target wgsl -entry computeMain -stage compute -validate-ir
//TEST:COMPARE_COMPUTE(targets=wgpu, filecheck-buffer=BUF):-output-using-type
//TEST:SIMPLE(filecheck=FRAG): -target wgsl -stage fragment -entry fragMain -validate-ir

// Slang disables WGSL's uniformity analysis module-wide rather than conforming to it, so every
// emitted WGSL module begins with the two spec-filterable uniformity rules turned off
// (shader-slang/slang#8774). The compute shader below is the #8774 motivating shape:
// `[noinline]` forces the loop bound to derive from `WaveGetLaneCount()` through a
// `var<private>` read of the shadow (inlined, store-to-load forwarding would heal the bound
// to the builtin parameter and the module would validate even without the directives), and
// Tint rejects the `WaveActiveSum` in the loop body. The `-wgpu` row proves on CI's Tint that
// a module Tint previously rejected now validates; the fragment row gives the
// `derivative_uniformity` half the same behavioral coverage (`ddx` inside an `if`). The
// CHECK lines pin the directives, their adjacency, and their order against the first
// declaration (the `@binding(0)` CHECK matches only after them). Mid-module
// directives would also fail WGSL's grammar — Tint's parse on the `-wgpu` row and the
// SIMPLE row's downstream validation where slang-tint is built enforce that.

// CHECK: {{^}}diagnostic(off, derivative_uniformity);
// CHECK-NEXT: {{^}}diagnostic(off, subgroup_uniformity);
// CHECK: {{^}}@binding(0)

// FRAG: {{^}}diagnostic(off, derivative_uniformity);
// FRAG: dpdx(

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

static const uint32_t kWgSize = 256;

[noinline]
uint numSubgroups()
{
    return kWgSize / WaveGetLaneCount();
}

[shader("compute")]
[numthreads(256, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint total = 0;
    for (uint i = 0; i < numSubgroups(); ++i)
        total += WaveActiveSum(1u);
    if (tid.x == 0)
        outputBuffer[0] = total;
}

struct FSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

[shader("fragment")]
float4 fragMain(FSInput input) : SV_Target
{
    float r = 0;
    if (input.uv.x > 0.5)
        r = ddx(input.uv.x);
    return float4(r, 0, 0, 1);
}

// BUF: 256
