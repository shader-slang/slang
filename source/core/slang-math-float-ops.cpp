#include "slang-math-float-ops.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>

// Design notes:
//
// We implement conversions with integer arithmetic only. Every operand is an exact value: an
// integer, or a `double`, which is a 53-bit integer significand times a power of two. We split
// the operand into a sign, an integer significand and an exponent, and `roundToType()` rounds
// that exact value once to the result type. No intermediate floating-point result is rounded,
// so the host's floating-point environment does not affect the results.

namespace Slang
{

static_assert(std::numeric_limits<double>::is_iec559, "MathFloatOps requires IEEE 754 doubles");

const MathFloatType MathFloatType::DoubleType = MathFloatType{
    .exponentBits = 11,
    .fractionBits = 52,
    .specialValues = MathFloatType::SpecialValues::InfinityAndNaN};
const MathFloatType MathFloatType::FloatType = MathFloatType{
    .exponentBits = 8,
    .fractionBits = 23,
    .specialValues = MathFloatType::SpecialValues::InfinityAndNaN};
const MathFloatType MathFloatType::HalfType = MathFloatType{
    .exponentBits = 5,
    .fractionBits = 10,
    .specialValues = MathFloatType::SpecialValues::InfinityAndNaN};
const MathFloatType MathFloatType::BFloat16Type = MathFloatType{
    .exponentBits = 8,
    .fractionBits = 7,
    .specialValues = MathFloatType::SpecialValues::InfinityAndNaN};
const MathFloatType MathFloatType::FloatE4M3Type = MathFloatType{
    .exponentBits = 4,
    .fractionBits = 3,
    .specialValues = MathFloatType::SpecialValues::NaNOnly};
const MathFloatType MathFloatType::FloatE5M2Type = MathFloatType{
    .exponentBits = 5,
    .fractionBits = 2,
    .specialValues = MathFloatType::SpecialValues::InfinityAndNaN};

namespace
{

constexpr uint64_t kDoubleSignBit = uint64_t(1) << 63;
constexpr uint64_t kDoubleExponentMask = uint64_t(0x7FF) << 52;
constexpr uint64_t kDoubleFractionMask = (uint64_t(1) << 52) - 1;

/// The parameters of a `MathFloatType` that the encoding and rounding code uses.
///
/// Consider `half`: the exponent bias is 15, normal values have exponents from -14 to 15, and the
/// largest finite magnitude encoding is 0x7BFF (65504). E4M3 has no infinity, so its all-ones
/// exponent field also holds finite values: its exponents go up to 8, and its largest finite
/// magnitude encoding is 0x7E (448), because 0x7F is the NaN.
struct FormatInfo
{
    uint32_t fractionBits;
    bool hasInfinity;
    int bias;
    int minNormalExponent;
    int maxFiniteExponent;
    uint64_t fractionMask;
    uint64_t signBit;
    uint64_t maxFiniteMagnitude;
    // The magnitude encoding of an infinity, or of the NaN for a type without infinity.
    uint64_t overflowMagnitude;

    static FormatInfo getInfo(const MathFloatType& type)
    {
        FormatInfo info{};

        // A type is supported if each of its values is exactly a `double`. We also require a
        // fraction bit, because IEEE 754 encodings need one to tell NaN from infinity, and an
        // exponent bias of at least 1.
        SLANG_RELEASE_ASSERT(type.exponentBits >= 2U && type.exponentBits <= 11U);
        SLANG_RELEASE_ASSERT(type.fractionBits >= 1U && type.fractionBits <= 52U);
        info.hasInfinity = type.specialValues == MathFloatType::SpecialValues::InfinityAndNaN;
        // A type without infinity uses the all-ones exponent field for finite values, so its
        // largest exponent exceeds that of the IEEE type with the same width.
        SLANG_RELEASE_ASSERT(info.hasInfinity || type.exponentBits <= 10U);

        info.fractionBits = type.fractionBits;
        const uint64_t allOnesExponent = (uint64_t(1) << type.exponentBits) - 1;
        info.bias = int(allOnesExponent >> 1);
        info.minNormalExponent = 1 - info.bias;
        info.fractionMask = (uint64_t(1) << info.fractionBits) - 1;
        info.signBit = uint64_t(1) << (type.exponentBits + info.fractionBits);
        if (info.hasInfinity)
        {
            info.maxFiniteExponent = int(allOnesExponent) - 1 - info.bias;
            info.maxFiniteMagnitude =
                ((allOnesExponent - 1) << info.fractionBits) | info.fractionMask;
            info.overflowMagnitude = allOnesExponent << info.fractionBits;
        }
        else
        {
            info.maxFiniteExponent = int(allOnesExponent) - info.bias;
            info.maxFiniteMagnitude =
                (allOnesExponent << info.fractionBits) | (info.fractionMask - 1);
            info.overflowMagnitude = (allOnesExponent << info.fractionBits) | info.fractionMask;
        }

        return info;
    }

    bool isNaNMagnitude(uint64_t magnitude) const
    {
        if (hasInfinity)
            return magnitude > overflowMagnitude;
        return magnitude == overflowMagnitude;
    }
};

/// An encoding in a `MathFloatType`, with the `MathFloatResult` flags of producing it.
struct EncodingResult
{
    uint64_t bits{};
    unsigned flags{};
};

/// Return the encoding in `type` of the value `significand * 2^exponent`, with the sign given by
/// `negative`, rounded once to nearest, ties to even.
///
/// We round the significand to the quantum of the result, the weight of its least significant
/// bit: 2^(e - fractionBits) for a result with exponent `e`, and 2^(minNormalExponent -
/// fractionBits) for a subnormal result. Consider 2^60 + 2^36 + 1 converted to `float`. Its
/// exponent is 60, so the quantum is 2^37. The dropped bits, 2^36 + 1, are more than half the
/// quantum, so the significand rounds up and the result is 2^60 + 2^37.
EncodingResult roundToType(
    const MathFloatType& type,
    bool negative,
    uint64_t significand,
    int exponent)
{
    SLANG_ASSERT(significand != 0);
    const FormatInfo info{FormatInfo::getInfo(type)};
    const uint64_t sign = negative ? info.signBit : 0;

    const int leadingExponent = exponent + int(std::bit_width(significand)) - 1;
    // Rounding can raise the exponent by at most one, to a power of two that is larger than
    // every finite value of the type. A larger exponent overflows whatever the rounding.
    if (leadingExponent > info.maxFiniteExponent)
        return {
            sign | info.overflowMagnitude,
            MathFloatResult::Overflow | MathFloatResult::Inexact};

    const int resultExponent = std::max(leadingExponent, info.minNormalExponent);
    const int quantumExponent = resultExponent - int(info.fractionBits);
    const int shift = quantumExponent - exponent;

    uint64_t rounded = 0;
    bool inexact = false;
    if (shift <= 0)
    {
        // The result has at most `fractionBits + 1` significant bits, so the shift cannot
        // overflow.
        rounded = significand << -shift;
    }
    else if (shift > 64)
    {
        // The value is less than 2^(exponent + 64), which is at most half the quantum.
        inexact = true;
    }
    else
    {
        const uint64_t kept = shift == 64 ? 0 : significand >> shift;
        const uint64_t dropped =
            shift == 64 ? significand : significand & ((uint64_t(1) << shift) - 1);
        const uint64_t half = uint64_t(1) << (shift - 1);
        rounded = kept;
        inexact = dropped != 0;
        if (dropped > half || (dropped == half && (kept & 1)))
            rounded++;
    }

    if (rounded == 0)
        return {sign, MathFloatResult::UnderflowToZero | MathFloatResult::Inexact};

    // For a normal result, `rounded` includes the implicit leading bit, which adds one to the
    // biased exponent field. A significand that rounds up to the next power of two carries into
    // the exponent field. For a subnormal result, the exponent field term is zero, and a
    // significand that rounds up to the smallest normal value carries into an exponent field of 1.
    const uint64_t magnitude =
        (uint64_t(resultExponent + info.bias - 1) << info.fractionBits) + rounded;
    if (magnitude > info.maxFiniteMagnitude)
        return {
            sign | info.overflowMagnitude,
            MathFloatResult::Overflow | MathFloatResult::Inexact};
    return {sign | magnitude, inexact ? unsigned(MathFloatResult::Inexact) : 0U};
}

/// Return the encoding in `type` of the `double` `value`, rounded once to nearest, ties to even.
///
/// If `quietNaN` is true, a NaN result has its quiet bit set, as a conversion requires.
/// Otherwise its fraction is the most significant fraction bits of `value`, which preserves a
/// NaN that was stored by `MathFloatValue::fromBits()`.
EncodingResult encodeDouble(const MathFloatType& type, double value, bool quietNaN)
{
    const FormatInfo info{FormatInfo::getInfo(type)};
    const uint64_t bits = std::bit_cast<uint64_t>(value);
    const bool negative = (bits & kDoubleSignBit) != 0;
    const uint64_t sign = negative ? info.signBit : 0;
    const uint64_t biasedExponent = (bits & kDoubleExponentMask) >> 52;
    const uint64_t fraction = bits & kDoubleFractionMask;

    if (biasedExponent == 0x7FF)
    {
        if (fraction == 0)
        {
            if (info.hasInfinity)
                return {sign | info.overflowMagnitude, 0U};
            return {sign | info.overflowMagnitude, MathFloatResult::Overflow};
        }
        if (!info.hasInfinity)
            return {sign | info.overflowMagnitude, 0U};
        uint64_t payload = fraction >> (52 - info.fractionBits);
        if (quietNaN)
            payload |= uint64_t(1) << (info.fractionBits - 1);
        return {sign | info.overflowMagnitude | payload, 0U};
    }

    if (biasedExponent == 0)
    {
        if (fraction == 0)
            return {sign, 0U};
        return roundToType(type, negative, fraction, -1074);
    }
    return roundToType(type, negative, fraction | (uint64_t(1) << 52), int(biasedExponent) - 1075);
}

/// Return the `double` that stores the value with encoding `bits` in `type`, as described for
/// `MathFloatValue`.
double decodeBits(const MathFloatType& type, uint64_t bits)
{
    const FormatInfo info{FormatInfo::getInfo(type)};
    SLANG_RELEASE_ASSERT(type.getBitWidth() == 64U || (bits >> type.getBitWidth()) == 0);

    const bool negative = (bits & info.signBit) != 0;
    const uint64_t magnitude = bits & (info.signBit - 1);
    const uint64_t fraction = magnitude & info.fractionMask;
    const uint64_t exponentField = magnitude >> info.fractionBits;

    if (info.isNaNMagnitude(magnitude))
    {
        return std::bit_cast<double>(
            (negative ? kDoubleSignBit : 0) | kDoubleExponentMask |
            (fraction << (52 - info.fractionBits)));
    }
    if (info.hasInfinity && magnitude == info.overflowMagnitude)
        return negative ? -std::numeric_limits<double>::infinity()
                        : std::numeric_limits<double>::infinity();

    double result;
    if (exponentField == 0)
        result = std::ldexp(double(fraction), info.minNormalExponent - int(info.fractionBits));
    else
        result = std::ldexp(
            double(fraction | (uint64_t(1) << info.fractionBits)),
            int(exponentField) - info.bias - int(info.fractionBits));
    return negative ? -result : result;
}

} // namespace

MathFloatValue MathFloatValue::fromBits(const MathFloatType& type, uint64_t bits)
{
    MathFloatValue ret{};
    ret.type = type;
    ret.value = decodeBits(type, bits);
    return ret;
}

MathFloatValue MathFloatValue::constructFromValue(const MathFloatType& type, double value)
{
    // `value` is exactly a value of `type` if encoding it and decoding the encoding gives back
    // the same `double` bits. The comparison covers signed zeros and NaN payloads.
    const EncodingResult encoding = encodeDouble(type, value, false);
    const MathFloatValue ret = fromBits(type, encoding.bits);
    SLANG_RELEASE_ASSERT(
        encoding.flags == 0 &&
        std::bit_cast<uint64_t>(ret.value) == std::bit_cast<uint64_t>(value));
    return ret;
}

uint64_t MathFloatValue::getBits() const
{
    SLANG_RELEASE_ASSERT(type.hasValue());
    return encodeDouble(type, value, false).bits;
}

bool MathFloatValue::isNaN() const
{
    return std::isnan(value);
}

bool MathFloatValue::isInfinity() const
{
    return std::isinf(value);
}

bool MathFloatValue::isNegative() const
{
    return std::signbit(value);
}

MathFloatResult MathFloatOps::convert(const MathFloatType& resultType, const MathFloatValue& value)
{
    SLANG_RELEASE_ASSERT(value.getType().hasValue());
    if (resultType == value.getType())
        return MathFloatResult{value, 0U};

    const EncodingResult encoding = encodeDouble(resultType, value.getValue(), true);
    return MathFloatResult{MathFloatValue::fromBits(resultType, encoding.bits), encoding.flags};
}

MathFloatResult MathFloatOps::convertFromInt(
    const MathFloatType& resultType,
    const MathIntValue& value)
{
    SLANG_RELEASE_ASSERT(value.hasValue());
    if (value.isZero())
        return MathFloatResult{MathFloatValue::fromBits(resultType, 0), 0U};

    // The magnitude of a negative value is its two's complement negation, which is also correct
    // for the most negative 64-bit value: 0 - 0x8000000000000000 == 0x8000000000000000.
    const bool negative = value.isNegative();
    const uint64_t magnitude =
        negative ? uint64_t(0) - value.getUnsignedValue() : value.getUnsignedValue();
    const EncodingResult encoding = roundToType(resultType, negative, magnitude, 0);
    return MathFloatResult{MathFloatValue::fromBits(resultType, encoding.bits), encoding.flags};
}

} // namespace Slang
