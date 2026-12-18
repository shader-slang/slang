//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=ae4e57957a0adad3061b069b0e0eec8217779338
//META: doc_ref=docs/generated/design/target-pipelines/hlsl.md#phase-d-hlsl-emit-and-downstream-tools
//META: doc_section_digest=affc65088b4faddcbee9b222f5a894089c99cb8eee13a5f0c0bac210c0fd5c78
//META: purpose=Boundary: a SamplerComparisonState bound `register(s0)` (lower-edge sampler index) preserves its explicit `s0` annotation in HLSL emit.
//META: intent=boundary
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Boundary axis: lowest legal `s` register index (0) on a
// SamplerComparisonState. HLSL emit carries the explicit
// register annotation through verbatim.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X4532: cannot map expression to cs_5_1 instruction set
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation):-target hlsl -entry main -stage compute

Texture2D<float> tex;
SamplerComparisonState sampCmp : register(s0);
RWStructuredBuffer<float> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    outBuf[tid.x] = tex.SampleCmp(sampCmp, float2(0.5, 0.5), 0.0);
}

// CHECK: SamplerComparisonState sampCmp_{{[0-9]+}} : register(s0)
