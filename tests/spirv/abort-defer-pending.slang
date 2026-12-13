//TEST:SIMPLE(filecheck=NESTED): -target spirv -capability abort -O3 -entry abortInNestedScope -stage compute
//TEST:SIMPLE(filecheck=BODY): -target spirv -capability abort -O3 -entry abortInDeferBody -stage compute
//TEST:SIMPLE(filecheck=BRANCH): -target spirv -capability abort -O3 -entry abortInBranchOfDeferBody -stage compute

// Verify that defer lowering runs every pending `defer` before an abort(), the last one first,
// when several `defer`s are pending and when the abort() comes from the body of a `defer`.
// Abort is an ordinary instruction until SPIR-V legalization turns it into a block terminator
// and strips what follows it, so cleanup that lands behind an abort() is lost.

RWStructuredBuffer<uint> outputBuffer;

// The abort() is in a nested scope, behind a `defer` whose body has control flow of its own.
// Copying that body in front of the abort() splits the block of the abort().
[numthreads(1, 1, 1)]
void abortInNestedScope(uint3 dispatchThreadID: SV_DispatchThreadID)
{
    defer outputBuffer[0] = 11;
    defer
    {
        if (dispatchThreadID.y > 0)
            outputBuffer[1] = 12;
        else
            outputBuffer[1] = 13;
    }
    defer outputBuffer[2] = 14;
    if (dispatchThreadID.x > 0)
    {
        defer outputBuffer[3] = 15;
        abort("stop");
    }
    outputBuffer[4] = 16;
}

// NESTED: [[ADDR3:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_StorageBuffer_uint %outputBuffer %int_0 %int_3
// NESTED-NEXT: OpStore [[ADDR3]] %uint_15
// NESTED: OpStore {{.*}} %uint_14
// NESTED: OpStore {{.*}} %uint_1{{[23]}}
// NESTED: [[ADDR0:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_StorageBuffer_uint %outputBuffer %int_0 %int_0
// NESTED-NEXT: OpStore [[ADDR0]] %uint_11
// NESTED-NEXT: OpAbortKHR

// The abort() is in the body of a `defer`. The `defer` before it runs in front of the abort().
[numthreads(1, 1, 1)]
void abortInDeferBody(uint3 dispatchThreadID: SV_DispatchThreadID)
{
    defer outputBuffer[0] = 21;
    defer
    {
        outputBuffer[1] = 22;
        abort("in defer");
    }
    outputBuffer[2] = 23;
}

// BODY: OpStore {{.*}} %uint_23
// BODY: OpStore {{.*}} %uint_22
// BODY: [[ADDR0:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_StorageBuffer_uint %outputBuffer %int_0 %int_0
// BODY-NEXT: OpStore [[ADDR0]] %uint_21
// BODY-NEXT: OpAbortKHR

// The abort() is in a branch of the body of a `defer`.
[numthreads(1, 1, 1)]
void abortInBranchOfDeferBody(uint3 dispatchThreadID: SV_DispatchThreadID)
{
    defer outputBuffer[0] = 31;
    defer
    {
        if (dispatchThreadID.y > 0)
        {
            outputBuffer[1] = 32;
            abort("in defer");
        }
        outputBuffer[2] = 33;
    }
    outputBuffer[3] = 34;
}

// BRANCH: OpStore {{.*}} %uint_34
// BRANCH: OpStore {{.*}} %uint_32
// BRANCH: [[ADDR0:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_StorageBuffer_uint %outputBuffer %int_0 %int_0
// BRANCH-NEXT: OpStore [[ADDR0]] %uint_31
// BRANCH-NEXT: OpAbortKHR
