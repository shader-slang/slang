// The builtin derivative supplement must not intercept imports of a user-authored
// module named autodiff. The user function is absent from the builtin supplement.
//TEST:SIMPLE: -target hlsl -stage compute -entry computeMain

import autodiff;

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[tid.x] = userIdentity(float(tid.x));
}
