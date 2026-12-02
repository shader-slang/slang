// Feature test for #14732, composition half: with `-parameter-block-base-space 1`,
// a requested `-bindless-space-index 0` is honored — the ParameterBlock's whole
// space is floored at 1, so descriptor set 0 stays free for the resource heap.
// This is the layout the option was requested for (see also #14730, where the
// same combination without the base-space option reports warning E39012 and
// bumps the heap to set 1).

//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry main -stage fragment -bindless-space-index 0 -parameter-block-base-space 1

// Standalone: with only the base-space option, the auto-allocated heap lands on
// the freed space 0 by itself.
//TEST:SIMPLE(filecheck=CHECK_STANDALONE): -target spirv-asm -entry main -stage fragment -parameter-block-base-space 1

// The requested bindless space 0 is now available, so E39012 must not fire —
// and with no default space needed, the ParameterBlockBaseSpace informational
// warning must not fire either. Both NOTs lead: diagnostics print before the
// asm, so they guard the region ahead of the first OpDecorate match.
// CHECK-NOT: warning{{.*}}39012
// CHECK-NOT: warning{{.*}}39037
// CHECK: OpDecorate %__slang_resource_heap{{.*}}DescriptorSet 0
// CHECK: OpDecorate %PerPass_Sampler{{.*}}DescriptorSet 1

// CHECK_STANDALONE-NOT: warning{{.*}}39037
// CHECK_STANDALONE: OpDecorate %__slang_resource_heap{{.*}}DescriptorSet 0
// CHECK_STANDALONE: OpDecorate %PerPass_Sampler{{.*}}DescriptorSet 1

struct PerPassStruct
{
    SamplerState Sampler;
};

ParameterBlock<PerPassStruct> PerPass;

float4 main() : SV_Target0
{
    Texture2D tex = Texture2D.Handle(uint2(0, 0));
    return tex.Sample(PerPass.Sampler, float2(0.5, 0.5));
}
