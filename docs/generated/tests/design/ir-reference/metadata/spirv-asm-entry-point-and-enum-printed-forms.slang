//META: generated=true
//META: model=claude-opus-5[1m]
//META: generated_at=2026-08-13T00:00:00+00:00
//META: source_commit=c0e5ca5c55ff5ea6b210ac9418bac04728cc45e0
//META: doc_ref=docs/generated/design/ir-reference/metadata.md#spirvasmoperand
//META: doc_section_digest=68106a291d7f7a8630bdf58b4820819939b762de014ec19cab695b1ed173d8c3
//META: purpose=The __entryPoint token prints bare with no parentheses inside its SPIRVAsmInst, while a named enumerator beside it prints as only its wrapped integer.
//META: intent=functional
//META: pipeline_stage=lower
//META: warning=Auto-generated. May drift from source. Do not edit by hand.

// Verifies two of the printed-form rules that decide how much of an inline-asm
// operand's kind survives into a dump. `__entryPoint` is nullary and falls
// through to the generic printer, which for a zero-operand instruction emits
// the mnemonic with no parentheses at all; the execution-mode name next to it
// is an enumerator whose kind is erased, leaving only the wrapped integer. One
// `SPIRVAsmInst` line therefore shows both rules at once, and the CHECK pins
// the whole operand list so a kind that started naming itself would fail.

// `no-downstream-validation`: the inline asm sets `DerivativeGroupQuadsNV` without the capability that
// this execution mode requires, so the SPIR-V is not valid. The test only reads the IR dump.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation):-target spirv-asm -dump-ir -o - -entry main -stage compute

uniform RWStructuredBuffer<uint> gOut;

[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    spirv_asm
    {
        OpExecutionMode __entryPoint DerivativeGroupQuadsNV;
    };
    gOut[0] = tid.x;
}

// Operand 0 is the SPIR-V opcode number for OpExecutionMode; `__entryPoint`
// follows it with no parentheses, and the execution-mode enumerator has been
// reduced to a bare integer with nothing naming its operand kind.
// CHECK: SPIRVAsmInst(16 : UInt, __entryPoint, {{[0-9]+}} : UInt)
