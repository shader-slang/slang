//TEST:SIMPLE(filecheck=HLSL_DEBUG):-target hlsl -stage compute -entry computeMain -g2
//TEST:SIMPLE(filecheck=HLSL_PLAIN):-target hlsl -stage compute -entry computeMain -g0
//TEST:SIMPLE(filecheck=SPIRV_DEBUG):-target spirv -stage compute -entry computeMain -g2
//TEST:SIMPLE(filecheck=SPIRV_PLAIN):-target spirv -stage compute -entry computeMain -g0

// Checks that `__isDebugInfoEnabled()` is a constant in the code of a shader target. The
// compiler replaces the call when it links the program for the target, and no back end has
// code for the call itself. Every run names its level of debug information, so that an option
// which a test run adds to all tests does not change the result.

RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = __isDebugInfoEnabled() ? 17 : 23;
    // HLSL_DEBUG: outputBuffer{{.*}} = 17
    // HLSL_PLAIN: outputBuffer{{.*}} = 23
    // SPIRV_DEBUG: OpStore %{{[0-9]+}} %int_17
    // SPIRV_PLAIN: OpStore %{{[0-9]+}} %int_23
}
