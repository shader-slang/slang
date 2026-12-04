//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):-target spirv -entry computeMain -stage compute

// A shift whose count is a constant that is negative or at least the width of the shifted type has
// a target-defined value. When the shifted value is not a constant, the shift is diagnosed by
// `checkForOperatorShiftOverflow` with E41030 for `<<` and E41038 for `>>`. The count is printed in
// its own type, so an unsigned count with the top bit set is printed as a large positive value.
// Shifts with a count in range do not warn, and the diagnostic test checks every diagnostic, so
// any extra warning fails it.
//
// When both operands are constants, the shift is instead diagnosed by IR SCCP with E30005, and
// `checkForOperatorShiftOverflow` does not report it a second time.

//TEST_INPUT:ubuffer(stride=8, count=32):out,name=outBuf
RWStructuredBuffer<int64_t> outBuf;

[numthreads(1, 1, 1)]
void computeMain()
{
    // Reading the buffer keeps the shifted values from being constants.
    int x = int(outBuf[0]);
    uint u = uint(outBuf[1]);
    int64_t l = outBuf[2];
    uint64_t ul = uint64_t(outBuf[3]);
    uint8_t u8 = uint8_t(outBuf[4]);
    int16_t i16 = int16_t(outBuf[5]);

    // Counts in range.
    outBuf[0] = x << 31;
    outBuf[1] = x >> 31;
    outBuf[2] = l << 63;
    outBuf[3] = int64_t(ul >> 63);
    outBuf[4] = u8 >> 7;
    outBuf[5] = u8 << 7;
    outBuf[6] = i16 << 15;

    // Counts equal to or greater than the width.
    outBuf[7] = x << 32;
//CHECK:          ^^ left shift overflow
//CHECK:          ^^ target-defined (`int` << `32`).
    outBuf[8] = x >> 32;
//CHECK:          ^^ right shift overflow
//CHECK:          ^^ target-defined (`int` >> `32`).
    outBuf[9] = u >> 40;
//CHECK:          ^^ right shift overflow
//CHECK:          ^^ target-defined (`uint` >> `40`).
    outBuf[10] = l << 64;
//CHECK:           ^^ left shift overflow
//CHECK:           ^^ target-defined (`int64_t` << `64`).
    outBuf[11] = int64_t(ul >> 64);
//CHECK:                    ^^ right shift overflow
//CHECK:                    ^^ target-defined (`uint64_t` >> `64`).
    outBuf[12] = u8 >> 8;
//CHECK:            ^^ right shift overflow
//CHECK:            ^^ target-defined (`uint8_t` >> `8`).
    outBuf[13] = u8 << 8;
//CHECK:            ^^ left shift overflow
//CHECK:            ^^ target-defined (`uint8_t` << `8`).
    outBuf[14] = u8 << 9;
//CHECK:            ^^ left shift overflow
//CHECK:            ^^ target-defined (`uint8_t` << `9`).
    outBuf[15] = i16 >> 16;
//CHECK:             ^^ right shift overflow
//CHECK:             ^^ target-defined (`int16_t` >> `16`).

    // Negative counts.
    outBuf[16] = x << -1;
//CHECK:           ^^ left shift overflow
//CHECK:           ^^ target-defined (`int` << `-1`).
    outBuf[17] = x >> -1;
//CHECK:           ^^ right shift overflow
//CHECK:           ^^ target-defined (`int` >> `-1`).
    outBuf[18] = l >> -64;
//CHECK:           ^^ right shift overflow
//CHECK:           ^^ target-defined (`int64_t` >> `-64`).

    // Unsigned counts are printed as unsigned values.
    outBuf[19] = x << 0xFFFFFFFFu;
//CHECK:           ^^ left shift overflow
//CHECK:           ^^ target-defined (`int` << `4294967295`).
    outBuf[20] = int64_t(ul >> 0xFFFFFFFFFFFFFFFFull);
//CHECK:                    ^^ right shift overflow
//CHECK:                    ^^ target-defined (`uint64_t` >> `18446744073709551615`).

    // After SSA construction, `one` is the constant 1, so both operands are constants and only
    // SCCP reports the shift.
    int one = 1;
    outBuf[21] = one << 32;
//CHECK:             ^^ target-defined value
//CHECK:             ^^ the value of expression 1 << 32 is target-defined.
    outBuf[22] = one >> -1;
//CHECK:             ^^ target-defined value
//CHECK:             ^^ the value of expression 1 >> -1 is target-defined.
}
