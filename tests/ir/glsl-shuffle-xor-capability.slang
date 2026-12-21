// subgroupShuffleXor emits OpGroupNonUniformShuffleXor, which needs the GroupNonUniformShuffle
// capability (not GroupNonUniformBallot).
//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry computeMain -stage compute

import glsl;

RWStructuredBuffer<float> outputBuffer;

[numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = subgroupShuffleXor(outputBuffer[tid.x], 1u);
}

// CHECK: OpCapability GroupNonUniformShuffle
// CHECK: OpGroupNonUniformShuffleXor
