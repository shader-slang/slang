//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/target-pipelines/spirv.md#eliminatephis-with-spir-v-specific-options
//META: doc_section_digest=0a4f74a6c7834cbb05d6e7d70e5ea929f55c2181bc663bc38759fceba70ccb2e
//META: purpose=eliminatePhis on direct SPIR-V uses preserveScalarAndCompositePhis=true so an if/else-merged scalar value stays an OpPhi in the merge block (no Function-storage OpVariable, no OpStore in each branch).
//META: intent=functional
//META: pipeline_stage=ir-pass
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// On direct SPIR-V, eliminatePhis runs with
// preserveScalarAndCompositePhis=true. A scalar block parameter
// stays a phi, and the register allocator gives it no mutable
// storage: the merge block has an OpPhi with one operand for each
// branch, and no Function-storage variable is made for `x`.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute

RWStructuredBuffer<int> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    int x;
    if (tid.x > 0)
        x = 10;
    else
        x = 20;
    outBuf[tid.x] = x;
}

// CHECK-NOT: OpVariable %_ptr_Function_int Function
// CHECK: = OpPhi %int %int_{{[12]}}0 %{{[A-Za-z0-9_]+}} %int_{{[12]}}0 %{{[A-Za-z0-9_]+}}
