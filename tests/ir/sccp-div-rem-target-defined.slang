//TEST:SIMPLE(filecheck=CHECK):-dump-ir

// Signed `MIN / -1` and `MIN % -1` have a target-defined value, because the quotient does not fit
// in the type, so IR SCCP must not fold them. For each signed type below, MIN is divided by -1,
// and the test checks that the division and the remainder are still in the IR, in the type of the
// operands. The values are not checked, because they depend on the target. Unsigned division has
// no target-defined case with a nonzero divisor. `sccp-div-rem-folding.slang` covers the
// divisions that fold, and `tests/diagnostics/sccp-div-rem-by-zero.slang` covers division by
// zero.
//
// The operands are local variables initialized with constants, which the front end does not fold,
// so only SCCP could fold the operations. Without a target, the dump contains only the
// LOWER-TO-IR section, which is taken after SCCP has run during lowering. We check the IR rather
// than target code because the SPIR-V result of such a division is undefined, so a validator could
// reject the code once SCCP leaves the operations in place.

RWStructuredBuffer<int64_t> outputBuffer;

#define DIV_REM_GROUP(T, MIN, BASE)                       \
    {                                                     \
        T a = MIN;                                        \
        T minusOne = T(-1);                               \
        outputBuffer[BASE + 0] = int64_t(a / minusOne);   \
        outputBuffer[BASE + 1] = int64_t(a % minusOne);   \
    }

[numthreads(1, 1, 1)]
void computeMain()
{
    DIV_REM_GROUP(int8_t, int8_t(-128), 0)
    DIV_REM_GROUP(int16_t, int16_t(-32768), 2)
    DIV_REM_GROUP(int, int(0x80000000U), 4)
    DIV_REM_GROUP(int64_t, int64_t(0x8000000000000000ull), 6)
}

// CHECK-LABEL: ### LOWER-TO-IR:
// int8_t
// CHECK: : Int8{{[[:space:]]+}}= div(
// CHECK: : Int8{{[[:space:]]+}}= irem(
// int16_t
// CHECK: : Int16{{[[:space:]]+}}= div(
// CHECK: : Int16{{[[:space:]]+}}= irem(
// int
// CHECK: : Int{{[[:space:]]+}}= div(
// CHECK: : Int{{[[:space:]]+}}= irem(
// int64_t
// CHECK: : Int64{{[[:space:]]+}}= div(
// CHECK: : Int64{{[[:space:]]+}}= irem(
