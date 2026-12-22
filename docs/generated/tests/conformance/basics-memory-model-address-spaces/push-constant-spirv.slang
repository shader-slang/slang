//META: generated=true
//META: model=claude-sonnet-5-5
//META: generated_at=2026-11-02T10:45:10+00:00
//META: source_commit=6815ed82d5e8c95b0e1258ca2eba0ca9c7825d86
//META: doc_ref=docs/language-reference/basics-memory-model-address-spaces.md#address-spaces
//META: doc_section_digest=3851dfb34bba532778d07931eed37a5ffb7720f62c8acf95efe83c116ec49a46
//META: purpose=`[vk::push_constant]`-annotated struct belongs to the Push constant address space; SPIRV emits it with `PushConstant` storage class.
//META: intent=functional
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that a struct annotated with `[[vk::push_constant]]` belongs to the Push constant
// address space. The shader reads two fields and writes their product to an output buffer so
// the variable is not DCE'd; CHECK asserts the SPIRV declares `%pushConst` as
// `OpVariable ... PushConstant`, confirming the attribute-to-storage-class mapping.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
// TODO: Remove `no-downstream-validation` when Tint accepts the output.
// The output has `requires immediate_address_space;`, and Tint does not support this feature.
//TEST:SIMPLE(filecheck=WGSL,no-downstream-validation):-target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute

struct PushData {
    float scale;
    int   count;
};

[[vk::push_constant]]
PushData pushConst;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID, RWStructuredBuffer<float> output)
{
    output[0] = pushConst.scale * float(pushConst.count);
}

// CHECK: %pushConst = OpVariable {{.*}} PushConstant
// Metal has no push-constant concept; [vk::push_constant] lowers to a constant* buffer parameter.
// METAL: constant* pushConst_
// WGSL spells push constants as the `immediate` address space; [vk::push_constant] lowers to var<immediate>.
// WGSL: var<immediate> pushConst_
// GLSL emits the Push-constant address space as a `layout(push_constant)` uniform block.
// GLSL: layout(push_constant)
// GLSL: }pushConst_
// HLSL has no push-constant construct; it lowers to a cbuffer on a `b` register.
// HLSL: cbuffer pushConst_{{.*}} : register(b
