//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0

// Only an entry point that reaches WorkgroupSize() gets a [[threads_per_threadgroup]] parameter.
// A fragment entry point with the attribute gets no parameter, because Metal rejects it there.

[vk::constant_id(0)]
const int kSize = 8;

RWStructuredBuffer<int> buf;

// CHECK-DAG: void cs({{.*}}{{\[\[}}threads_per_threadgroup{{\]\]}}
// CHECK-DAG: void csNoUse(uint gi_{{[0-9]+}} {{\[\[}}thread_index_in_threadgroup{{\]\]}}, int device*
// CHECK-DAG: fs(
// CHECK-NOT: fs({{.*}}threads_per_threadgroup
// METALLIB: @cs
[shader("compute")]
[numthreads(kSize, 1, 1)]
void cs(uint gi: SV_GroupIndex)
{
    buf[gi] = WorkgroupSize().x;
}

[shader("compute")]
[metal_runtime_threads_per_threadgroup]
[numthreads(4, 1, 1)]
void csNoUse(uint gi: SV_GroupIndex)
{
    buf[gi] = 1;
}

[shader("fragment")]
[metal_runtime_threads_per_threadgroup]
float4 fs() : SV_Target
{
    return float4(1.0);
}
