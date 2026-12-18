#ifndef SLANG_CORE_MATH_FLOAT_OPS_H
#define SLANG_CORE_MATH_FLOAT_OPS_H

// Floating-point operations for compile-time evaluation
//
// The supported types are `double`, `float`, `half`, `bfloat16` and the 8-bit formats E4M3 and
// E5M2. Every value of these formats is exactly representable as a `double`, so `MathFloatValue`
// stores its value in a `double` and records the format in a `MathFloatType`. The operations in
// `MathFloatOps` round each result once, directly to the result format, with round-to-nearest-even.
//
// Note that a result that is rounded twice, for example first to `double` and then to `half`, can
// differ from a single rounding by one ULP. We therefore avoid double rounding in compile-time
// evaluation, so that folded results match the run-time results.

#include "slang-math-int-ops.h"

#include <cstdint>

namespace Slang
{

/// @brief A binary floating-point format whose values are all exactly representable as `double`
/// values.
struct MathFloatType
{
    /// How the format encodes infinities and NaNs.
    enum class SpecialValues : uint8_t
    {
        /// The IEEE 754 encoding: an all-ones exponent field encodes an infinity when the fraction
        /// is zero and a NaN otherwise.
        InfinityAndNaN,

        /// No infinity. Only an all-ones exponent field and an all-ones fraction encode a NaN, and
        /// the other encodings with an all-ones exponent field are finite. E4M3 uses this
        /// encoding, as specified in the OCP 8-bit floating point specification.
        NaNOnly,
    };

    /// Width of the exponent field in bits. Zero for a default-constructed type, which has no
    /// values.
    uint8_t exponentBits{};

    /// Width of the fraction field in bits, excluding the implicit leading bit.
    uint8_t fractionBits{};

    SpecialValues specialValues{};

    /// 11 exponent bits, 52 fraction bits, IEEE 754 binary64
    static const MathFloatType DoubleType;

    /// 8 exponent bits, 23 fraction bits, IEEE 754 binary32
    static const MathFloatType FloatType;

    /// 5 exponent bits, 10 fraction bits, IEEE 754 binary16
    static const MathFloatType HalfType;

    /// 8 exponent bits, 7 fraction bits, the upper half of binary32
    static const MathFloatType BFloat16Type;

    /// 4 exponent bits, 3 fraction bits, no infinity, largest finite value 448
    static const MathFloatType FloatE4M3Type;

    /// 5 exponent bits, 2 fraction bits, IEEE 754 style special values
    static const MathFloatType FloatE5M2Type;

    bool hasValue() const { return exponentBits > 0U; }

    /// Width of the encoding in bits: one sign bit plus the exponent and fraction fields.
    uint32_t getBitWidth() const { return 1U + exponentBits + fractionBits; }

    /// Number of significand bits, including the implicit leading bit.
    uint32_t getPrecision() const { return fractionBits + 1U; }

    bool operator==(const MathFloatType& other) const
    {
        return exponentBits == other.exponentBits && fractionBits == other.fractionBits &&
               specialValues == other.specialValues;
    }
    bool operator!=(const MathFloatType& other) const { return !(*this == other); }
};

/// @brief A value of a `MathFloatType`, stored exactly as a `double`.
///
/// A finite value or an infinity is stored as the `double` with the same value. A NaN is stored
/// as a `double` NaN with the same sign, and with the fraction of the encoding in the most
/// significant bits of the `double` fraction. For example, the `half` NaN 0x7E01 is stored as
/// the `double` with bits 0x7FF8040000000000. This is the layout that widening a NaN to `double`
/// gives, so `fromBits()` and `getBits()` are exact inverses, including signaling NaNs and NaN
/// payloads.
class MathFloatValue
{
private:
    double value{};
    MathFloatType type{};

public:
    /// @brief Constructs a value from its encoding `bits` in `type`.
    ///
    /// Bits above `type.getBitWidth()` must be zero.
    static MathFloatValue fromBits(const MathFloatType& type, uint64_t bits);

    /// @brief Constructs a value of `type` from a `double` that is exactly a value of `type`.
    ///
    /// The value is not rounded. A `value` that `type` cannot represent exactly fails a release
    /// assertion. Use `MathFloatOps::convert()` to round a `double` to `type`.
    static MathFloatValue constructFromValue(const MathFloatType& type, double value);

    /// @brief Returns the encoding of the value in its type.
    uint64_t getBits() const;

    const MathFloatType& getType() const { return type; }

    /// @brief Returns the value as a `double`, with a NaN stored as described for this class.
    double getValue() const { return value; }

    bool isNaN() const;
    bool isInfinity() const;

    /// @brief Returns true if the sign bit is set, including for -0.0 and negative NaNs.
    bool isNegative() const;
};

struct MathFloatResult
{
    MathFloatValue value{};

    enum ResultFlag : unsigned
    {
        // The result has a larger magnitude than the largest finite value of the result type, or
        // the operand is an infinity and the result type has no infinity. The result is an
        // infinity, or a NaN for a type without infinity.
        //
        // Examples:
        // - convert(HalfType, 65520.0) == +infinity (65520 is halfway between 65504 and 65536)
        // - convert(FloatE4M3Type, 480.0) == NaN
        Overflow = 1U << 0,

        // A nonzero value rounds to zero.
        //
        // Example: convert(HalfType, 2^-26) == +0.0
        UnderflowToZero = 1U << 1,

        // The result is not exactly the value of the operation, because it was rounded.
        //
        // Example: convertFromInt(FloatType, 16777217) == 16777216.0
        Inexact = 1U << 2,
    };

    unsigned flags{};
};

/// @brief Floating-point math ops
///
/// Each operation rounds its exact result once to the result type, with round-to-nearest-even.
/// The result flags report overflow, underflow to zero and inexact results, so that the compiler
/// can diagnose a folded value that might differ from a value computed at run time.
///
/// A NaN operand gives a quiet NaN with the same sign. In a type with IEEE 754 special values,
/// the result keeps as many of the most significant fraction bits of the operand as fit, and its
/// quiet bit (the most significant fraction bit) is set. In a type without infinity, the result
/// is the type's NaN.
class MathFloatOps
{
public:
    MathFloatOps() = delete;
    ~MathFloatOps() = delete;

    /// @brief Converts `value` to `resultType`.
    ///
    /// A conversion to the type of `value` returns `value` unchanged, including a signaling NaN.
    ///
    /// Examples:
    /// - convert(HalfType, 1 + 2^-11 + 2^-40) == 1 + 2^-10, Inexact. Note that rounding first to
    ///   `float` would give 1 + 2^-11, a tie for `half`, and then 1.0.
    /// - convert(HalfType, 65504.0) == 65504.0
    /// - convert(HalfType, 65520.0) == +infinity, Overflow | Inexact
    /// - convert(FloatE4M3Type, 460.0) == 448.0, Inexact
    /// - convert(FloatE4M3Type, +infinity) == NaN, Overflow
    static MathFloatResult convert(const MathFloatType& resultType, const MathFloatValue& value);

    /// @brief Converts the integer `value`, read in its own type, to `resultType`.
    ///
    /// Examples:
    /// - convertFromInt(FloatType, uint64_t 0xFFFFFFFFFFFFFFFF) == 2^64, Inexact
    /// - convertFromInt(FloatType, int64_t 2^60 + 2^36 + 1) == 2^60 + 2^37, Inexact. Rounding
    ///   first to `double` would give 2^60 + 2^36, a tie for `float`, and then 2^60.
    /// - convertFromInt(HalfType, int32_t 100000) == +infinity, Overflow | Inexact
    static MathFloatResult convertFromInt(
        const MathFloatType& resultType,
        const MathIntValue& value);
};

} // namespace Slang

#endif // SLANG_CORE_MATH_FLOAT_OPS_H
