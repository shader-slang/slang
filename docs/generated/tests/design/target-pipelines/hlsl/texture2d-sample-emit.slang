//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=ae4e57957a0adad3061b069b0e0eec8217779338
//META: doc_ref=docs/generated/design/target-pipelines/hlsl.md#phase-d-hlsl-emit-and-downstream-tools
//META: doc_section_digest=affc65088b4faddcbee9b222f5a894089c99cb8eee13a5f0c0bac210c0fd5c78
//META: purpose=Expansion: a Texture2D `.Sample(samp, uv)` (no explicit LOD) survives HLSL emit; the Sample variant is the implicit-derivatives form.
//META: intent=expansion
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// `.Sample(samp, uv)` is the implicit-derivatives sample form.
// HLSL emit preserves the Sample call name even on the compute
// stage (DXC issues the diagnostic, not Slang).

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X4532: cannot map expression to cs_5_1 instruction set
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation):-target hlsl -entry main -stage compute

Texture2D<float4> tex;
SamplerState samp;
RWStructuredBuffer<float4> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    outBuf[tid.x] = tex.Sample(samp, float2(0.5, 0.5));
}

// CHECK: Texture2D{{.*}} tex_{{[0-9]+}} : register(t{{[0-9]+}})
// CHECK: tex_{{[0-9]+}}.Sample(
