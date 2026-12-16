//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMainA -stage compute -validate-ir
//TEST:SIMPLE(filecheck=WGSLB): -target wgsl -entry computeMainB -stage compute -validate-ir

// The classifier admits all four system values that map to WGSL's uniform compute built-ins;
// this file pins the two that the group-id and single tests do not cover: SV_WaveCount (num_subgroups)
// and SV_WorkgroupCount (num_workgroups). Each is read only through a [noinline] callee, the
// shape the by-value path exists for. The two entries are compiled separately on purpose:
// by-value is the sole-shadow special case, and a module reading both would combine them into
// a KernelContext struct instead.

// WGSL: fn waveX{{[_0-9]*}}({{ *}}[[W:[A-Za-z0-9_]+]] : u32) -> u32
// WGSL: fn computeMainA(
// WGSL-SAME: @builtin(num_subgroups) [[WC:[A-Za-z0-9_]+]] : u32
// WGSL: waveX{{[_0-9]*}}({{.*}}[[WC]])

// WGSLB: fn wgX{{[_0-9]*}}({{ *}}[[G:[A-Za-z0-9_]+]] : vec3<u32>) -> vec3<u32>
// WGSLB: fn computeMainB(
// WGSLB-SAME: @builtin(num_workgroups) [[GC:[A-Za-z0-9_]+]] : vec3<u32>
// WGSLB: wgX{{[_0-9]*}}({{.*}}[[GC]])

// WGSL-NOT: var<private>
// WGSLB-NOT: var<private>

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[noinline]
uint waveX()
{
    return WaveGetNumWaves();
}

[noinline]
uint3 wgX()
{
    return WorkgroupCount();
}

[shader("compute")]
[numthreads(8, 1, 1)]
void computeMainA(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[tid.x] = waveX();
}

[shader("compute")]
[numthreads(8, 1, 1)]
void computeMainB(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[tid.x] = wgX().x;
}
