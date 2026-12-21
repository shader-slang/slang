// A groupshared vector component that bounds a barrier loop is read as a uniform load of the
// whole vector, because WGSL cannot take the address of a vector component.

//TEST:SIMPLE(filecheck=CHECK): -target wgsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=CHECK): -target wgsl -stage compute -entry computeMain -O0
// The wgsl-spirv-asm rows run the WGSL through Tint, which rejects `&` of a vector component.
//TEST:SIMPLE(filecheck=TINT): -target wgsl-spirv-asm -stage compute -entry computeMain

// CHECK-NOT: workgroupUniformLoad(&(gBounds{{[_0-9]*}}[
// CHECK-NOT: workgroupUniformLoad(&(gBounds{{[_0-9]*}}.
// CHECK: workgroupUniformLoad(&(gBounds{{[_0-9]*}})){{\[|\.}}
// CHECK-NOT: workgroupUniformLoad(&(gBounds{{[_0-9]*}}[
// CHECK-NOT: workgroupUniformLoad(&(gBounds{{[_0-9]*}}.
// TINT: OpControlBarrier

RWStructuredBuffer<uint> outputBuffer;
uniform uint component;

groupshared uint2 gBounds;

[numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_GroupThreadID)
{
    if (tid.x == 0)
    {
        gBounds = uint2(2, 3);
    }
    GroupMemoryBarrierWithGroupSync();

    uint sum = 0;
    for (uint i = 0; i < gBounds[component]; ++i)
    {
        sum += i;
        GroupMemoryBarrierWithGroupSync();
    }
    outputBuffer[tid.x] = sum;
}
