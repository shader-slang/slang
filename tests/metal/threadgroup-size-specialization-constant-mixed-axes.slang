//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0 -entry computeMain -stage compute

// One specialization-constant axis drops the whole attribute, including the literal axes.

[vk::constant_id(0)]
const int kSizeX = 8;

RWStructuredBuffer<int> outputBuffer;

// CHECK-NOT: {{\[\[}}required_threads_per_threadgroup
// CHECK: {{\[\[}}kernel{{\]\]}}
// METALLIB: @computeMain
[numthreads(4, kSizeX, 2)]
void computeMain(uint3 dtid: SV_DispatchThreadID)
{
    outputBuffer[dtid.x] = (int)dtid.x;
}
