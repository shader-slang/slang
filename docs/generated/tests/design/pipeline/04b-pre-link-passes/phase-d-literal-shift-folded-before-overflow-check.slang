//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-13T00:00:00+00:00
//META: source_commit=c0e5ca5c55ff5ea6b210ac9418bac04728cc45e0
//META: doc_ref=docs/generated/design/pipeline/04b-pre-link-passes.md#phase-d-non-essential-validation-stripping-and-finalization
//META: doc_section_digest=e7c210e2cea55bd2d83ae7a0ea9cf43217c586ddb37974a6331e3f9f13ae57e5
//META: purpose=An all-literal oversized shift is target-defined, so Phase C reports E30005 and leaves the shift in the IR, and the Phase D shift-overflow validator does not report it a second time.
//META: intent=boundary
//META: pipeline_stage=ir-pass
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies the carve-out that explains why the sibling shift-overflow test
// has to shift a `uniform`: the validator skips a shift whose left operand
// is a literal. The same 40-bit shift amount that draws the shift-overflow
// warning on a runtime operand is written here on a literal operand instead.
// The CHECKs assert both halves of the claim in one run -- constant folding
// reports the target-defined value and gives the shift no value, so the
// shift instruction stays in the dump, and no shift-overflow warning was
// reported.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -dump-ir -o - -entry main -stage compute

RWStructuredBuffer<int> outBuf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    outBuf[0] = 1 << 40;
}

// Constant folding reports the target-defined value; the shift-overflow
// validator does not report the same shift.
// CHECK: E30005
// CHECK-NOT: E41030
// CHECK: ### LOWER-TO-IR:
// The shift has no folded value, so the instruction stays in the IR.
// CHECK: shl(1 : Int, 40 : Int)
