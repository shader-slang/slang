// A nested cast in a binding argument carries a narrowing conversion that must survive
// link-time resolution. Here A is 2^32, so int(A) truncates to 0, and the binding
// int64_t(B) + 1 must resolve to 1. Rebuilding the outer cast must not drop the inner
// int(...) conversion, which would otherwise widen the value back to 2^32 and reject the
// expression as out of range.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute

export extern static const int64_t A = int64_t(65536) * int64_t(65536);
export extern static const int B = int(A);

[[vk::binding(int64_t(B) + 1, 0)]]
RWStructuredBuffer<uint> result;

// CHECK: OpName %[[RES:[A-Za-z_][A-Za-z_0-9]*]] "result"
// CHECK: OpDecorate %[[RES]] Binding 1
// CHECK: OpDecorate %[[RES]] DescriptorSet 0

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    result[threadID.x] = threadID.x;
}
