//TEST:SIMPLE(filecheck=CHECK): -target spirv -capability abort -O3

// `abort` ends the execution of the program instead of leaving a scope, so the code of a
// pending `defer` runs at the end of the scope and not in front of `abort`.

RWStructuredBuffer<uint> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID: SV_DispatchThreadID)
{
    if (dispatchThreadID.x > 0)
    {
        defer outputBuffer[0] = 1;
        if (dispatchThreadID.y > 0)
            abort("no deferred code");
        outputBuffer[2] = 3;
    }
    outputBuffer[1] = 2;
}

// CHECK: %computeMain = OpFunction
// CHECK-NOT: OpStore
// CHECK: OpAbortKHR
// CHECK: OpStore {{.*}} %uint_3
// CHECK-NEXT: [[DEFER_ADDR:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_StorageBuffer_uint %outputBuffer %int_0 %int_0
// CHECK-NEXT: OpStore [[DEFER_ADDR]] %uint_1
