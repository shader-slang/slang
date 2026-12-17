//TEST:SIMPLE(filecheck=CHECK): -target wgsl -entry computeMain -stage compute

// Slang disables WGSL's uniformity analysis module-wide rather than conforming to it, so every
// emitted WGSL module begins with the two filterable uniformity diagnostics turned off
// (shader-slang/slang#8774). The directives are global and precede all declarations.

// CHECK: diagnostic(off, derivative_uniformity);
// CHECK-NEXT: diagnostic(off, subgroup_uniformity);

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[shader("compute")]
[numthreads(8, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[tid.x] = tid.x;
}
