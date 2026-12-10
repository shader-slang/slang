//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry useCaseA -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=SPIRV_REJECTS_CASE_A,non-exhaustive):-target spirv -entry useCaseA -stage compute
//TEST:SIMPLE(filecheck=SPIRV):-target spirv -entry useCaseBAndSameValueAsA -stage compute -emit-spirv-directly
//DIAGNOSTIC_TEST:SIMPLE(diag=HLSL_REJECTS_CASE_B,non-exhaustive):-target hlsl -entry useCaseBAndSameValueAsA -stage compute
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry inferredMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=INFERRED,non-exhaustive):-target spirv -entry inferredMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=GROUPED,non-exhaustive):-target spirv -entry groupedMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=IS_TYPE,non-exhaustive):-target spirv -entry isTypeMain -stage compute
// non-exhaustive: capability errors also include declaration/use notes.

enum Mode
{
    [require(hlsl)] A = 0,
    [require(spirv)] B = 1,
    // Equal numeric values do not make these declarations share requirements.
    [require(spirv)] sameValueAsA = 0,
    derived = int(A) + 2,
    // An implicit numeric initializer does not reference the preceding case.
    portable,
}

int consume(Mode value)
{
    Mode copy = value;
    return int(copy);
}

int readDerived()
{
    // Both this helper and the derived case infer A's requirement.
    return int(Mode.derived);
}

RWStructuredBuffer<int> outputBuffer;

struct Box<let V : Mode> { int payload; }

[numthreads(1, 1, 1)]
void groupedMain()
//GROUPED: entrypoint 'groupedMain' uses features that are not available
{
    Mode first = Mode(0), second = Mode.A;
    // Mode(0) is portable. The second initializer uses the HLSL-only Mode.A, so SPIR-V fails.
    outputBuffer[0] = int(first) + int(second);
}

[numthreads(1, 1, 1)]
void isTypeMain()
//IS_TYPE: entrypoint 'isTypeMain' uses features that are not available
{
    Box<Mode(0)> value = { 7 };
    outputBuffer[0] = value is Box<Mode.A>;
    // Mode.A in the tested type requires HLSL, so SPIR-V compilation fails.
}

// HLSL: RWStructuredBuffer
[numthreads(1, 1, 1)]
void useCaseA()
//SPIRV_REJECTS_CASE_A: entrypoint 'useCaseA' uses features that are not available
{
    outputBuffer[0] = consume(Mode.A);
    // Mode.A requires HLSL, so this entry point compiles for HLSL and fails for SPIR-V.
    outputBuffer[1] = consume(Mode(int(Mode.A) + 1));
    // A is 0, so this constructs Mode(1). Matching B's tag adds no SPIR-V requirement.
}

// SPIRV: OpEntryPoint GLCompute
[numthreads(1, 1, 1)]
void useCaseBAndSameValueAsA()
//HLSL_REJECTS_CASE_B: entrypoint 'useCaseBAndSameValueAsA' uses features that are not available
{
    outputBuffer[0] = consume(Mode.B);
    outputBuffer[1] = consume(Mode.sameValueAsA);
    // Both named cases require SPIR-V, so this entry point compiles for SPIR-V and fails for HLSL.
    outputBuffer[2] = consume(Mode.portable);
    // The implicit tag on portable introduces no dependency on the HLSL-only derived case.
}

[numthreads(1, 1, 1)]
void inferredMain()
//INFERRED: entrypoint 'inferredMain' uses features that are not available
{
    outputBuffer[0] = readDerived();
    // Mode.derived names A in its initializer. Its HLSL requirement reaches this entry point
    // through readDerived(), so the HLSL run succeeds and the SPIR-V run fails.
}
