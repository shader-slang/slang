//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(diag=DIAG,exit-code=0): -target metal -capability metallib_4_0 -entry computeMain -stage compute
//TEST:SIMPLE(diag=DIAG,exit-code=0): -target metal -entry computeMain -stage compute

// Metal rejects a function constant in required_threads_per_threadgroup, so the dispatch sets the
// size, and SV_GroupIndex and WorkgroupSize() read it from native Metal attributes.

[vk::constant_id(0)]
const int kSizeX = 8;

RWStructuredBuffer<int> outputBuffer;

// CHECK-NOT: {{\[\[}}required_threads_per_threadgroup
// CHECK: {{\[\[}}kernel{{\]\]}}
// CHECK-SAME: {{\[\[}}thread_index_in_threadgroup{{\]\]}}
// CHECK-SAME: {{\[\[}}threads_per_threadgroup{{\]\]}}
// CHECK: int3(threads_per_threadgroup
// METALLIB: @computeMain
[numthreads(kSizeX, 1, 1)]
/*DIAG:
 ^^^^^^^^^^ warning E50063
 ^^^^^^^^^^ silence this warning
*/
void computeMain(uint gi: SV_GroupIndex)
{
    outputBuffer[gi] = WorkgroupSize().x;
}
