//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain -stage compute

// A function recovers a prototype's `[ForceInline]` at link time, but that
// must not let the inherited decoration override the selected definition's own
// inline control: an explicit `[noinline]` on the definition wins over the
// prototype, and a target-specialized variant's `[ForceInline]` applies only
// when that variant is the one selected for the target being compiled.

RWStructuredBuffer<int> outputBuffer;

[ForceInline]
int guardedHelper(int r);

[noinline]
int guardedHelper(int r)
{
    return r + 2;
}

[noinline]
int targetHelper(int x)
{
    return x + 3;
}

__specialized_for_target(glsl)
[ForceInline]
int targetHelper(int x)
{
    return x + 4;
}

[numthreads(4, 1, 1)]
void computeMain(int3 dispatchThreadID : SV_DispatchThreadID)
{
    outputBuffer[0] = guardedHelper(dispatchThreadID.x);
    outputBuffer[1] = targetHelper(dispatchThreadID.x);
}

// CHECK: void computeMain(int3 dispatchThreadID_0 : SV_DispatchThreadID)
// CHECK: = guardedHelper_0(dispatchThreadID_0.x);
// CHECK: = targetHelper_0(dispatchThreadID_0.x);
