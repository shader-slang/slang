//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/target-pipelines/spirv.md#eliminatephis-with-spir-v-specific-options
//META: doc_section_digest=0a4f74a6c7834cbb05d6e7d70e5ea929f55c2181bc663bc38759fceba70ccb2e
//META: purpose=A ternary "?:" expression emits an OpSelectionMerge structured-control-flow header and an OpPhi in the merge block — eliminatePhis(preserveScalarAndCompositePhis=true) keeps the scalar merge phi.
//META: intent=expansion
//META: pipeline_stage=ir-pass
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Expansion: the bundle pins the retained scalar phi for if/else.
// A ternary "?:" produces the same shape via OpSelectionMerge —
// exercising the phi-preservation path on a different HLL construct.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute

RWStructuredBuffer<int> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    outBuf[tid.x] = (tid.x > 0) ? 100 : 200;
}

// CHECK: OpSelectionMerge
// CHECK: = OpPhi %int %int_{{[12]}}00 %{{[A-Za-z0-9_]+}} %int_{{[12]}}00 %{{[A-Za-z0-9_]+}}
