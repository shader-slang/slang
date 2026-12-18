// unit-test-math-float-ops.cpp

#include "core/slang-math-float-ops.h"
#include "core/slang-math.h"
#include "unit-test/slang-unit-test.h"

#include <bit>
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <vector>

using namespace Slang;

// Unit tests for the conversions of MathFloatOps. The expected results do not come from the
// rounding code under test:
// - We decode encodings with the existing decoders in slang-math.h, and compare `float` results
//   with the encodings of host `float` values.
// - We test the rounding of `double` values at the midpoints between neighbouring values of each
//   type, and just below and above the midpoints, where the correct result follows from the
//   definition of round-to-nearest-even.
// - We compare conversions to `float` with the host's conversions, which round once to nearest,
//   ties to even, on the platforms we build for.
// - We compute integer conversions with a separate integer rounding routine.

namespace
{

/// A floating-point type under test, with the encodings of its largest finite value and of the
/// value that an overflowing positive result has: infinity, or NaN for a type without infinity.
struct TypeCase
{
    const char* name;
    MathFloatType type;
    uint64_t maxFiniteBits;
    uint64_t overflowBits;
};

const TypeCase kDouble{
    "double",
    MathFloatType::DoubleType,
    0x7FEFFFFFFFFFFFFFULL,
    0x7FF0000000000000ULL};
const TypeCase kFloat{"float", MathFloatType::FloatType, 0x7F7FFFFF, 0x7F800000};
const TypeCase kHalf{"half", MathFloatType::HalfType, 0x7BFF, 0x7C00};
const TypeCase kBFloat16{"bfloat16", MathFloatType::BFloat16Type, 0x7F7F, 0x7F80};
const TypeCase kFloatE4M3{"FloatE4M3", MathFloatType::FloatE4M3Type, 0x7E, 0x7F};
const TypeCase kFloatE5M2{"FloatE5M2", MathFloatType::FloatE5M2Type, 0x7B, 0x7C};

const TypeCase kSmallTypes[] = {kHalf, kBFloat16, kFloatE4M3, kFloatE5M2};
const TypeCase kAllTypes[] = {kDouble, kFloat, kHalf, kBFloat16, kFloatE4M3, kFloatE5M2};

uint64_t getSignBit(const TypeCase& t)
{
    return uint64_t(1) << (t.type.getBitWidth() - 1);
}

/// Collects failures, and reports the first few of them in detail.
struct FailureLog
{
    int count = 0;

    void fail(const char* message)
    {
        if (count++ < 20)
            getTestReporter()->message(TestMessageType::TestFailure, message);
    }

    /// Check that `result` has the encoding `bits` and exactly the flags `flags`.
    void expect(
        const char* typeName,
        const char* context,
        double input,
        const MathFloatResult& result,
        uint64_t bits,
        unsigned flags)
    {
        const uint64_t gotBits = result.value.getBits();
        if (gotBits == bits && result.flags == flags)
            return;
        char msg[256];
        snprintf(
            msg,
            sizeof msg,
            "%s %s: input %a: got bits 0x%" PRIx64 " flags 0x%x, expected bits 0x%" PRIx64
            " flags 0x%x",
            typeName,
            context,
            input,
            gotBits,
            result.flags,
            bits,
            flags);
        fail(msg);
    }
};

/// Decode `bits` with the existing slang-math.h decoders, or the host `float`/`double` types.
double referenceDecode(const TypeCase& t, uint64_t bits)
{
    if (t.type == MathFloatType::DoubleType)
        return std::bit_cast<double>(bits);
    if (t.type == MathFloatType::FloatType)
        return std::bit_cast<float>(uint32_t(bits));
    if (t.type == MathFloatType::HalfType)
        return HalfToFloat((unsigned short)bits);
    if (t.type == MathFloatType::BFloat16Type)
        return BFloat16ToFloat((unsigned short)bits);
    if (t.type == MathFloatType::FloatE4M3Type)
        return FloatE4M3ToFloat(unsigned(bits));
    return FloatE5M2ToFloat(unsigned(bits));
}

double valueOf(const TypeCase& t, uint64_t bits)
{
    return MathFloatValue::fromBits(t.type, bits).getValue();
}

MathFloatResult convertDouble(const MathFloatType& type, double value)
{
    return MathFloatOps::convert(
        type,
        MathFloatValue::constructFromValue(MathFloatType::DoubleType, value));
}

/// Check the conversions of `double` values around the positive finite encoding `k` of `t` and
/// its upper neighbour: `k` itself, the midpoint, and the `double` values just below and above
/// the midpoint. The same checks run on the negated values.
void checkNeighbours(FailureLog& log, const TypeCase& t, uint64_t k)
{
    const double v = valueOf(t, k);
    const bool atMax = k == t.maxFiniteBits;
    // The upper neighbour of the largest finite value is the value one quantum above it, which
    // the type cannot represent: a result that rounds to it overflows.
    const double w = atMax ? v + (v - valueOf(t, k - 1)) : valueOf(t, k + 1);
    const uint64_t upperBits = atMax ? t.overflowBits : k + 1;
    const unsigned upperFlags = atMax
                                    ? unsigned(MathFloatResult::Overflow | MathFloatResult::Inexact)
                                    : unsigned(MathFloatResult::Inexact);
    // A result of zero from a nonzero input has underflowed.
    const unsigned lowerFlags =
        k == 0 ? unsigned(MathFloatResult::UnderflowToZero | MathFloatResult::Inexact)
               : unsigned(MathFloatResult::Inexact);
    const double mid = (v + w) / 2;
    const bool tieGoesUp = (k & 1) != 0;

    for (const bool negative : {false, true})
    {
        const double s = negative ? -1.0 : 1.0;
        const uint64_t sign = negative ? getSignBit(t) : 0;
        log.expect(t.name, "exact", s * v, convertDouble(t.type, s * v), sign | k, 0);
        log.expect(
            t.name,
            "midpoint",
            s * mid,
            convertDouble(t.type, s * mid),
            sign | (tieGoesUp ? upperBits : k),
            tieGoesUp ? upperFlags : lowerFlags);
        const double below = std::nextafter(mid, 0.0);
        log.expect(
            t.name,
            "below midpoint",
            s * below,
            convertDouble(t.type, s * below),
            sign | k,
            lowerFlags);
        const double above = std::nextafter(mid, std::numeric_limits<double>::infinity());
        log.expect(
            t.name,
            "above midpoint",
            s * above,
            convertDouble(t.type, s * above),
            sign | upperBits,
            upperFlags);
    }
}

/// Return `magnitude` rounded to `precision` significant bits, to nearest, ties to even, and set
/// `inexact` if the value changed. The result is exact as a `double` because it has at most 53
/// significant bits.
double roundIntegerToPrecision(uint64_t magnitude, uint32_t precision, bool& inexact)
{
    const uint32_t length = uint32_t(std::bit_width(magnitude));
    inexact = false;
    if (length <= precision)
        return double(magnitude);
    const uint32_t shift = length - precision;
    uint64_t kept = magnitude >> shift;
    const uint64_t dropped = magnitude & ((uint64_t(1) << shift) - 1);
    const uint64_t half = uint64_t(1) << (shift - 1);
    inexact = dropped != 0;
    if (dropped > half || (dropped == half && (kept & 1)))
        kept++;
    return std::ldexp(double(kept), int(shift));
}

/// Check `convertFromInt(t, value)` against `roundIntegerToPrecision()` and the largest finite
/// value of `t`.
void checkIntConversion(FailureLog& log, const TypeCase& t, const MathIntValue& value)
{
    const MathFloatResult result = MathFloatOps::convertFromInt(t.type, value);
    const bool negative = value.isNegative();
    const uint64_t magnitude =
        negative ? uint64_t(0) - value.getUnsignedValue() : value.getUnsignedValue();
    const uint64_t sign = negative ? getSignBit(t) : 0;

    bool inexact = false;
    const double rounded = roundIntegerToPrecision(magnitude, t.type.getPrecision(), inexact);
    const double input = negative ? -double(magnitude) : double(magnitude);
    if (rounded > valueOf(t, t.maxFiniteBits))
    {
        log.expect(
            t.name,
            "integer overflow",
            input,
            result,
            sign | t.overflowBits,
            MathFloatResult::Overflow | MathFloatResult::Inexact);
        return;
    }
    const uint64_t expectedBits =
        MathFloatValue::constructFromValue(t.type, negative ? -rounded : rounded).getBits();
    // An integer zero converts to +0.0, whatever its type.
    log.expect(
        t.name,
        "integer",
        input,
        result,
        magnitude == 0 ? 0 : expectedBits,
        inexact ? unsigned(MathFloatResult::Inexact) : 0U);
}

} // namespace

// Every encoding of the small types, and samples of `float` and `double`, decodes to the
// reference value and encodes back to the same bits.
SLANG_UNIT_TEST(mathFloatOpsBitsRoundTrip, NoRenderApi)
{
    FailureLog log;
    auto check = [&](const TypeCase& t, uint64_t bits)
    {
        const MathFloatValue v = MathFloatValue::fromBits(t.type, bits);
        const double reference = referenceDecode(t, bits);
        char msg[160];
        if (v.getBits() != bits)
        {
            snprintf(msg, sizeof msg, "%s: bits 0x%" PRIx64 " do not round-trip", t.name, bits);
            log.fail(msg);
        }
        const bool sameValue = std::isnan(reference) ? v.isNaN()
                                                     : (!v.isNaN() && v.getValue() == reference &&
                                                        v.isNegative() == std::signbit(reference));
        if (!sameValue || v.isInfinity() != std::isinf(reference))
        {
            snprintf(
                msg,
                sizeof msg,
                "%s: bits 0x%" PRIx64 " decode to %a, expected %a",
                t.name,
                bits,
                v.getValue(),
                reference);
            log.fail(msg);
        }
    };

    for (const TypeCase& t : kSmallTypes)
        for (uint64_t bits = 0; bits < (uint64_t(1) << t.type.getBitWidth()); bits++)
            check(t, bits);

    for (uint64_t bits = 0; bits <= 0xFFFFFFFFULL; bits += 65521)
        check(kFloat, bits);
    for (uint64_t bits :
         {0x7F800000ULL, 0xFF800000ULL, 0x7F800001ULL, 0x7FC00000ULL, 0x80000001ULL})
        check(kFloat, bits);

    std::mt19937_64 rng(1);
    for (int i = 0; i < 100000; i++)
        check(kDouble, rng());
    for (uint64_t bits :
         {0ULL, 0x8000000000000000ULL, 1ULL, 0x7FF0000000000000ULL, 0x7FF0000000000001ULL})
        check(kDouble, bits);

    SLANG_CHECK(log.count == 0);
}

// Rounding of `double` values at and around the midpoint between each pair of neighbouring
// values: every positive finite value of the small types, and a sample of `float` values.
SLANG_UNIT_TEST(mathFloatOpsConvertNeighbours, NoRenderApi)
{
    FailureLog log;
    for (const TypeCase& t : kSmallTypes)
        for (uint64_t k = 0; k <= t.maxFiniteBits; k++)
            checkNeighbours(log, t, k);

    // For `float`, we check every value at the ends of each binade, where a rounding carry
    // crosses into the next binade, and a sample of the other values.
    for (uint64_t exponentField = 0; exponentField < 0xFF; exponentField++)
    {
        const uint64_t base = exponentField << 23;
        for (uint64_t fraction : {0ULL, 1ULL, 2ULL, 0x7FFFFEULL, 0x7FFFFFULL})
            checkNeighbours(log, kFloat, base | fraction);
    }
    for (uint64_t k = 0; k <= kFloat.maxFiniteBits; k += 4099)
        checkNeighbours(log, kFloat, k);

    SLANG_CHECK(log.count == 0);
}

// Overflow, underflow, special values and the cases from gh-15060.
SLANG_UNIT_TEST(mathFloatOpsConvertBoundaries, NoRenderApi)
{
    FailureLog log;
    constexpr unsigned O = MathFloatResult::Overflow;
    constexpr unsigned U = MathFloatResult::UnderflowToZero;
    constexpr unsigned I = MathFloatResult::Inexact;
    const double inf = std::numeric_limits<double>::infinity();

    struct Case
    {
        const TypeCase* type;
        double input;
        uint64_t bits;
        unsigned flags;
    };
    const Case cases[] = {
        // `double` to `half`, rounded once: 1 + 2^-11 + 2^-40 is above the tie at 1 + 2^-11.
        {&kHalf, 1.0 + std::ldexp(1.0, -11) + std::ldexp(1.0, -40), 0x3C01, I},
        {&kHalf, 1.0 + std::ldexp(1.0, -11), 0x3C00, I},
        {&kHalf, 65504.0, 0x7BFF, 0},
        {&kHalf, 65519.0, 0x7BFF, I},
        {&kHalf, 65520.0, 0x7C00, O | I},
        {&kHalf, -1e10, 0xFC00, O | I},
        {&kHalf, std::ldexp(1.0, -24), 0x0001, 0},
        {&kHalf, std::ldexp(1.0, -25), 0x0000, U | I},
        {&kHalf, -std::ldexp(1.0, -26), 0x8000, U | I},
        {&kHalf, std::ldexp(1.0, -25) + std::ldexp(1.0, -40), 0x0001, I},
        // The tie between the largest subnormal and the smallest normal value rounds up to the
        // even encoding 0x0400.
        {&kHalf, std::ldexp(1023.5, -24), 0x0400, I},
        {&kHalf, -0.0, 0x8000, 0},
        {&kHalf, inf, 0x7C00, 0},
        {&kHalf, -inf, 0xFC00, 0},
        {&kHalf, std::numeric_limits<double>::denorm_min(), 0x0000, U | I},
        // E4M3 has no infinity. 464 is the tie between 448 and 480; 480 would be the NaN
        // encoding, and 448 is even.
        {&kFloatE4M3, 448.0, 0x7E, 0},
        {&kFloatE4M3, 460.0, 0x7E, I},
        {&kFloatE4M3, 464.0, 0x7E, I},
        {&kFloatE4M3, 465.0, 0x7F, O | I},
        {&kFloatE4M3, -480.0, 0xFF, O | I},
        {&kFloatE4M3, inf, 0x7F, O},
        {&kFloatE4M3, -inf, 0xFF, O},
        {&kFloatE4M3, std::ldexp(1.0, -9), 0x01, 0},
        {&kFloatE4M3, std::ldexp(1.0, -10), 0x00, U | I},
        // E5M2: the largest finite value is 57344; 61440 is the tie with 65536.
        {&kFloatE5M2, 57344.0, 0x7B, 0},
        {&kFloatE5M2, 61439.0, 0x7B, I},
        {&kFloatE5M2, 61440.0, 0x7C, O | I},
        {&kFloatE5M2, std::ldexp(1.0, -16), 0x01, 0},
        // bfloat16 has the exponent range of `float`.
        {&kBFloat16, 1.0 + std::ldexp(1.0, -8), 0x3F80, I},
        {&kBFloat16, 1.0 + std::ldexp(3.0, -8), 0x3F82, I},
        {&kBFloat16, std::ldexp(1.0, 128), 0x7F80, O | I},
        {&kBFloat16, std::ldexp(1.0, -133), 0x0001, 0},
        // `float`
        {&kFloat, double(std::numeric_limits<float>::max()), 0x7F7FFFFF, 0},
        {&kFloat, std::ldexp(1.0, 128), 0x7F800000, O | I},
        {&kFloat, std::ldexp(1.0, -149), 0x00000001, 0},
        {&kFloat, std::ldexp(1.0, -150), 0x00000000, U | I},
        {&kFloat, std::numeric_limits<double>::max(), 0x7F800000, O | I},
    };
    for (const Case& c : cases)
        log.expect(
            c.type->name,
            "boundary",
            c.input,
            convertDouble(c.type->type, c.input),
            c.bits,
            c.flags);

    // NaNs keep their sign and the most significant fraction bits, and become quiet.
    struct NaNCase
    {
        const TypeCase* from;
        uint64_t fromBits;
        const TypeCase* to;
        uint64_t bits;
    };
    const NaNCase nanCases[] = {
        {&kFloat, 0x7FC00000, &kHalf, 0x7E00},
        {&kFloat, 0xFFC00000, &kHalf, 0xFE00},
        {&kFloat, 0x7F800001, &kHalf, 0x7E00},
        {&kFloat, 0x7FA00000, &kHalf, 0x7F00},
        {&kHalf, 0x7C01, &kFloat, 0x7FC02000},
        {&kHalf, 0x7E00, &kDouble, 0x7FF8000000000000ULL},
        {&kDouble, 0x7FF0000000000001ULL, &kFloat, 0x7FC00000},
        {&kFloat, 0x7FC00000, &kFloatE4M3, 0x7F},
        {&kFloat, 0xFFC00000, &kFloatE4M3, 0xFF},
        {&kFloatE4M3, 0xFF, &kHalf, 0xFF80},
        {&kFloat, 0x7FC00000, &kFloatE5M2, 0x7E},
        {&kHalf, 0x7C00, &kFloatE4M3, 0x7F},
    };
    for (const NaNCase& c : nanCases)
    {
        const MathFloatValue from = MathFloatValue::fromBits(c.from->type, c.fromBits);
        const bool infToE4M3 = from.isInfinity();
        log.expect(
            c.to->name,
            "NaN or infinity",
            from.getValue(),
            MathFloatOps::convert(c.to->type, from),
            c.bits,
            infToE4M3 ? O : 0U);
    }

    // A conversion to the operand's own type keeps a signaling NaN.
    const MathFloatValue signalingHalf = MathFloatValue::fromBits(MathFloatType::HalfType, 0x7C01);
    log.expect(
        "half",
        "same type",
        signalingHalf.getValue(),
        MathFloatOps::convert(MathFloatType::HalfType, signalingHalf),
        0x7C01,
        0);

    SLANG_CHECK(log.count == 0);
}

// Widening is exact, and `double` to `float` matches the host conversion.
SLANG_UNIT_TEST(mathFloatOpsConvertMatchesHardware, NoRenderApi)
{
    FailureLog log;

    // Every `half` value widens exactly to `float` and `double`, and narrows back exactly.
    for (uint64_t bits = 0; bits < 0x10000; bits++)
    {
        const MathFloatValue h = MathFloatValue::fromBits(MathFloatType::HalfType, bits);
        if (h.isNaN())
            continue;
        for (const TypeCase* wide : {&kFloat, &kDouble})
        {
            const MathFloatResult widened = MathFloatOps::convert(wide->type, h);
            const MathFloatValue expected =
                MathFloatValue::constructFromValue(wide->type, h.getValue());
            log.expect(wide->name, "widen half", h.getValue(), widened, expected.getBits(), 0);
            log.expect(
                "half",
                "narrow back",
                h.getValue(),
                MathFloatOps::convert(MathFloatType::HalfType, widened.value),
                bits,
                0);
        }
    }

    // `double` to `float`, for random values in the range of `float`. The host conversion is
    // only defined there; overflow is covered by mathFloatOpsConvertBoundaries.
    std::mt19937_64 rng(2);
    std::uniform_int_distribution<int> exponentDist(-160, 127);
    for (int i = 0; i < 2000000; i++)
    {
        // Half of the values have few significant bits, so that many are ties or exact.
        uint64_t significand = rng() >> 11;
        if (i & 1)
            significand &= ~((uint64_t(1) << (rng() % 30)) - 1);
        double d = std::ldexp(double(significand | (uint64_t(1) << 52)), exponentDist(rng) - 52);
        if (rng() & 1)
            d = -d;
        if (std::fabs(d) > double(std::numeric_limits<float>::max()))
            continue;
        const float f = float(d);
        unsigned flags = double(f) != d ? unsigned(MathFloatResult::Inexact) : 0U;
        if (f == 0.0f)
            flags |= MathFloatResult::UnderflowToZero;
        log.expect(
            "float",
            "host conversion",
            d,
            convertDouble(MathFloatType::FloatType, d),
            std::bit_cast<uint32_t>(f),
            flags);
    }

    // int64_t to `float` and `double`, compared with the host conversions. We check unsigned
    // values of 2^63 and above against the integer reference in mathFloatOpsConvertFromInt
    // instead, because x86-64 has no instruction for that conversion, and we do not want to rely
    // on how a host compiler emulates it.
    for (int i = 0; i < 1000000; i++)
    {
        const uint64_t magnitude = rng() >> (rng() % 64);
        const int64_t value = int64_t((i & 1) ? uint64_t(0) - magnitude : magnitude);
        const MathIntValue intValue =
            MathIntValue::constructFromValue(MathIntType::Int64Type, value);
        const uint64_t absValue = value < 0 ? uint64_t(0) - uint64_t(value) : uint64_t(value);
        bool floatInexact = false;
        bool doubleInexact = false;
        roundIntegerToPrecision(absValue, 24, floatInexact);
        roundIntegerToPrecision(absValue, 53, doubleInexact);
        const float f = float(value);
        const double d = double(value);
        log.expect(
            "float",
            "host int64_t",
            d,
            MathFloatOps::convertFromInt(MathFloatType::FloatType, intValue),
            std::bit_cast<uint32_t>(f),
            floatInexact ? unsigned(MathFloatResult::Inexact) : 0U);
        log.expect(
            "double",
            "host int64_t",
            d,
            MathFloatOps::convertFromInt(MathFloatType::DoubleType, intValue),
            std::bit_cast<uint64_t>(d),
            doubleInexact ? unsigned(MathFloatResult::Inexact) : 0U);
    }

    SLANG_CHECK(log.count == 0);
}

// Integer conversions, against an integer rounding of the magnitude.
SLANG_UNIT_TEST(mathFloatOpsConvertFromInt, NoRenderApi)
{
    FailureLog log;
    std::vector<MathIntValue> values;
    auto addInt64 = [&](int64_t v)
    { values.push_back(MathIntValue::constructFromValue(MathIntType::Int64Type, v)); };
    auto addUInt64 = [&](uint64_t v)
    { values.push_back(MathIntValue::constructFromValue(MathIntType::UInt64Type, v)); };

    // The values from gh-14833 and gh-15060, and the ends of the 64-bit ranges.
    addUInt64(0xFFFFFFFFFFFFFFFFULL);
    addUInt64(0x8000000000000000ULL);
    addInt64(std::numeric_limits<int64_t>::min());
    addInt64(std::numeric_limits<int64_t>::max());
    addInt64((int64_t(1) << 60) + (int64_t(1) << 36) + 1);
    addInt64(-5000000000LL);
    addInt64(0);
    addInt64(1);
    addInt64(-1);
    for (int64_t v : {65504, 65519, 65520, 100000, -100000, 448, 460, 464, 465, 57344, 61440})
        addInt64(v);
    values.push_back(MathIntValue::constructFromValue(MathIntType::Int8Type, -128));
    values.push_back(MathIntValue::constructFromValue(MathIntType::UInt32Type, 0xFFFFFFFFU));
    values.push_back(MathIntValue::constructFromValue(MathIntType::Int32Type, 16777217));
    values.push_back(MathIntValue::constructFromValue(MathIntType::BoolType, 1));

    // Around each power of two: exact values, ties and values next to ties at every precision.
    for (uint32_t n = 1; n < 64; n++)
    {
        const uint64_t p = uint64_t(1) << n;
        for (uint64_t delta : {0ULL, 1ULL, 2ULL, 3ULL, 5ULL})
        {
            addUInt64(p + delta);
            addUInt64(p - delta);
            addInt64(-int64_t(p - delta));
        }
        for (uint32_t s = 1; s < n; s++)
        {
            const uint64_t half = uint64_t(1) << (s - 1);
            addUInt64(p + half);
            addUInt64(p + half + 1);
            addUInt64(p + half - 1);
            addUInt64(p + (uint64_t(1) << s) + half);
        }
    }

    // Random values of every bit length.
    std::mt19937_64 rng(3);
    for (uint32_t n = 1; n <= 64; n++)
        for (int i = 0; i < 200; i++)
        {
            const uint64_t v = (rng() >> (64 - n)) | (uint64_t(1) << (n - 1));
            addUInt64(v);
            if (n < 64)
                addInt64(-int64_t(v));
        }

    for (const TypeCase& t : kAllTypes)
        for (const MathIntValue& v : values)
            checkIntConversion(log, t, v);

    SLANG_CHECK(log.count == 0);
}

// One case for each result flag, and no flags for an exact conversion.
SLANG_UNIT_TEST(mathFloatOpsConvertFlags, NoRenderApi)
{
    const auto fromInt = [](const MathFloatType& type, int64_t v)
    {
        return MathFloatOps::convertFromInt(
                   type,
                   MathIntValue::constructFromValue(MathIntType::Int64Type, v))
            .flags;
    };
    SLANG_CHECK(fromInt(MathFloatType::FloatType, 16777216) == 0);
    SLANG_CHECK(fromInt(MathFloatType::FloatType, 16777217) == MathFloatResult::Inexact);
    SLANG_CHECK(
        fromInt(MathFloatType::HalfType, 100000) ==
        (MathFloatResult::Overflow | MathFloatResult::Inexact));
    SLANG_CHECK(
        convertDouble(MathFloatType::HalfType, std::ldexp(1.0, -26)).flags ==
        (MathFloatResult::UnderflowToZero | MathFloatResult::Inexact));
    SLANG_CHECK(convertDouble(MathFloatType::HalfType, 0.5).flags == 0);
}
