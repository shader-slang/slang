
//TEST:COMPARE_COMPUTE(targets=all-dx11-cpu-llvm, filecheck-buffer=BUF):
//TEST:COMPARE_COMPUTE(targets=all-dx11-cpu-llvm, filecheck-buffer=BUF):-profile sm_6_1
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3004: undeclared identifier 'WaveActiveSum'
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target hlsl  -entry computeMain -stage compute
// TODO: Remove `no-downstream-validation` when DXC accepts the output. `-capability sm_6_1` does not change the profile, so `slangc` validates with FXC, and FXC rejects `WaveActiveSum`.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target hlsl  -entry computeMain -stage compute -capability sm_6_1
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain -stage compute -profile sm_6_1
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3004: undeclared identifier 'WaveActiveSum'
//TEST:SIMPLE(filecheck=CHECK_WARN,no-downstream-validation): -target hlsl -entry computeMain -stage compute -capability sm_4_0

//CHECK-NOT: warning[E41012]
//CHECK_WARN: warning[E41012]
//CHECK: computeMain

//TEST_INPUT:ubuffer(data=[1], stride=4):out,name outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    // BUF: 1
    outputBuffer[0] = WaveActiveSum(1);
}
