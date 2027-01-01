//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0

// Two entry points share a callee that reads WorkgroupSize(). The one with the attribute stores
// the dispatched size, and the other stores its literal numthreads size.

RWStructuredBuffer<int> outputBuffer;

int helper()
{
    return WorkgroupSize().x;
}

// CHECK-DAG: {{\[\[}}required_threads_per_threadgroup(8, 1, 1){{\]\]}}
// CHECK-DAG: {{\[\[}}kernel{{\]\]}} void fixedMain(
// CHECK-DAG: {{\[\[}}kernel{{\]\]}} void runtimeMain({{.*}}{{\[\[}}threads_per_threadgroup{{\]\]}}
// CHECK-DAG: int3(int(8), int(1), int(1))
// CHECK-DAG: int3(threads_per_threadgroup
// METALLIB: @runtimeMain
[shader("compute")]
[numthreads(8, 1, 1)]
void fixedMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi] = helper();
}

[shader("compute")]
[metal_runtime_threads_per_threadgroup]
[numthreads(16, 1, 1)]
void runtimeMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi + 16] = helper();
}
