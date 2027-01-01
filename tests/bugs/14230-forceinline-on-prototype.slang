//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain -stage compute

// A `[ForceInline]` on a prototype must apply to the linked definition, so
// the call is inlined even though the attribute and the body lower into two
// different IR functions.

RWStructuredBuffer<int> outputBuffer;

[ForceInline]
int helper(int r);

int helper(int r)
{
    return r + 2;
}

[numthreads(4, 1, 1)]
void computeMain(int3 dispatchThreadID : SV_DispatchThreadID)
{
    outputBuffer[0] = helper(dispatchThreadID.x);
}

// CHECK: void computeMain(int3 dispatchThreadID_0 : SV_DispatchThreadID)
// CHECK-NOT: helper_0
// CHECK: outputBuffer_0[int(0)] = dispatchThreadID_0.x +
