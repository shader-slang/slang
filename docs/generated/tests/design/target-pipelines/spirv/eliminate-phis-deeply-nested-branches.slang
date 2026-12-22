//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=7e725f15572c6589ee6d738a8856fb3348f11617
//META: doc_ref=docs/generated/design/target-pipelines/spirv.md#eliminatephis-with-spir-v-specific-options
//META: doc_section_digest=0a4f74a6c7834cbb05d6e7d70e5ea929f55c2181bc663bc38759fceba70ccb2e
//META: purpose=Deeply nested if/else branches (6 distinct assigned values) merge through OpPhi instructions in the merge blocks; no Function-storage OpVariable is made because eliminatePhis runs with preserveScalarAndCompositePhis=true.
//META: intent=stress
//META: pipeline_stage=ir-pass
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Stress: many phi candidates from nested if/else chains.
// eliminatePhis keeps scalar block parameters as phis on direct
// SPIR-V, so each of the six constants is an operand of an OpPhi
// in a merge block and no Function-storage local is made for `r`.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute

RWStructuredBuffer<int> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    int v = int(tid.x);
    int r;
    if (v > 0) {
        if (v > 10) {
            if (v > 100) r = 3;
            else         r = 2;
        } else {
            r = 1;
        }
    } else {
        if (v < -10) {
            if (v < -100) r = -3;
            else          r = -2;
        } else {
            r = -1;
        }
    }
    outBuf[tid.x] = r;
}

// CHECK-NOT: OpVariable %_ptr_Function_int Function
// CHECK-DAG: = OpPhi %int %int_{{[23]}} %{{[A-Za-z0-9_]+}} %int_{{[23]}} %{{[A-Za-z0-9_]+}}
// CHECK-DAG: = OpPhi %int %int_n{{[23]}} %{{[A-Za-z0-9_]+}} %int_n{{[23]}} %{{[A-Za-z0-9_]+}}
// CHECK-DAG: = OpPhi %int {{.*}}%int_1 %
// CHECK-DAG: = OpPhi %int {{.*}}%int_n1 %
