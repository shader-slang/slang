// Regression test for shader-slang/slang#14722: an enum-typed expression used
// as the shift count of `<<`/`>>` type-checks through the generic shift
// overloads, which infer the enum's tag type for the shift-amount parameter
// (constrained to `__BuiltinIntegerType`), after which argument coercion
// applies the implicit enum-to-tag conversion — the same conversion that
// already lets `+` and `|` take an enum operand, and that makes
// `let x : int = E.A;` compile. The left operand is covered too: both shift
// parameters carry the same constraint, so `Options.Mask >> 1` below exercises
// the left parameter's nomination. Before the fix this failed with
// `no overload for '<<' applicable to arguments of type (int, Options)`.
// The inference mechanism itself is covered by
// enum-generic-builtin-arg-14722.slang; its gates by
// tests/diagnostics/enum-generic-builtin-arg-invalid-14722.slang.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

enum Options
{
    Shift = 6,
    Mask = 1 << Options.Shift,
}

static const int kMask = 1 << Options.Shift;

uint64_t shiftLeft(uint64_t value, Options count)
{
    return value << count;
}

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 64
    outputBuffer[0] = Options.Mask;
    // CHECK: 64
    outputBuffer[1] = kMask;
    // CHECK: 64
    outputBuffer[2] = 1 << Options.Shift;
    // CHECK: 16
    outputBuffer[3] = 1024 >> Options.Shift;
    // CHECK: 64
    outputBuffer[4] = int(1u << Options.Shift);
    // CHECK: 256
    outputBuffer[5] = int(shiftLeft(4, Options.Shift));
    // CHECK: 32
    outputBuffer[6] = __shl(1, Options.Shift) >> 1;
    // CHECK: 16
    outputBuffer[7] = int((int4(1, 1, 1, 1) << Options.Shift).w >> 2);
    // CHECK: 32
    outputBuffer[8] = Options.Mask >> 1;
    uint acc = 0xF0;
    acc <<= Options.Shift; // the compound form accepts an enum shift amount too
    // CHECK: 15360
    outputBuffer[9] = acc;
    uint acc2 = 0xF000;
    acc2 >>= Options.Shift; // the right-shift compound form accepts an enum shift amount too
    // CHECK: 960
    outputBuffer[10] = acc2;
    // CHECK: 1
    outputBuffer[11] = Options.Mask >> Options.Shift; // both operands enum: both parameters nominate
}
