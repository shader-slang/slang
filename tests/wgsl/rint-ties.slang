//TEST:COMPARE_COMPUTE(targets=vk+glsl+metal+wgpu):

import glsl;

// `rint` and `roundEven` round halfway cases to the nearest even integer. Each result is
// stored as `int(result) + 10`, so the expected values are positive.

//TEST_INPUT:ubuffer(data=[0.5 1.5 2.5 3.5 -0.5 -2.5], stride=4):name=inputBuffer
RWStructuredBuffer<float> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(6, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    uint i = tid.x;
    float x = inputBuffer[i];
    outputBuffer[i] = int(rint(x)) + 10;
    float2 v = rint(float2(x, x));
    outputBuffer[6 + i] = int(v.y) + 10;
    outputBuffer[12 + i] = int(roundEven(x)) + 10;
}
