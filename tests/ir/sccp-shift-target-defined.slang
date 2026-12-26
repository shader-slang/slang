//TEST:SIMPLE(filecheck=CHECK):-dump-ir

// A shift whose count is negative or at least the width of the shifted type has a target-defined
// value, so IR SCCP must not fold it (#14778). For each type below, `a` is shifted by its width and
// by -1 in both directions, and the test checks that every shift is still in the IR, in the type
// of `a`. The values are not checked, because they depend on the target.
//
// `a` and the counts are local variables initialized with constants, which the front end does not
// fold, so only SCCP could fold the shifts. Without a target, the dump contains only the
// LOWER-TO-IR section, which is taken after SCCP has run during lowering. We check the IR rather
// than target code because the SPIR-V result of such a shift is undefined, so a validator could
// reject the code once SCCP leaves the shifts in place.

RWStructuredBuffer<int64_t> outputBuffer;

#define SHIFT_GROUP(T, A, WIDTH, BASE)                   \
    {                                                    \
        T a = A;                                         \
        int width = WIDTH;                               \
        int minusOne = -1;                               \
        outputBuffer[BASE + 0] = int64_t(a << width);    \
        outputBuffer[BASE + 1] = int64_t(a << minusOne); \
        outputBuffer[BASE + 2] = int64_t(a >> width);    \
        outputBuffer[BASE + 3] = int64_t(a >> minusOne); \
    }

[numthreads(1, 1, 1)]
void computeMain()
{
    SHIFT_GROUP(int8_t, int8_t(-127), 8, 0)
    SHIFT_GROUP(uint8_t, uint8_t(0x81), 8, 4)
    SHIFT_GROUP(int16_t, int16_t(-32767), 16, 8)
    SHIFT_GROUP(uint16_t, uint16_t(0x8001), 16, 12)
    SHIFT_GROUP(int, int(-2147483647), 32, 16)
    SHIFT_GROUP(uint, 0x80000001U, 32, 20)
    SHIFT_GROUP(int64_t, -9223372036854775807ll, 64, 24)
    SHIFT_GROUP(uint64_t, 0x8000000000000001ull, 64, 28)
}

// CHECK-LABEL: ### LOWER-TO-IR:
// int8_t
// CHECK: : Int8{{[[:space:]]+}}= shl(
// CHECK: : Int8{{[[:space:]]+}}= shl(
// CHECK: : Int8{{[[:space:]]+}}= shr(
// CHECK: : Int8{{[[:space:]]+}}= shr(
// uint8_t
// CHECK: : UInt8{{[[:space:]]+}}= shl(
// CHECK: : UInt8{{[[:space:]]+}}= shl(
// CHECK: : UInt8{{[[:space:]]+}}= shr(
// CHECK: : UInt8{{[[:space:]]+}}= shr(
// int16_t
// CHECK: : Int16{{[[:space:]]+}}= shl(
// CHECK: : Int16{{[[:space:]]+}}= shl(
// CHECK: : Int16{{[[:space:]]+}}= shr(
// CHECK: : Int16{{[[:space:]]+}}= shr(
// uint16_t
// CHECK: : UInt16{{[[:space:]]+}}= shl(
// CHECK: : UInt16{{[[:space:]]+}}= shl(
// CHECK: : UInt16{{[[:space:]]+}}= shr(
// CHECK: : UInt16{{[[:space:]]+}}= shr(
// int
// CHECK: : Int{{[[:space:]]+}}= shl(
// CHECK: : Int{{[[:space:]]+}}= shl(
// CHECK: : Int{{[[:space:]]+}}= shr(
// CHECK: : Int{{[[:space:]]+}}= shr(
// uint
// CHECK: : UInt{{[[:space:]]+}}= shl(
// CHECK: : UInt{{[[:space:]]+}}= shl(
// CHECK: : UInt{{[[:space:]]+}}= shr(
// CHECK: : UInt{{[[:space:]]+}}= shr(
// int64_t
// CHECK: : Int64{{[[:space:]]+}}= shl(
// CHECK: : Int64{{[[:space:]]+}}= shl(
// CHECK: : Int64{{[[:space:]]+}}= shr(
// CHECK: : Int64{{[[:space:]]+}}= shr(
// uint64_t
// CHECK: : UInt64{{[[:space:]]+}}= shl(
// CHECK: : UInt64{{[[:space:]]+}}= shl(
// CHECK: : UInt64{{[[:space:]]+}}= shr(
// CHECK: : UInt64{{[[:space:]]+}}= shr(
