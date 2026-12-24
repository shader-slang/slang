//TEST:SIMPLE(diag=DIAG,exit-code=0): -target metal -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(diag=DIAG,exit-code=0): -target metal -entry computeMain -stage compute

// [metal_runtime_threads_per_threadgroup] states that the host sets the size, so the
// specialization-constant numthreads gives no warning on any Metal target.

[vk::constant_id(0)]
const int kSizeX = 8;

RWStructuredBuffer<int> outputBuffer;

[metal_runtime_threads_per_threadgroup]
[numthreads(kSizeX, 1, 1)]
void computeMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi] = WorkgroupSize().x;
}
