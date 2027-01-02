// unit-test-llvm-c-calling-convention.cpp

#include "core/slang-shared-library.h"
#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <stddef.h>
#include <stdint.h>

#if !SLANG_WINDOWS_FAMILY
#include <dlfcn.h>
#endif

using namespace Slang;

// The code that the LLVM backend emits passes values to and from native code as the C calling
// convention of the target says. This test passes values of many shapes across that boundary in
// both directions: the C++ compiler that builds this file compiles one side, and the LLVM backend
// compiles the other side for the JIT. A value survives the trip only when both sides agree on
// the registers and on the memory that hold it.
//
// The types, the functions that make a value of each type from a seed, and the functions that
// reduce a value to a checksum are written once, in the syntax that C++ and Slang share, and both
// compilers compile that text. Each side then compares the checksum of what it received with
// the checksum of the value that it makes from the same seed.

namespace LLVMCCallingConventionTest
{

// The C type of a Slang vector is a struct of its elements, and the C type of a Slang matrix is
// a struct of its rows. These structs have no constructor, so that the C++ compiler passes them
// as C passes a struct.
struct float2
{
    float x, y;
};
struct float3
{
    float x, y, z;
};
struct float4
{
    float x, y, z, w;
};
struct int3
{
    int x, y, z;
};
struct double2
{
    double x, y;
};
struct double3
{
    double x, y, z;
};
struct float2x2
{
    float2 rows[2];
};
struct float3x3
{
    float3 rows[3];
};
struct float4x4
{
    float4 rows[4];
};

// The row of a matrix is the one expression that the two languages spell differently, and a
// field at the offset of 8 bytes behind a 4-byte field is the one declaration: Slang names the
// offset, and C++ declares the 4 bytes in between as a field of `paddingType`, the type of the
// first field. The C++ struct then has the size and the alignment of the Slang struct, and its
// first 8 bytes hold floating-point values or integers as the first field alone decides.
#define ROW(matrix, index) matrix.rows[index]
#define AT_OFFSET_8(paddingType) paddingType padding;
static const char kSlangMacros[] = "#define ROW(matrix, index) matrix[index]\n"
                                   "#define AT_OFFSET_8(paddingType) [[vk::offset(8)]]\n";

// Compiles its argument as C++ and also keeps it as the text `kSharedSource` for Slang. The `#`
// operator does not expand the macros of its operand, so `ROW` and `AT_OFFSET_8` stay in the
// text for the Slang preprocessor.
#define SLANG_C_ABI_SHARED_CODE(...) \
    __VA_ARGS__                      \
    static const char kSharedSource[] = #__VA_ARGS__;

// clang-format off
SLANG_C_ABI_SHARED_CODE(
    // The first four types have at most 8 bytes.
    // A floating-point value and an integer in the same 8 bytes.
    struct Small { float a; int b; };
    // Integers only.
    struct IntPair { int a; int b; };
    // Three bytes, a size that no register has.
    struct Bytes3 { int8_t a; int8_t b; int8_t c; };
    // A `bool` beside integers that are narrower than `int`.
    struct Flags { bool on; int8_t level; int16_t count; };

    // The next seven types have from 9 to 16 bytes.
    // A float and an integer in the first 8 bytes, and a float alone in the rest.
    struct FloatIntFloat { float a; int b; float c; };
    // A struct that ends in padding, inside another struct. C rounds the size of the inner
    // struct up to its alignment and puts `tail` at offset 8, where a layout that packs the
    // fields of a struct, such as the scalar layout, puts it at offset 5.
    struct IntByte { int a; int8_t b; };
    struct PaddedInside { IntByte head; int8_t tail; };
    // Floating-point values only.
    struct Double2 { double x; double y; };
    // Integers only.
    struct Long2 { int64_t a; int64_t b; };
    // One 8-byte part of each kind.
    struct LongDouble { int64_t a; double b; };
    // A field at an explicit offset, which leaves 4 bytes of padding behind the first field:
    // each 8-byte part holds one 4-byte value, one of each kind, in both orders. A struct of
    // two floats is not here, because the padding field would make its C++ counterpart a
    // homogeneous aggregate of three floats on AArch64, which the Slang struct is not.
    struct SpacedFloatInt { float a; AT_OFFSET_8(float) int b; };
    struct SpacedIntFloat { int a; AT_OFFSET_8(int) float b; };

    // The last three types have more than 16 bytes.
    // Integers only.
    struct Long3 { int64_t a; int64_t b; int64_t c; };
    // An array of more floats than any convention passes in registers.
    struct Big { float v[8]; };
    // A vector, an array and another struct inside a struct. The `float` behind the `float3`
    // is where the C layout and the layout of LLVM differ.
    struct Nested { float3 dir; float scale; int ids[2]; Small inner; };

    float2 make_float2(int seed)
    {
        float2 v = { float(seed) + 0.25f, float(seed) * 2.0f };
        return v;
    }
    double checksum_float2(float2 v) { return double(v.x) * 2.0 + double(v.y) * 3.0; }

    float3 make_float3(int seed)
    {
        float3 v = { float(seed) + 0.25f, float(seed) * 2.0f, float(seed) - 1.5f };
        return v;
    }
    double checksum_float3(float3 v)
    {
        return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0;
    }

    float4 make_float4(int seed)
    {
        float4 v = { float(seed) + 0.25f, float(seed) * 2.0f, float(seed) - 1.5f, float(seed) * 0.5f };
        return v;
    }
    double checksum_float4(float4 v)
    {
        return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0 + double(v.w) * 7.0;
    }

    int3 make_int3(int seed)
    {
        int3 v = { seed, seed * 3, seed - 100 };
        return v;
    }
    double checksum_int3(int3 v)
    {
        return double(v.x) * 2.0 + double(v.y) * 3.0 + double(v.z) * 5.0;
    }

    double2 make_double2(int seed)
    {
        double2 v = { double(seed) + 0.125, double(seed) * 4.0 };
        return v;
    }
    double checksum_double2(double2 v) { return v.x * 2.0 + v.y * 3.0; }

    double3 make_double3(int seed)
    {
        double3 v = { double(seed) + 0.125, double(seed) * 4.0, double(seed) - 2.5 };
        return v;
    }
    double checksum_double3(double3 v) { return v.x * 2.0 + v.y * 3.0 + v.z * 5.0; }

    float2x2 make_float2x2(int seed)
    {
        float2x2 v;
        ROW(v, 0) = make_float2(seed);
        ROW(v, 1) = make_float2(seed + 3);
        return v;
    }
    double checksum_float2x2(float2x2 v)
    {
        return checksum_float2(ROW(v, 0)) + checksum_float2(ROW(v, 1)) * 11.0;
    }

    float3x3 make_float3x3(int seed)
    {
        float3x3 v;
        ROW(v, 0) = make_float3(seed);
        ROW(v, 1) = make_float3(seed + 3);
        ROW(v, 2) = make_float3(seed + 6);
        return v;
    }
    double checksum_float3x3(float3x3 v)
    {
        return checksum_float3(ROW(v, 0)) + checksum_float3(ROW(v, 1)) * 11.0 +
               checksum_float3(ROW(v, 2)) * 13.0;
    }

    float4x4 make_float4x4(int seed)
    {
        float4x4 v;
        ROW(v, 0) = make_float4(seed);
        ROW(v, 1) = make_float4(seed + 3);
        ROW(v, 2) = make_float4(seed + 6);
        ROW(v, 3) = make_float4(seed + 9);
        return v;
    }
    double checksum_float4x4(float4x4 v)
    {
        return checksum_float4(ROW(v, 0)) + checksum_float4(ROW(v, 1)) * 11.0 +
               checksum_float4(ROW(v, 2)) * 13.0 + checksum_float4(ROW(v, 3)) * 17.0;
    }

    Small make_Small(int seed)
    {
        Small v = { float(seed) + 0.5f, seed + 1 };
        return v;
    }
    double checksum_Small(Small v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

    IntPair make_IntPair(int seed)
    {
        IntPair v = { seed * 7, -seed };
        return v;
    }
    double checksum_IntPair(IntPair v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

    Bytes3 make_Bytes3(int seed)
    {
        Bytes3 v = { int8_t(seed), int8_t(-seed), int8_t(seed + 7) };
        return v;
    }
    double checksum_Bytes3(Bytes3 v)
    {
        return double(v.a) * 3.0 + double(v.b) * 5.0 + double(v.c) * 7.0;
    }

    Flags make_Flags(int seed)
    {
        Flags v = { (seed % 2) == 1, int8_t(seed - 3), int16_t(seed * 100) };
        return v;
    }
    double checksum_Flags(Flags v)
    {
        return (v.on ? 2.0 : 0.0) + double(v.level) * 3.0 + double(v.count) * 5.0;
    }

    FloatIntFloat make_FloatIntFloat(int seed)
    {
        FloatIntFloat v = { float(seed) + 0.5f, seed + 2, float(seed) * 4.0f };
        return v;
    }
    double checksum_FloatIntFloat(FloatIntFloat v)
    {
        return double(v.a) * 3.0 + double(v.b) * 5.0 + double(v.c) * 7.0;
    }

    PaddedInside make_PaddedInside(int seed)
    {
        PaddedInside v;
        v.head.a = seed * 9;
        v.head.b = int8_t(seed + 4);
        v.tail = int8_t(-seed - 2);
        return v;
    }
    double checksum_PaddedInside(PaddedInside v)
    {
        return double(v.head.a) * 3.0 + double(v.head.b) * 5.0 + double(v.tail) * 7.0;
    }

    Double2 make_Double2(int seed)
    {
        Double2 v = { double(seed) + 0.125, double(seed) * 8.0 };
        return v;
    }
    double checksum_Double2(Double2 v) { return v.x * 3.0 + v.y * 5.0; }

    Long2 make_Long2(int seed)
    {
        Long2 v = { int64_t(seed) * int64_t(65536) * int64_t(65536), int64_t(seed) - 9 };
        return v;
    }
    double checksum_Long2(Long2 v) { return double(v.a) * 3.0 + double(v.b) * 5.0; }

    LongDouble make_LongDouble(int seed)
    {
        LongDouble v = { int64_t(seed) * int64_t(65536) * int64_t(65536) + 1, double(seed) * 0.5 };
        return v;
    }
    double checksum_LongDouble(LongDouble v) { return double(v.a) * 3.0 + v.b * 5.0; }

    // The C++ struct has a padding field between `a` and `b`, so each field is set by name.
    SpacedFloatInt make_SpacedFloatInt(int seed)
    {
        SpacedFloatInt v = {};
        v.a = float(seed) + 0.75f;
        v.b = seed * 6;
        return v;
    }
    double checksum_SpacedFloatInt(SpacedFloatInt v)
    {
        return double(v.a) * 3.0 + double(v.b) * 5.0;
    }

    SpacedIntFloat make_SpacedIntFloat(int seed)
    {
        SpacedIntFloat v = {};
        v.a = seed - 12;
        v.b = float(seed) * 1.5f;
        return v;
    }
    double checksum_SpacedIntFloat(SpacedIntFloat v)
    {
        return double(v.a) * 3.0 + double(v.b) * 5.0;
    }

    Long3 make_Long3(int seed)
    {
        Long3 v = { int64_t(seed), int64_t(seed) * int64_t(65536) * int64_t(65536), int64_t(seed) - 11 };
        return v;
    }
    double checksum_Long3(Long3 v)
    {
        return double(v.a) * 3.0 + double(v.b) * 5.0 + double(v.c) * 7.0;
    }

    Big make_Big(int seed)
    {
        Big v;
        for (int i = 0; i < 8; i++)
            v.v[i] = float(seed + i) * 0.25f;
        return v;
    }
    double checksum_Big(Big v)
    {
        double sum = 0.0;
        for (int i = 0; i < 8; i++)
            sum += double(v.v[i]) * double(i + 1);
        return sum;
    }
    // Whether `v` is the value of `make_Big(seed)` with 1 added to element 3 and every other
    // element unchanged, which is what a function that fills its parameters leaves in it.
    bool isFilledBig(Big v, int seed)
    {
        Big expected = make_Big(seed);
        expected.v[3] = expected.v[3] + 1.0f;
        for (int i = 0; i < 8; i++)
        {
            if (v.v[i] != expected.v[i])
                return false;
        }
        return true;
    }

    Nested make_Nested(int seed)
    {
        Nested v;
        v.dir = make_float3(seed);
        v.scale = float(seed) * 2.0f;
        v.ids[0] = seed + 10;
        v.ids[1] = seed + 20;
        v.inner = make_Small(seed + 1);
        return v;
    }
    double checksum_Nested(Nested v)
    {
        return checksum_float3(v.dir) + double(v.scale) * 11.0 + double(v.ids[0]) * 13.0 +
               double(v.ids[1]) * 17.0 + checksum_Small(v.inner) * 19.0;
    }

    // The checksum of the arguments of a call that has more of them than any convention has
    // registers, so that some of them are on the stack.
    double checksum_manyValues(
        Small a, Double2 b, int c, LongDouble d, float2 e, Long3 f, float4 g, double h,
        IntPair i, float3 j, Big k, int64_t l, Bytes3 m, Nested n)
    {
        return checksum_Small(a) + checksum_Double2(b) * 2.0 + double(c) * 3.0 +
               checksum_LongDouble(d) * 5.0 + checksum_float2(e) * 7.0 + checksum_Long3(f) * 11.0 +
               checksum_float4(g) * 13.0 + h * 17.0 + checksum_IntPair(i) * 19.0 +
               checksum_float3(j) * 23.0 + checksum_Big(k) * 29.0 + double(l) * 31.0 +
               checksum_Bytes3(m) * 37.0 + checksum_Nested(n) * 41.0;
    }
    double checksum_manyVectors(
        float4 a, float4 b, float4 c, float4 d, float4 e, float3 f, float2 g, int3 h,
        double2 i, int j, float2x2 k, double l, float3x3 m)
    {
        return checksum_float4(a) + checksum_float4(b) * 2.0 + checksum_float4(c) * 3.0 +
               checksum_float4(d) * 5.0 + checksum_float4(e) * 7.0 + checksum_float3(f) * 11.0 +
               checksum_float2(g) * 13.0 + checksum_int3(h) * 17.0 + checksum_double2(i) * 19.0 +
               double(j) * 23.0 + checksum_float2x2(k) * 29.0 + l * 31.0 +
               checksum_float3x3(m) * 37.0;
    }

    // The checksum of narrow integers and a `bool`, which some conventions require the caller
    // to extend to the width of a register.
    int checksum_narrowValues(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e)
    {
        return int(a) * 3 + int(b) * 5 + int(c) * 7 + int(d) * 11 + (e ? 13 : 0);
    }
)
// clang-format on

// The C++ structs with a padding field have the layout that the LLVM target gives to the Slang
// structs with a field at an explicit offset.
static_assert(
    sizeof(SpacedFloatInt) == 12 && alignof(SpacedFloatInt) == 4 &&
        offsetof(SpacedFloatInt, b) == 8,
    "SpacedFloatInt has 12 bytes, the alignment of 4, and `b` at the offset of 8");
static_assert(
    sizeof(SpacedIntFloat) == 12 && alignof(SpacedIntFloat) == 4 &&
        offsetof(SpacedIntFloat, b) == 8,
    "SpacedIntFloat has 12 bytes, the alignment of 4, and `b` at the offset of 8");

// A struct type that is passed by value in both directions, except to a function that the
// Slang module defines: such a function takes a struct or an array parameter by address, as
// the functions that the host C++ target generates do.
#define SLANG_C_ABI_STRUCT_TYPES(X) \
    X(Small)                        \
    X(IntPair)                      \
    X(Bytes3)                       \
    X(Flags)                        \
    X(FloatIntFloat)                \
    X(PaddedInside)                 \
    X(Double2)                      \
    X(Long2)                        \
    X(LongDouble)                   \
    X(SpacedFloatInt)               \
    X(SpacedIntFloat)               \
    X(Long3)                        \
    X(Big)                          \
    X(Nested)

// A vector or matrix type, which is passed by value everywhere.
#define SLANG_C_ABI_VALUE_TYPES(X) \
    X(float2)                      \
    X(float3)                      \
    X(float4)                      \
    X(int3)                        \
    X(double2)                     \
    X(double3)                     \
    X(float2x2)                    \
    X(float3x3)                    \
    X(float4x4)

// ## The functions of the host, which the code of the Slang module calls

#define SLANG_C_ABI_HOST_FUNCS(T)                                    \
    extern "C" SLANG_DLL_EXPORT T slangCAbiHostMake_##T(int seed)    \
    {                                                                \
        return make_##T(seed);                                       \
    }                                                                \
    extern "C" SLANG_DLL_EXPORT double slangCAbiHostSum_##T(T value) \
    {                                                                \
        return checksum_##T(value);                                  \
    }

SLANG_C_ABI_STRUCT_TYPES(SLANG_C_ABI_HOST_FUNCS)
SLANG_C_ABI_VALUE_TYPES(SLANG_C_ABI_HOST_FUNCS)

extern "C" SLANG_DLL_EXPORT double slangCAbiHostSumManyValues(
    Small a,
    Double2 b,
    int c,
    LongDouble d,
    float2 e,
    Long3 f,
    float4 g,
    double h,
    IntPair i,
    float3 j,
    Big k,
    int64_t l,
    Bytes3 m,
    Nested n)
{
    return checksum_manyValues(a, b, c, d, e, f, g, h, i, j, k, l, m, n);
}

extern "C" SLANG_DLL_EXPORT double slangCAbiHostSumManyVectors(
    float4 a,
    float4 b,
    float4 c,
    float4 d,
    float4 e,
    float3 f,
    float2 g,
    int3 h,
    double2 i,
    int j,
    float2x2 k,
    double l,
    float3x3 m)
{
    return checksum_manyVectors(a, b, c, d, e, f, g, h, i, j, k, l, m);
}

extern "C" SLANG_DLL_EXPORT void slangCAbiHostFill(
    int seed,
    Small* small,
    float3* vector,
    Nested* nested,
    Big* big)
{
    *small = make_Small(seed);
    vector->y = vector->y + float(seed);
    *nested = make_Nested(seed + 1);
    big->v[3] = big->v[3] + 1.0f;
}

extern "C" SLANG_DLL_EXPORT int slangCAbiHostSumNarrow(
    int8_t a,
    uint8_t b,
    int16_t c,
    uint16_t d,
    bool e)
{
    return checksum_narrowValues(a, b, c, d, e);
}

extern "C" SLANG_DLL_EXPORT int8_t slangCAbiHostNarrow8(int value)
{
    return int8_t(value);
}

extern "C" SLANG_DLL_EXPORT uint16_t slangCAbiHostNarrow16(int value)
{
    return uint16_t(value);
}

extern "C" SLANG_DLL_EXPORT bool slangCAbiHostIsOdd(int value)
{
    return (value & 1) != 0;
}

// ## The Slang module

// The functions that the module declares for each type: the two functions of the host above,
// the same two functions defined in Slang for the host to call, and a function that calls the
// two functions of the host and reports which of them did not agree.
static const char kSlangFuncs[] = R"(
#define TYPE_FUNCS(T) \
    __extern_cpp T slangCAbiHostMake_##T(int seed); \
    __extern_cpp double slangCAbiHostSum_##T(T value); \
    export __extern_cpp T slangMake_##T(int seed) { return make_##T(seed); } \
    export __extern_cpp double slangSum_##T(T value) { return checksum_##T(value); } \
    export __extern_cpp int slangCallHost_##T(int seed) \
    { \
        let expected = checksum_##T(make_##T(seed)); \
        if (checksum_##T(slangCAbiHostMake_##T(seed)) != expected) \
            return 1; \
        if (slangCAbiHostSum_##T(make_##T(seed)) != expected) \
            return 2; \
        return 0; \
    }

__extern_cpp double slangCAbiHostSumManyValues(
    Small a, Double2 b, int c, LongDouble d, float2 e, Long3 f, float4 g, double h,
    IntPair i, float3 j, Big k, int64_t l, Bytes3 m, Nested n);
__extern_cpp double slangCAbiHostSumManyVectors(
    float4 a, float4 b, float4 c, float4 d, float4 e, float3 f, float2 g, int3 h,
    double2 i, int j, float2x2 k, double l, float3x3 m);
__extern_cpp void slangCAbiHostFill(
    int seed, out Small small, inout float3 vector, out Nested nested, inout Big big);
__extern_cpp int slangCAbiHostSumNarrow(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e);
__extern_cpp int8_t slangCAbiHostNarrow8(int value);
__extern_cpp uint16_t slangCAbiHostNarrow16(int value);
__extern_cpp bool slangCAbiHostIsOdd(int value);

export __extern_cpp double slangSumManyVectors(
    float4 a, float4 b, float4 c, float4 d, float4 e, float3 f, float2 g, int3 h,
    double2 i, int j, float2x2 k, double l, float3x3 m)
{
    return checksum_manyVectors(a, b, c, d, e, f, g, h, i, j, k, l, m);
}

export __extern_cpp void slangFill(
    int seed, out Small small, inout float3 vector, out Nested nested, inout Big big)
{
    small = make_Small(seed);
    vector.y = vector.y + float(seed);
    nested = make_Nested(seed + 1);
    big.v[3] = big.v[3] + 1.0f;
}

// Reads a struct through a pointer, which is not a value that the boundary converts: the
// struct has the layout that the code of the target gives to memory.
export __extern_cpp double slangSumAt(Nested* nested)
{
    return checksum_Nested(*nested);
}

export __extern_cpp int slangSumNarrow(int8_t a, uint8_t b, int16_t c, uint16_t d, bool e)
{
    return checksum_narrowValues(a, b, c, d, e);
}

export __extern_cpp int8_t slangNarrow8(int value)
{
    return int8_t(value);
}

export __extern_cpp uint16_t slangNarrow16(int value)
{
    return uint16_t(value);
}

export __extern_cpp bool slangIsOdd(int value)
{
    return (value & 1) != 0;
}

// Calls the functions of the host that are not about one type, and returns the number of the
// first check that failed, or 0.
export __extern_cpp int slangCallHost(int seed)
{
    let manyValues = slangCAbiHostSumManyValues(
        make_Small(seed), make_Double2(seed + 1), seed + 2, make_LongDouble(seed + 3),
        make_float2(seed + 4), make_Long3(seed + 5), make_float4(seed + 6), double(seed) * 0.5,
        make_IntPair(seed + 7), make_float3(seed + 8), make_Big(seed + 9), int64_t(seed) - 40,
        make_Bytes3(seed + 10), make_Nested(seed + 11));
    if (manyValues != checksum_manyValues(
            make_Small(seed), make_Double2(seed + 1), seed + 2, make_LongDouble(seed + 3),
            make_float2(seed + 4), make_Long3(seed + 5), make_float4(seed + 6), double(seed) * 0.5,
            make_IntPair(seed + 7), make_float3(seed + 8), make_Big(seed + 9), int64_t(seed) - 40,
            make_Bytes3(seed + 10), make_Nested(seed + 11)))
        return 1;

    let manyVectors = slangCAbiHostSumManyVectors(
        make_float4(seed), make_float4(seed + 1), make_float4(seed + 2), make_float4(seed + 3),
        make_float4(seed + 4), make_float3(seed + 5), make_float2(seed + 6), make_int3(seed + 7),
        make_double2(seed + 8), seed + 9, make_float2x2(seed + 10), double(seed) * 0.25,
        make_float3x3(seed + 11));
    if (manyVectors != checksum_manyVectors(
            make_float4(seed), make_float4(seed + 1), make_float4(seed + 2), make_float4(seed + 3),
            make_float4(seed + 4), make_float3(seed + 5), make_float2(seed + 6), make_int3(seed + 7),
            make_double2(seed + 8), seed + 9, make_float2x2(seed + 10), double(seed) * 0.25,
            make_float3x3(seed + 11)))
        return 2;

    Small small;
    float3 vector = make_float3(seed);
    Nested nested;
    Big big = make_Big(seed);
    slangCAbiHostFill(seed, small, vector, nested, big);
    if (checksum_Small(small) != checksum_Small(make_Small(seed)))
        return 3;
    if (vector.x != make_float3(seed).x || vector.y != make_float3(seed).y + float(seed) ||
        vector.z != make_float3(seed).z)
        return 4;
    if (checksum_Nested(nested) != checksum_Nested(make_Nested(seed + 1)))
        return 5;
    if (!isFilledBig(big, seed))
        return 6;

    // The narrow values come from wider ones whose upper bits are set, so the call passes the
    // right value only when it extends each of them as the convention requires.
    let wide = seed * 0x01010101 + 0x12a5c300;
    if (slangCAbiHostSumNarrow(
            int8_t(wide >> 8), uint8_t(wide >> 8), int16_t(wide >> 4), uint16_t(wide >> 4),
            (wide & 1) != 0) !=
        checksum_narrowValues(
            int8_t(wide >> 8), uint8_t(wide >> 8), int16_t(wide >> 4), uint16_t(wide >> 4),
            (wide & 1) != 0))
        return 7;
    if (slangCAbiHostNarrow8(wide >> 8) != int8_t(wide >> 8))
        return 8;
    if (slangCAbiHostNarrow16(wide >> 4) != uint16_t(wide >> 4))
        return 9;
    if (slangCAbiHostIsOdd(seed) != ((seed & 1) != 0))
        return 10;
    return 0;
}

// The initializer of each of these constants calls functions of the host at the scope of the
// module, outside of every function, with the seeds 5, 6 and 7.
struct ModuleScopeConstants
{
    static const double bigSum = slangCAbiHostSum_Big(make_Big(5));
    static const Small small = slangCAbiHostMake_Small(6);
    static const double nestedSum = slangCAbiHostSum_Nested(slangCAbiHostMake_Nested(7));
}

// Compares the constants above with the values that `seed` and the two seeds after it give,
// and returns the number of the first one that differs, or 0.
export __extern_cpp int slangCheckModuleScopeCalls(int seed)
{
    if (ModuleScopeConstants.bigSum != checksum_Big(make_Big(seed)))
        return 1;
    if (checksum_Small(ModuleScopeConstants.small) != checksum_Small(make_Small(seed + 1)))
        return 2;
    if (ModuleScopeConstants.nestedSum != checksum_Nested(make_Nested(seed + 2)))
        return 3;
    return 0;
}
)";

#define SLANG_C_ABI_TYPE_FUNCS_TEXT(T) "TYPE_FUNCS(" #T ")\n"
static const char kSlangTypeFuncs[] = SLANG_C_ABI_STRUCT_TYPES(SLANG_C_ABI_TYPE_FUNCS_TEXT)
    SLANG_C_ABI_VALUE_TYPES(SLANG_C_ABI_TYPE_FUNCS_TEXT);

// Makes the functions of the host above visible to the JIT for as long as it lives. The JIT
// resolves the functions that a module declares among the global symbols of the process. On
// Windows, those are the exports of every loaded module. Elsewhere, `slang-test` loads this
// library with `RTLD_LOCAL`, which keeps its symbols out of the global scope, so we open the
// library again to promote them, and close that second reference at the end.
class HostFuncsVisibleToJIT
{
public:
    HostFuncsVisibleToJIT()
    {
#if SLANG_WINDOWS_FAMILY
        m_areVisible = true;
#else
        const String path =
            SharedLibraryUtils::getSharedLibraryFileName((void*)&slangCAbiHostSumManyValues);
        m_library = dlopen(path.getBuffer(), RTLD_NOW | RTLD_NOLOAD | RTLD_GLOBAL);
        m_areVisible = m_library != nullptr;
#endif
    }

    ~HostFuncsVisibleToJIT()
    {
#if !SLANG_WINDOWS_FAMILY
        if (m_library)
            dlclose(m_library);
#endif
    }

    bool areVisible() const { return m_areVisible; }

private:
    bool m_areVisible = false;
#if !SLANG_WINDOWS_FAMILY
    void* m_library = nullptr;
#endif
};

// Records the result of a function of the module that returns the number of its first failed
// check, or 0. The reported text names the configuration and the number, because they say
// which value did not survive which call.
static void checkModuleResult(
    const char* configuration,
    const char* function,
    int seed,
    int failedCheck)
{
    StringBuilder text;
    text << configuration << ": " << function << "(" << seed << ") returned " << failedCheck
         << ", expected 0";
    getTestReporter()
        ->addResultWithLocation(failedCheck == 0, text.getBuffer(), __FILE__, __LINE__);
}

// Records a check that the host makes on a value that came from the module. The reported text
// names the configuration, because every configuration runs the same checks.
static void checkHostResult(const char* configuration, const char* check, bool passed, int line)
{
    StringBuilder text;
    text << configuration << ": " << check;
    getTestReporter()->addResultWithLocation(passed, text.getBuffer(), __FILE__, line);
}
#define SLANG_C_ABI_CHECK(CONDITION) \
    checkHostResult(configuration, #CONDITION, (CONDITION), __LINE__)

// The layout that the options of a compilation give to the memory of the program: the default
// of the target, or the scalar layout, which packs the fields of a struct.
enum class MemoryLayout
{
    TargetDefault,
    Scalar,
};

// Checks that the layout that reflection reports by default for `Nested` is the layout that the
// C++ compiler gives to the struct. Host code shares its memory with native code, which finds
// the fields of a struct at the reported offsets.
static void checkDefaultLayoutIsCLayout(slang::IComponentType* program)
{
    slang::ProgramLayout* programLayout = program->getLayout(0);
    SLANG_CHECK_ABORT(programLayout != nullptr);
    slang::TypeReflection* type = programLayout->findTypeByName("Nested");
    SLANG_CHECK_ABORT(type != nullptr);
    slang::TypeLayoutReflection* layout = programLayout->getTypeLayout(type);
    SLANG_CHECK_ABORT(layout != nullptr && layout->getFieldCount() == 4);

    SLANG_CHECK(layout->getSize() == sizeof(Nested));
    SLANG_CHECK(layout->getFieldByIndex(0)->getOffset() == offsetof(Nested, dir));
    SLANG_CHECK(layout->getFieldByIndex(1)->getOffset() == offsetof(Nested, scale));
    SLANG_CHECK(layout->getFieldByIndex(2)->getOffset() == offsetof(Nested, ids));
    SLANG_CHECK(layout->getFieldByIndex(3)->getOffset() == offsetof(Nested, inner));
}

// Compiles the Slang module for `target` at `optimizationLevel` with `memoryLayout`, loads it
// with the JIT, and passes values across the boundary in both directions. `configuration`
// names the three options in the text of a failed check.
static void checkCallingConvention(
    slang::IGlobalSession* globalSession,
    const char* configuration,
    SlangCompileTarget target,
    SlangOptimizationLevel optimizationLevel,
    MemoryLayout memoryLayout)
{
    slang::TargetDesc targetDesc = {};
    targetDesc.format = target;

    slang::CompilerOptionEntry options[3] = {};
    options[0].name = slang::CompilerOptionName::EmitCPUMethod;
    options[0].value.kind = slang::CompilerOptionValueKind::Int;
    options[0].value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);
    options[1].name = slang::CompilerOptionName::Optimization;
    options[1].value.kind = slang::CompilerOptionValueKind::Int;
    options[1].value.intValue0 = int(optimizationLevel);
    options[2].name = slang::CompilerOptionName::GLSLForceScalarLayout;
    options[2].value.kind = slang::CompilerOptionValueKind::Int;
    options[2].value.intValue0 = memoryLayout == MemoryLayout::Scalar ? 1 : 0;

    // Native code can use memory of the program by its address only where that memory has the
    // C layout, which is the default of a host target.
    const bool memoryHasCLayout =
        target == SLANG_HOST_HOST_CALLABLE && memoryLayout == MemoryLayout::TargetDefault;

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options;
    sessionDesc.compilerOptionEntryCount = SLANG_COUNT_OF(options);

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    StringBuilder source;
    source << kSlangMacros << kSharedSource << "\n" << kSlangFuncs << kSlangTypeFuncs;

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmCCallingConvention",
        "llvmCCallingConvention.slang",
        source.getBuffer(),
        diagnostics.writeRef()));
    if (!module && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    if (memoryHasCLayout)
        checkDefaultLayoutIsCLayout(linked);

    ComPtr<slang::IComponentType2> linked2;
    SLANG_CHECK_ABORT(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())) == SLANG_OK);

    ComPtr<ISlangSharedLibrary> library;
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, library.writeRef(), diagnostics.writeRef());
    if (SLANG_FAILED(loadResult) && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(loadResult == SLANG_OK);

    // For each type, the host takes a value that the module returns, passes a value to the
    // module, and has the module do the same two things with the functions of the host.
#define SLANG_C_ABI_CHECK_TYPE(T, PARAM, ARG)                                                 \
    {                                                                                         \
        auto slangMake = (T(*)(int))library->findFuncByName("slangMake_" #T);                 \
        auto slangSum = (double (*)(PARAM))library->findFuncByName("slangSum_" #T);           \
        auto slangCallHost = (int (*)(int))library->findFuncByName("slangCallHost_" #T);      \
        SLANG_CHECK_ABORT(slangMake&& slangSum&& slangCallHost);                              \
        for (int seed = 1; seed <= 3; seed++)                                                 \
        {                                                                                     \
            T value = make_##T(seed);                                                         \
            SLANG_C_ABI_CHECK(checksum_##T(slangMake(seed)) == checksum_##T(value));          \
            SLANG_C_ABI_CHECK(slangSum(ARG) == checksum_##T(value));                          \
            checkModuleResult(configuration, "slangCallHost_" #T, seed, slangCallHost(seed)); \
        }                                                                                     \
    }
#define SLANG_C_ABI_CHECK_STRUCT_TYPE(T) SLANG_C_ABI_CHECK_TYPE(T, const T*, &value)
#define SLANG_C_ABI_CHECK_VALUE_TYPE(T) SLANG_C_ABI_CHECK_TYPE(T, T, value)

    SLANG_C_ABI_STRUCT_TYPES(SLANG_C_ABI_CHECK_STRUCT_TYPE)
    SLANG_C_ABI_VALUE_TYPES(SLANG_C_ABI_CHECK_VALUE_TYPE)

    typedef double (*SumManyVectorsFunc)(
        float4,
        float4,
        float4,
        float4,
        float4,
        float3,
        float2,
        int3,
        double2,
        int,
        float2x2,
        double,
        float3x3);
    typedef void (*FillFunc)(int, Small*, float3*, Nested*, Big*);
    typedef double (*SumAtFunc)(const Nested*);
    typedef int (*SumNarrowFunc)(int8_t, uint8_t, int16_t, uint16_t, bool);
    typedef int8_t (*Narrow8Func)(int);
    typedef uint16_t (*Narrow16Func)(int);
    typedef bool (*IsOddFunc)(int);
    typedef int (*CallHostFunc)(int);

    auto slangSumManyVectors = (SumManyVectorsFunc)library->findFuncByName("slangSumManyVectors");
    auto slangFill = (FillFunc)library->findFuncByName("slangFill");
    auto slangSumAt = (SumAtFunc)library->findFuncByName("slangSumAt");
    auto slangSumNarrow = (SumNarrowFunc)library->findFuncByName("slangSumNarrow");
    auto slangNarrow8 = (Narrow8Func)library->findFuncByName("slangNarrow8");
    auto slangNarrow16 = (Narrow16Func)library->findFuncByName("slangNarrow16");
    auto slangIsOdd = (IsOddFunc)library->findFuncByName("slangIsOdd");
    auto slangCallHost = (CallHostFunc)library->findFuncByName("slangCallHost");
    auto slangCheckModuleScopeCalls =
        (CallHostFunc)library->findFuncByName("slangCheckModuleScopeCalls");
    SLANG_CHECK_ABORT(slangSumManyVectors && slangFill && slangSumNarrow && slangNarrow8);
    SLANG_CHECK_ABORT(slangNarrow16 && slangIsOdd && slangCallHost && slangSumAt);
    SLANG_CHECK_ABORT(slangCheckModuleScopeCalls);

    // The JIT ran the initializers of the constants of the module when it loaded the module.
    checkModuleResult(
        configuration,
        "slangCheckModuleScopeCalls",
        5,
        slangCheckModuleScopeCalls(5));

    for (int seed = 1; seed <= 3; seed++)
    {
        SLANG_C_ABI_CHECK(
            slangSumManyVectors(
                make_float4(seed),
                make_float4(seed + 1),
                make_float4(seed + 2),
                make_float4(seed + 3),
                make_float4(seed + 4),
                make_float3(seed + 5),
                make_float2(seed + 6),
                make_int3(seed + 7),
                make_double2(seed + 8),
                seed + 9,
                make_float2x2(seed + 10),
                double(seed) * 0.25,
                make_float3x3(seed + 11)) ==
            checksum_manyVectors(
                make_float4(seed),
                make_float4(seed + 1),
                make_float4(seed + 2),
                make_float4(seed + 3),
                make_float4(seed + 4),
                make_float3(seed + 5),
                make_float2(seed + 6),
                make_int3(seed + 7),
                make_double2(seed + 8),
                seed + 9,
                make_float2x2(seed + 10),
                double(seed) * 0.25,
                make_float3x3(seed + 11)));

        Small small = {};
        float3 vector = make_float3(seed);
        Nested nested = {};
        Big big = make_Big(seed);
        slangFill(seed, &small, &vector, &nested, &big);
        SLANG_C_ABI_CHECK(checksum_Small(small) == checksum_Small(make_Small(seed)));
        SLANG_C_ABI_CHECK(vector.x == make_float3(seed).x);
        SLANG_C_ABI_CHECK(vector.y == make_float3(seed).y + float(seed));
        SLANG_C_ABI_CHECK(vector.z == make_float3(seed).z);
        SLANG_C_ABI_CHECK(checksum_Nested(nested) == checksum_Nested(make_Nested(seed + 1)));
        SLANG_C_ABI_CHECK(isFilledBig(big, seed));

        // Where the memory of the program has the C layout, its code reads a struct of the
        // host through a pointer. A kernel target gives the vector in `Nested` the alignment
        // of an LLVM vector, so its code would read the fields after it at other offsets.
        if (memoryHasCLayout)
        {
            const Nested hostNested = make_Nested(seed + 2);
            SLANG_C_ABI_CHECK(slangSumAt(&hostNested) == checksum_Nested(hostNested));
        }

        const int wide = seed * 0x01010101 + 0x12a5c300;
        SLANG_C_ABI_CHECK(
            slangSumNarrow(
                int8_t(wide >> 8),
                uint8_t(wide >> 8),
                int16_t(wide >> 4),
                uint16_t(wide >> 4),
                (wide & 1) != 0) ==
            checksum_narrowValues(
                int8_t(wide >> 8),
                uint8_t(wide >> 8),
                int16_t(wide >> 4),
                uint16_t(wide >> 4),
                (wide & 1) != 0));
        SLANG_C_ABI_CHECK(slangNarrow8(wide >> 8) == int8_t(wide >> 8));
        SLANG_C_ABI_CHECK(slangNarrow16(wide >> 4) == uint16_t(wide >> 4));
        SLANG_C_ABI_CHECK(slangIsOdd(seed) == ((seed & 1) != 0));

        checkModuleResult(configuration, "slangCallHost", seed, slangCallHost(seed));
    }
}

} // namespace LLVMCCallingConventionTest

SLANG_UNIT_TEST(llvmCCallingConvention, NoRenderApi)
{
    using namespace LLVMCCallingConventionTest;

    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }
    HostFuncsVisibleToJIT hostFuncs;
    SLANG_CHECK_ABORT(hostFuncs.areVisible());

    // The memory of a host target has the C layout, so its values cross the boundary as they
    // are. A kernel target aligns a vector as LLVM does, and the scalar layout packs the
    // fields of a struct, so there the boundary also converts each value between the two
    // layouts. Without optimization, each function that the module defines keeps a separate
    // function for native code that converts and calls it; with optimization, LLVM inlines one
    // into the other.
    checkCallingConvention(
        globalSession,
        "host target without optimization",
        SLANG_HOST_HOST_CALLABLE,
        SLANG_OPTIMIZATION_LEVEL_NONE,
        MemoryLayout::TargetDefault);
    checkCallingConvention(
        globalSession,
        "host target with optimization",
        SLANG_HOST_HOST_CALLABLE,
        SLANG_OPTIMIZATION_LEVEL_HIGH,
        MemoryLayout::TargetDefault);
    checkCallingConvention(
        globalSession,
        "kernel target without optimization",
        SLANG_SHADER_HOST_CALLABLE,
        SLANG_OPTIMIZATION_LEVEL_NONE,
        MemoryLayout::TargetDefault);
    checkCallingConvention(
        globalSession,
        "kernel target with optimization",
        SLANG_SHADER_HOST_CALLABLE,
        SLANG_OPTIMIZATION_LEVEL_HIGH,
        MemoryLayout::TargetDefault);
    checkCallingConvention(
        globalSession,
        "host target with the scalar layout, without optimization",
        SLANG_HOST_HOST_CALLABLE,
        SLANG_OPTIMIZATION_LEVEL_NONE,
        MemoryLayout::Scalar);
    checkCallingConvention(
        globalSession,
        "host target with the scalar layout, with optimization",
        SLANG_HOST_HOST_CALLABLE,
        SLANG_OPTIMIZATION_LEVEL_HIGH,
        MemoryLayout::Scalar);
}
