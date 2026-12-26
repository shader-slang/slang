//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=ae4e57957a0adad3061b069b0e0eec8217779338
//META: doc_ref=docs/generated/design/target-pipelines/hlsl.md#phase-d-hlsl-emit-and-downstream-tools
//META: doc_section_digest=affc65088b4faddcbee9b222f5a894089c99cb8eee13a5f0c0bac210c0fd5c78
//META: purpose=Boundary: a SamplerState and a SamplerComparisonState in the same module each take their own `s` register.
//META: intent=boundary
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Boundary axis: two sampler-class objects of different kinds in
// the same module. Both bind to the `s` register class but with
// distinct indices.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X4532: cannot map expression to cs_5_1 instruction set
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation):-target hlsl -entry main -stage compute

Texture2D<float> tex;
SamplerState samp;
SamplerComparisonState sampCmp;
RWStructuredBuffer<float> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    float a = tex.SampleLevel(samp, float2(0.5, 0.5), 0.0);
    float b = tex.SampleCmp(sampCmp, float2(0.5, 0.5), 0.5);
    outBuf[tid.x] = a + b;
}

// CHECK-DAG: SamplerState samp_{{[0-9]+}} : register(s{{[0-9]+}})
// CHECK-DAG: SamplerComparisonState sampCmp_{{[0-9]+}} : register(s{{[0-9]+}})
