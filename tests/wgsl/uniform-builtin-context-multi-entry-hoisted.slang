//TEST:SIMPLE(filecheck=WGSL): -target wgsl -whole-program -validate-ir
//TEST:SIMPLE(filecheck=NOPRIV): -target wgsl -whole-program

// The negative multi-entry test pins the #13687 shape: a shadow read by an entry point that was
// never linked to it stays a `var<private>`. This companion pins the positive side, so an
// over-conservative filter that refuses to hoist whenever a second entry point exists would
// fail here and reintroduce the #8774 rejection: `mainB` never touches the lane count, so
// the shadow `mainA` reads has no unlinked reader and moves into the by-value context.

// WGSL: fn laneCount{{[_0-9]*}}({{ *}}[[P:_builtinWaveLaneCount[_0-9]*]] : u32) -> u32
// WGSL: fn mainA(
// WGSL-SAME: @builtin(subgroup_size)
// NOPRIV-NOT: var<private>

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

uint laneCount()
{
    return WaveGetLaneCount();
}

[shader("compute")]
[numthreads(64, 1, 1)]
void mainA(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[tid.x] = 256 / laneCount();
}

[shader("compute")]
[numthreads(64, 1, 1)]
void mainB(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[64 + tid.x] = tid.x;
}
