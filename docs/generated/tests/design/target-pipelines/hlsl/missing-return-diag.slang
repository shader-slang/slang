//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-04T00:00:00+00:00
//META: source_commit=ae4e57957a0adad3061b069b0e0eec8217779338
//META: doc_ref=docs/generated/design/target-pipelines/hlsl.md#phase-b-specialization-and-type-legalization
//META: doc_section_digest=b1a772cd52d2040f30154ab240611958fb152ee42151e424dc0b33db4c29e97f
//META: purpose=Negative: a non-void function missing a return triggers the `checkForMissingReturns` (Phase B, reqSet.missingReturn) diagnostic before HLSL emit.
//META: intent=negative
//META: pipeline_stage=check
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Phase B includes `checkForMissingReturns` gated on
// `reqSet.missingReturn`. A function declared to return `int`
// with no return statement must fail before reaching HLSL emit.

// `no-downstream-validation` is permanent here: FXC rejects a function that does not
// return a value on all paths (X3507), and this test makes that function on purpose.
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation):-target hlsl -entry main -stage compute

RWStructuredBuffer<int> outBuf;

int helper(int x)
/*CHECK:
    ^^^^^^ non-void function does not return in all cases
*/
// CHECK: W41010
{
    int y = x * 2;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    outBuf[tid.x] = helper(int(tid.x));
}
