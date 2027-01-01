// Link-time arithmetic must wrap to uint, just like compile-time arithmetic.
// These expressions select bindings 0 and 1, both in set 1.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute

export extern static const uint N = 0xffffffffu;

[[vk::binding(N + 1u, N * N)]]
RWStructuredBuffer<uint> zeroResult;

[[vk::binding((N + 1u) * 2u + 1u, N * N)]]
RWStructuredBuffer<uint> oneResult;

// CHECK: OpName %[[ZERO:[A-Za-z_][A-Za-z_0-9]*]] "zeroResult"
// CHECK: OpName %[[ONE:[A-Za-z_][A-Za-z_0-9]*]] "oneResult"
// CHECK: OpDecorate %[[ZERO]] Binding 0
// CHECK: OpDecorate %[[ZERO]] DescriptorSet 1
// CHECK: OpDecorate %[[ONE]] Binding 1
// CHECK: OpDecorate %[[ONE]] DescriptorSet 1

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    zeroResult[0] = 0;
    oneResult[0] = 1;
}
