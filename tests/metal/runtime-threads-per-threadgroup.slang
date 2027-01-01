//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -entry computeMain -stage compute

// [metal_runtime_threads_per_threadgroup] lets the Metal dispatch set the threadgroup size for a
// literal numthreads: the required attribute is omitted and WorkgroupSize() reads the dispatched
// size, also from a callee. Other targets ignore the attribute.

RWStructuredBuffer<int> outputBuffer;

int helper()
{
    return WorkgroupSize().x;
}

// CHECK-NOT: {{\[\[}}required_threads_per_threadgroup
// CHECK: {{\[\[}}kernel{{\]\]}}
// CHECK-SAME: {{\[\[}}threads_per_threadgroup{{\]\]}}
// CHECK: int3(threads_per_threadgroup
// METALLIB: @computeMain
// SPIRV: OpExecutionMode %computeMain LocalSize 64 1 1
[metal_runtime_threads_per_threadgroup]
[numthreads(64, 1, 1)]
void computeMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi] = WorkgroupSize().y + helper();
}
