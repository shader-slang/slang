//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0

// A global initialized from WorkgroupSize() is initialized after the size is stored, for an entry
// point whose dispatch sets the size and for one with a literal numthreads.

RWStructuredBuffer<int> outputBuffer;

static int mutableSize = WorkgroupSize().x;
static const int constantSize = WorkgroupSize().y;

// CHECK: void runtimeMain({{.*}}{{\[\[}}threads_per_threadgroup{{\]\]}}
// CHECK: [[SIZE:_S[0-9]+]] = int3(threads_per_threadgroup
// CHECK: = [[INIT:_S[0-9]+]](&kernelContext
// METALLIB: @runtimeMain
[shader("compute")]
[metal_runtime_threads_per_threadgroup]
[numthreads(16, 1, 1)]
void runtimeMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi] = mutableSize + constantSize;
}

// CHECK: void literalMain(
// CHECK: = int3(int(8), int(2), int(1));
// CHECK: = [[INIT]](&kernelContext
[shader("compute")]
[numthreads(8, 2, 1)]
void literalMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi + 16] = mutableSize + constantSize;
}
