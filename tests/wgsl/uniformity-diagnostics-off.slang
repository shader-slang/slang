//TEST:SIMPLE(filecheck=CHECK): -target wgsl -entry computeMain -stage compute -validate-ir
//TEST:COMPARE_COMPUTE(targets=wgpu, filecheck-buffer=BUF):-output-using-type

// Slang disables WGSL's uniformity analysis module-wide rather than conforming to it, so every
// emitted WGSL module begins with the two spec-filterable uniformity rules turned off
// (shader-slang/slang#8774). The shader below is the #8774 motivating shape — the loop bound
// reaches `WaveActiveSum` through a `var<private>` read — so the `-wgpu` row proves on CI's
// Tint that a module Tint previously rejected now validates. The CHECKs pin the directive
// lines, their adjacency, and their order against the first declaration (the `@binding(0)`
// CHECK matches only after the directives). Mid-module directives would also fail WGSL's
// grammar — Tint's parse on the `-wgpu` row and the SIMPLE row's downstream validation where
// slang-tint is built enforce that.

// CHECK: {{^}}diagnostic(off, derivative_uniformity);
// CHECK-NEXT: {{^}}diagnostic(off, subgroup_uniformity);
// CHECK: {{^}}@binding(0)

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

// BUF: 256
