// fallthrough-to-break-only-case.slang
//
// Test fall-through into a case that does nothing but break, where the variable is only read after
// the switch. The variable has to stay in memory here too, or the case that falls through no longer
// branches to the next case, which makes invalid SPIR-V.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):

// The output can be right even when the SPIR-V isn't valid, so make sure that it gets validated.
//TEST:SIMPLE(filecheck=CHECK-SPIRV): -target spirv -entry computeMain -stage compute

// CHECK-SPIRV: OpEntryPoint

// CHECK:      1
// CHECK-NEXT: 2
// CHECK-NEXT: 0
// CHECK-NEXT: 0

//TEST_INPUT:ubuffer(data=[0 1 2 3], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

struct Pair
{
    uint first;
    uint second;
};

uint fallIntoDefault(uint val)
{
    uint result = 0;
    switch (val)
    {
    case 0:
        result = 1;
        // Fall through
    default:
        break;
    }
    return result;
}

uint fallIntoCase(uint val)
{
    Pair result = {0, 0};
    switch (val)
    {
    case 1:
        result = {7, 2};
        // Fall through
    case 2:
        break;
    }
    // Only part of the struct is read.
    return result.second;
}

[shader("compute")]
[numthreads(4, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint tid = dispatchThreadID.x;
    // Expected results:
    // tid=0: 1 from fallIntoDefault
    // tid=1: 2 from fallIntoCase
    // tid=2 and tid=3: 0, as nothing is stored
    outputBuffer[tid] = fallIntoDefault(tid) + fallIntoCase(tid);
}
