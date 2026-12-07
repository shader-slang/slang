//DIAGNOSTIC_TEST:SIMPLE(diag=WGSL):-target wgsl -entry computeMain -stage compute -Wno-30005
//DIAGNOSTIC_TEST:SIMPLE(diag=HLSL):-target hlsl -entry computeMain -stage compute -Wno-30005
//DIAGNOSTIC_TEST:SIMPLE(diag=HLSL):-target dxil -entry computeMain -stage compute -profile sm_6_0 -Wno-30005
//DIAGNOSTIC_TEST:SIMPLE(diag=NONE,exit-code=0):-target spirv -entry computeMain -stage compute -Wno-30005
//DIAGNOSTIC_TEST:SIMPLE(diag=NONE,exit-code=0):-target metal -entry computeMain -stage compute -Wno-30005
//DIAGNOSTIC_TEST:SIMPLE(diag=NONE,exit-code=0):-target cpp -entry computeMain -stage compute -Wno-30005

// Signed `MIN / -1`, signed `MIN % -1`, and shifts whose count is negative or at least the width
// of the shifted type have a target-defined value, so SCCP leaves them unfolded with a warning
// (E30005, disabled here). WGSL rejects all of these operations when the shader is created,
// because their operands are const-expressions, and the DXIL validator rejects the division and
// the remainder, so Slang reports an error for them on those targets. HLSL masks the shift count,
// so shifts are accepted there, and the other targets compute a target-defined value.

RWStructuredBuffer<int> outputBuffer;

// A `static const` initializer is lowered to a module-scope instruction, not to a function body.
static const int kGlobalQuotient = int(0x80000000U) / -1;
//WGSL:                                             ^ error E56116
//WGSL:                                             ^ the value of expression -2147483648 / -1 is target-defined
//HLSL:                                             ^ error E56116
//HLSL:                                             ^ the value of expression -2147483648 / -1 is target-defined

[numthreads(1, 1, 1)]
void computeMain()
{
    int intMin = int(0x80000000U);
    int minusOne = -1;
    int one = 1;
    uint uOne = 1;
    int width = 32;

    outputBuffer[0] = intMin / minusOne;
//WGSL:                      ^ error E56116
//WGSL:                      ^ the value of expression -2147483648 / -1 is target-defined
//HLSL:                      ^ error E56116
//HLSL:                      ^ the value of expression -2147483648 / -1 is target-defined
    outputBuffer[1] = intMin % minusOne;
//WGSL:                      ^ error E56116
//WGSL:                      ^ the value of expression -2147483648 % -1 is target-defined
//HLSL:                      ^ error E56116
//HLSL:                      ^ the value of expression -2147483648 % -1 is target-defined
    outputBuffer[2] = one << width;
//WGSL:                   ^^ error E56116
//WGSL:                   ^^ the value of expression 1 << 32 is target-defined
    outputBuffer[3] = one << minusOne;
//WGSL:                   ^^ error E56116
//WGSL:                   ^^ the value of expression 1 << -1 is target-defined
    outputBuffer[4] = minusOne >> width;
//WGSL:                        ^^ error E56116
//WGSL:                        ^^ the value of expression -1 >> 32 is target-defined
    outputBuffer[5] = one >> minusOne;
//WGSL:                   ^^ error E56116
//WGSL:                   ^^ the value of expression 1 >> -1 is target-defined
    outputBuffer[6] = int(uOne << width);
//WGSL:                        ^^ error E56116
//WGSL:                        ^^ the value of expression 1U << 32 is target-defined
    outputBuffer[7] = int(uOne >> minusOne);
//WGSL:                        ^^ error E56116
//WGSL:                        ^^ the value of expression 1U >> -1 is target-defined

    // Well-defined operations are folded and accepted on every target.
    outputBuffer[8] = intMin / one;
    outputBuffer[9] = one << (width - 1);

    outputBuffer[10] = kGlobalQuotient;
}
