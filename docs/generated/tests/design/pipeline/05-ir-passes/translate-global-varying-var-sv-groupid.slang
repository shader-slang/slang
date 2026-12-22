//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/pipeline/05-ir-passes.md#layout-and-binding
//META: doc_section_digest=0fba7fe66a94de18a3a43af71b0a2a503d43e1e15dfc035e524c23f3c2bdbd9f
//META: purpose=Expansion: translate-global-varying-var routes `SV_GroupID` and `SV_GroupThreadID` into per-target stage-input markers on HLSL and GLSL (alternative semantic shapes to SV_DispatchThreadID).
//META: intent=expansion
//META: pipeline_stage=ir-pass
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Parameter-shape variation on translate-global-varying-var: an
// entry point that consumes the alternative built-in semantics
// `SV_GroupID` and `SV_GroupThreadID`. Each routes through the
// per-target stage-input shape.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3694: race condition writing to shared resource detected, consider making this write conditional.
//TEST:SIMPLE(filecheck=HLSL,no-downstream-validation):-target hlsl -stage compute -entry main
//TEST:SIMPLE(filecheck=GLSL):-target glsl -stage compute -entry main

uniform RWStructuredBuffer<uint> buf;

[numthreads(4, 1, 1)]
void main(uint3 gid : SV_GroupID, uint3 gtid : SV_GroupThreadID)
{
    buf[0] = gid.x + gtid.x;
}

// HLSL-DAG: SV_GroupID
// HLSL-DAG: SV_GroupThreadID
// GLSL-DAG: gl_WorkGroupID
// GLSL-DAG: gl_LocalInvocationID
