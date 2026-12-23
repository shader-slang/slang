// SPDX-FileCopyrightText: The Khronos Group, Inc.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "core/slang-math.h"
#include "unit-test/slang-unit-test.h"

#include <math.h>

#if SLANG_PROCESSOR_X86_64
#include <xmmintrin.h>
#endif

using namespace Slang;

// Computes exact values on the positive Half rounding grid, independently of FloatToHalf.
// Code 0x7c00 denotes the hypothetical next finite value, 65536, so the last midpoint
// (65520) also tests the transition from the maximum finite Half to infinity.
static float getHalfRoundingGridValue(unsigned int code)
{
    unsigned int exponent = code / 1024;
    unsigned int fraction = code % 1024;
    return exponent == 0 ? ldexpf(float(fraction), -24)
                         : ldexpf(float(1024 + fraction), int(exponent) - 25);
}

SLANG_UNIT_TEST(mathHalfRoundsEveryFiniteBoundaryToNearestEven, NoRenderApi)
{
    // Test all adjacent finite Half pairs, plus the overflow endpoint at 65536. Their
    // midpoint and its Float32 neighbors are exact dyadic values, independent of the
    // narrowing implementation. Negative values have the same magnitude rounding rule.
    for (unsigned int code = 0; code < 0x7c00; ++code)
    {
        const float lower = getHalfRoundingGridValue(code);
        const float upper = getHalfRoundingGridValue(code + 1);
        const float midpoint = (lower + upper) * 0.5f;
        const unsigned int midpointBits = unsigned(FloatAsInt(midpoint));
        for (unsigned int sign : {0u, 0x80000000u})
        {
            const unsigned int halfSign = sign >> 16;
            SLANG_CHECK(
                FloatToHalf(IntAsFloat(unsigned(FloatAsInt(lower)) | sign)) == (code | halfSign));
            SLANG_CHECK(FloatToHalf(IntAsFloat((midpointBits - 1) | sign)) == (code | halfSign));
            SLANG_CHECK(
                FloatToHalf(IntAsFloat(midpointBits | sign)) == ((code + (code & 1)) | halfSign));
            SLANG_CHECK(
                FloatToHalf(IntAsFloat((midpointBits + 1) | sign)) == ((code + 1) | halfSign));
        }
    }
}

SLANG_UNIT_TEST(mathHalfPreservesSpecialValueClassification, NoRenderApi)
{
    for (unsigned int sign : {0u, 0x80000000u})
    {
        const unsigned int halfSign = sign >> 16;
        for (unsigned int bits : {0u, 1u, 0x007fffffu, 0x00800000u})
            SLANG_CHECK(FloatToHalf(IntAsFloat(bits | sign)) == halfSign);
        for (unsigned int bits : {0x47800000u, 0x7f7fffffu, 0x7f800000u})
            SLANG_CHECK(FloatToHalf(IntAsFloat(bits | sign)) == (halfSign | 0x7c00u));
        for (unsigned int bits : {0x7f800001u, 0x7fa12345u, 0x7fc12345u, 0x7fffffffu})
        {
            const unsigned short result = FloatToHalf(IntAsFloat(bits | sign));
            SLANG_CHECK((result & 0xfc00u) == (halfSign | 0x7c00u));
            SLANG_CHECK((result & 0x03ffu) != 0);
        }
    }
}

SLANG_UNIT_TEST(mathHalfWidensEveryEncodingExactly, NoRenderApi)
{
    // Every Half value is a Float32 value, so each of the 65536 encodings has one right result.
    // An infinity and a NaN keep their fraction in the high bits of the Float32 fraction.
    for (unsigned int code = 0; code < 0x8000; ++code)
    {
        const unsigned int expected = code < 0x7c00
                                          ? unsigned(FloatAsInt(getHalfRoundingGridValue(code)))
                                          : 0x7f800000u | ((code & 0x03ffu) << 13);
        for (unsigned int sign : {0u, 0x80000000u})
        {
            const unsigned short half = (unsigned short)(code | (sign >> 16));
            SLANG_CHECK(unsigned(FloatAsInt(HalfToFloat(half))) == (expected | sign));
        }
    }
}

#if SLANG_PROCESSOR_X86_64
SLANG_UNIT_TEST(mathHalfWidensSubnormalsWhenDenormalsAreZero, NoRenderApi)
{
    // A host can set the mode of SSE in which an operation reads a subnormal operand as zero.
    // A Half subnormal is a normal Float32, so the mode must not change its conversion. We
    // convert under the mode, and check the results after we restore the mode of the host.
    const unsigned int kDenormalsAreZero = 0x0040;
    const unsigned int savedControl = _mm_getcsr();
    unsigned int results[0x0400];
    _mm_setcsr(savedControl | kDenormalsAreZero);
    for (unsigned int code = 0; code < 0x0400; ++code)
        results[code] = unsigned(FloatAsInt(HalfToFloat((unsigned short)code)));
    _mm_setcsr(savedControl);

    for (unsigned int code = 0; code < 0x0400; ++code)
        SLANG_CHECK(results[code] == unsigned(FloatAsInt(getHalfRoundingGridValue(code))));
}
#endif
