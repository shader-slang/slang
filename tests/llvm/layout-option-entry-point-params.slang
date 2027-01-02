//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-scalar-layout
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-dx-layout

// The memory that the host passes to an entry point of an LLVM target has the layout that
// reflection reports for it, with and without a layout option.
//
// The global parameters are a struct of a pointer to `Globals` and of the output buffer, which
// is itself a struct of a pointer and a count. The thread IDs are a struct of two `uint3` that
// has the layout of LLVM whatever the options say.

//TEST_INPUT:set Globals = cbuffer(data=[7 0 0 0])
cbuffer Globals
{
    int base;
}

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 2, 2)]
void computeMain(
    uint3 groupThreadID : SV_GroupThreadID,
    uint3 dispatchThreadID : SV_DispatchThreadID)
{
    // The values are printed in hexadecimal.
    // CHECK: 7
    // CHECK-NEXT: 0
    // CHECK-NEXT: 8
    // CHECK-NEXT: 64
    // CHECK-NEXT: 11
    // CHECK-NEXT: 3E8
    // CHECK-NEXT: 12
    // CHECK-NEXT: 44C
    int index = int(groupThreadID.y + groupThreadID.z * 2);
    outputBuffer[index * 2] = base + int(groupThreadID.y + groupThreadID.z * 10);
    outputBuffer[index * 2 + 1] = int(dispatchThreadID.y * 100 + dispatchThreadID.z * 1000);
}
