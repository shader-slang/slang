//META: generated=true
//META: model=claude-sonnet-5-5
//META: generated_at=2026-11-02T10:45:10+00:00
//META: source_commit=6815ed82d5e8c95b0e1258ca2eba0ca9c7825d86
//META: doc_ref=docs/language-reference/basics-memory-model-address-spaces.md#address-spaces
//META: doc_section_digest=3851dfb34bba532778d07931eed37a5ffb7720f62c8acf95efe83c116ec49a46
//META: purpose=The `[push_constant]` attribute (non-vk-prefixed form) also belongs to the Push constant address space; SPIRV emits it with `PushConstant` storage class.
//META: intent=boundary
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that the `[[push_constant]]` attribute spelling (the non-vk-namespaced form)
// also routes a struct to the Push constant address space. CHECK asserts the SPIRV declares
// `%pc` as `OpVariable ... PushConstant`, proving both attribute spellings produce the same
// storage-class mapping as the `[[vk::push_constant]]` form tested in push-constant-spirv.slang.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
// TODO: Remove `no-downstream-validation` when Tint accepts the output.
// The output has `requires immediate_address_space;`, and Tint does not support this feature.
//TEST:SIMPLE(filecheck=WGSL,no-downstream-validation):-target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute

struct SmallData {
    float x;
    float y;
};

[[push_constant]]
SmallData pc;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID, RWStructuredBuffer<float> output)
{
    output[0] = pc.x + pc.y;
}

// CHECK: %pc = OpVariable {{.*}} PushConstant
// Metal has no push-constant concept; [[push_constant]] lowers to a constant* buffer parameter.
// METAL: constant* pc_
// WGSL spells push constants as the `immediate` address space; [[push_constant]] lowers to var<immediate>.
// WGSL: var<immediate> pc_
// GLSL emits the Push-constant address space as a `layout(push_constant)` uniform block.
// GLSL: layout(push_constant)
// GLSL: }pc_
// HLSL has no push-constant construct; it lowers to a cbuffer on a `b` register.
// HLSL: cbuffer pc_{{.*}} : register(b
