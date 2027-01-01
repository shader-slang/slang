//TEST:SIMPLE(filecheck=CHECK): -target metal
//TEST:SIMPLE(filecheck=METALLIB): -target metallib

// A literal entry point called as an ordinary function does not store its own size, so a shared
// helper still reads the size of the entry point that was dispatched.

RWStructuredBuffer<int> outputBuffer;

int helper()
{
    return WorkgroupSize().x;
}

// CHECK: void callee_0(
// CHECK-NOT: int3(int(16)
// CHECK: {{\[\[}}kernel{{\]\]}} void callee(
// CHECK: int3(int(16), int(1), int(1))
[shader("compute")]
[numthreads(16, 1, 1)]
void callee(uint gi: SV_GroupIndex)
{
    outputBuffer[gi] = helper();
}

// CHECK: {{\[\[}}kernel{{\]\]}} void caller(
// CHECK: int3(int(8), int(1), int(1))
// CHECK: callee_0(
// METALLIB: @caller
[shader("compute")]
[numthreads(8, 1, 1)]
void caller(uint gi: SV_GroupIndex)
{
    callee(gi);
    outputBuffer[gi + 16] = helper();
}
