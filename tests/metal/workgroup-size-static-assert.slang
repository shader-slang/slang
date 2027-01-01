//TEST:SIMPLE(filecheck=CHECK): -target metal
//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0

// A literal numthreads still folds WorkgroupSize() at compile time on Metal, also when another
// entry point in the module has the dispatch set its size.

RWStructuredBuffer<int> outputBuffer;

// CHECK-DAG: void literalMain(
// CHECK-DAG: void runtimeMain({{.*}}{{\[\[}}threads_per_threadgroup{{\]\]}}
[shader("compute")]
[numthreads(8, 1, 1)]
void literalMain(uint gi: SV_GroupIndex)
{
    static_assert(WorkgroupSize().x == 8, "the literal size folds");
    outputBuffer[gi] = WorkgroupSize().x;
}

[shader("compute")]
[metal_runtime_threads_per_threadgroup]
[numthreads(16, 1, 1)]
void runtimeMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi + 8] = WorkgroupSize().x;
}
