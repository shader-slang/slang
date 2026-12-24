//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0

// An entry point whose dispatch sets the size is also called as an ordinary function. The clone
// for that call has no [[threads_per_threadgroup]] parameter, and WorkgroupSize() in it reads the
// size of the calling entry point.

[vk::constant_id(0)]
const int kSizeX = 8;

RWStructuredBuffer<int> o;

// CHECK-NOT: threads_per_threadgroup{{.*}}KernelContext_0 thread*
// CHECK: void a({{.*}}{{\[\[}}threads_per_threadgroup{{\]\]}}
// CHECK: void b(
// CHECK: = int3(int(8), int(1), int(1));
// METALLIB: @b
[shader("compute")]
[numthreads(kSizeX, 1, 1)]
void a(uint gi: SV_GroupIndex)
{
    o[gi] = WorkgroupSize().x;
}

[shader("compute")]
[numthreads(8, 1, 1)]
void b(uint gi: SV_GroupIndex)
{
    a(gi);
}
