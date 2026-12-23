//TEST:SIMPLE(filecheck=WGSL): -stage compute -entry computeMain -target wgsl

import glsl;

// `rint` and `roundEven` round halfway cases to the nearest even integer. WGSL `round` does
// the same, so both map to it on WGSL. `roundEven` comes from the GLSL module (`import glsl`).

//TEST_INPUT:ubuffer(data=[0.5 1.5 2.5 3.5], stride=4):name=inputBuffer
RWStructuredBuffer<float> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // WGSL-NOT: floor(
    // WGSL: outputBuffer{{.*}} = round(inputBuffer{{.*}});
    outputBuffer[0] = rint(inputBuffer[0]);

    // WGSL: = round(vec3<f32>(
    float3 v = rint(float3(inputBuffer[1], inputBuffer[2], inputBuffer[3]));
    outputBuffer[1] = v.x;

    // WGSL: outputBuffer{{.*}} = round(inputBuffer{{.*}});
    // WGSL-NOT: floor(
    outputBuffer[2] = roundEven(inputBuffer[2]);
}
