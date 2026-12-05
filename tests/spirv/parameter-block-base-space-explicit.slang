// Feature test for #14732: an explicitly bound ParameterBlock composes with
// `-parameter-block-base-space`. The explicit binding keeps its absolute
// descriptor set, and the auto-allocated block is floored at the base but
// skips the set the explicit binding already claimed — pinning the floor's
// "first free space at or above the base" scan.

//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry main -stage fragment -parameter-block-base-space 1

// A CHECK-NOT ahead of the first positive CHECK guards from the start of the
// output; diagnostics print before the asm, so the NOT pins the warning's
// absence (no default space is needed here).
// CHECK-NOT: warning{{.*}}39038
// The explicit block stays at its requested set 1.
// CHECK: OpDecorate %pbFixed_t{{.*}}DescriptorSet 1
// CHECK: OpDecorate %pbFixed_s{{.*}}DescriptorSet 1
// The auto-allocated block is floored at 1 but set 1 is taken, so it lands
// on the next free set above the base.
// CHECK: OpDecorate %pbAuto_t{{.*}}DescriptorSet 2
// CHECK: OpDecorate %pbAuto_s{{.*}}DescriptorSet 2

struct S
{
    Texture2D t;
    SamplerState s;
};

[[vk::binding(0, 1)]]
ParameterBlock<S> pbFixed;

ParameterBlock<S> pbAuto;

float4 main() : SV_Target
{
    return pbFixed.t.Sample(pbFixed.s, float2(0.5)) + pbAuto.t.Sample(pbAuto.s, float2(0.5));
}
