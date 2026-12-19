//META: generated=true
//META: model=claude-sonnet-4-6
//META: generated_at=2026-06-02T07:02:32+00:00
//META: source_commit=7ea3a6adf9ec8e63e6ded3626c0f338f5f1afa70
//META: doc_ref=docs/language-reference/types-pointer.md#syntax
//META: doc_section_digest=7d0d8d99e81aaca2b6f41962be8f0bffe859a83dddeba6909e61b74e024ba2ff
//META: purpose=Pointer arithmetic on a local array emits `OpPtrAccessChain` in SPIR-V, and explicit pointer-add syntax in CPP/CUDA, when the offset is a runtime value.
//META: intent=functional
//META: pipeline_stage=emit
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies that pointer arithmetic with a runtime offset emits the correct lowered form
// per back-end: `OpPtrAccessChain` in SPIR-V assembly; pointer-add expression
// (`&arr_0[int(0)] +`) in CPP and CUDA outputs.  The offset is read from a buffer
// to prevent constant folding, ensuring the add survives to the back-end.  The
// SPIR-V leg remains a sanctioned expected-failure (see
// docs/generated/tests/_meta/expected-failures.txt): `__getAddress` of the
// function-local array now fails IR validation on that target
// (`validateAndRemoveAssumeAddress` rejects function-local addresses in the
// emit pipeline before codegen).
//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute
//TEST:SIMPLE(filecheck=CHECKCPP):-target cpp -entry main -stage compute
//TEST:SIMPLE(filecheck=CHECKCUDA):-target cuda -entry main -stage compute

[numthreads(1,1,1)]
void main(RWStructuredBuffer<int> inputBuf, RWStructuredBuffer<int> outputBuf)
{
    int arr[4];
    arr[0] = inputBuf[0];
    arr[1] = inputBuf[1];
    arr[2] = inputBuf[2];
    arr[3] = inputBuf[3];
    int* p = __getAddress(arr[0]);
    p = p + inputBuf[4];  // runtime offset — forces OpPtrAccessChain
    outputBuf[0] = *p;
}
// CHECK: OpPtrAccessChain
// CHECKCPP: &arr_0[int(0)] +
// CHECKCUDA: &arr_0[int(0)] +
