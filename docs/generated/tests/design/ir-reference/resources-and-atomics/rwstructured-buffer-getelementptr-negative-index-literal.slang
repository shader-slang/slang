//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/ir-reference/resources-and-atomics.md#rwstructuredbuffergetelementptr
//META: doc_section_digest=c1926379566a798f6e26928651f281675df5e998bf0bf008f9481bf70aad885c
//META: purpose=Writing `rwbuf[-1] = v` (signed-underflow index literal) still surfaces the documented `rwstructuredBufferGetElementPtr(%base, -1 : Int)` opcode shape.
//META: intent=boundary
//META: pipeline_stage=lower
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Boundary probe: literal `-1` on the lvalue path; this hits the
// signed-underflow corner. The doc states no runtime behavior at this
// boundary (see Doc gaps observed in README.md).

// `no-downstream-validation`: the literal index `-1` gives an `OpAccessChain` with a negative index,
// which the SPIR-V validator rejects. The test only reads the IR dump.
//TEST:SIMPLE(filecheck=IR,no-downstream-validation):-target spirv-asm -dump-ir -o - -stage compute -entry main

uniform RWStructuredBuffer<int> rwbuf;

[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    rwbuf[-1] = (int)tid.x;
}

// IR-LABEL: func %main
// IR: rwstructuredBufferGetElementPtr(%rwbuf, -1 : Int)
