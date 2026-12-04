//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

// Division and remainder by zero are undefined, so IR SCCP reports error E30002 and does not fold
// them. The test covers both operators on each integer type and on `bool`, whose operands are
// converted to `int`, so dividing by `false` divides by zero. The operands are local variables
// initialized with constants, which the front end does not fold, so the errors come from SCCP
// during IR lowering. `tests/ir/sccp-div-rem-folding.slang` and
// `tests/ir/sccp-div-rem-target-defined.slang` cover division by a nonzero constant.

RWStructuredBuffer<int64_t> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    int8_t i8 = int8_t(7);
    int8_t i8Zero = int8_t(0);
    outputBuffer[0] = int64_t(i8 / i8Zero);
//CHECK:                         ^ divide by zero
    outputBuffer[1] = int64_t(i8 % i8Zero);
//CHECK:                         ^ divide by zero

    uint8_t u8 = uint8_t(7);
    uint8_t u8Zero = uint8_t(0);
    outputBuffer[2] = int64_t(u8 / u8Zero);
//CHECK:                         ^ divide by zero
    outputBuffer[3] = int64_t(u8 % u8Zero);
//CHECK:                         ^ divide by zero

    int16_t i16 = int16_t(7);
    int16_t i16Zero = int16_t(0);
    outputBuffer[4] = int64_t(i16 / i16Zero);
//CHECK:                          ^ divide by zero
    outputBuffer[5] = int64_t(i16 % i16Zero);
//CHECK:                          ^ divide by zero

    uint16_t u16 = uint16_t(7);
    uint16_t u16Zero = uint16_t(0);
    outputBuffer[6] = int64_t(u16 / u16Zero);
//CHECK:                          ^ divide by zero
    outputBuffer[7] = int64_t(u16 % u16Zero);
//CHECK:                          ^ divide by zero

    int i32 = int(7);
    int i32Zero = int(0);
    outputBuffer[8] = int64_t(i32 / i32Zero);
//CHECK:                          ^ divide by zero
    outputBuffer[9] = int64_t(i32 % i32Zero);
//CHECK:                          ^ divide by zero

    uint u32 = uint(7);
    uint u32Zero = uint(0);
    outputBuffer[10] = int64_t(u32 / u32Zero);
//CHECK:                           ^ divide by zero
    outputBuffer[11] = int64_t(u32 % u32Zero);
//CHECK:                           ^ divide by zero

    int64_t i64 = int64_t(7);
    int64_t i64Zero = int64_t(0);
    outputBuffer[12] = int64_t(i64 / i64Zero);
//CHECK:                           ^ divide by zero
    outputBuffer[13] = int64_t(i64 % i64Zero);
//CHECK:                           ^ divide by zero

    uint64_t u64 = uint64_t(7);
    uint64_t u64Zero = uint64_t(0);
    outputBuffer[14] = int64_t(u64 / u64Zero);
//CHECK:                           ^ divide by zero
    outputBuffer[15] = int64_t(u64 % u64Zero);
//CHECK:                           ^ divide by zero

    bool b = true;
    bool bZero = false;
    outputBuffer[16] = int64_t(b / bZero);
//CHECK:                         ^ divide by zero
    outputBuffer[17] = int64_t(b % bZero);
//CHECK:                         ^ divide by zero
}
