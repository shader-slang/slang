// slang-rt-c-library.cpp
#include "slang-rt-c-library.h"

#include "core/slang-math.h"
#include "slang-rt.h"

// We define the functions of this file on Windows only. An image that the LLVM backend emits is
// linked without a C runtime library there, so it takes its startup support and the C library
// functions from `slang-rt`. On the other platforms, the C library is a part of the system, and
// the image links it directly.
#if SLANG_RT_HAS_C_LIBRARY

#include <corecrt_startup.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace Slang;

// Returns `value` converted to a `float` by rounding to odd, so that a later rounding of the
// result to a narrower type equals the direct rounding of `value`.
static float roundDoubleToOddFloat(double value)
{
    const float nearest = float(value);
    if (double(nearest) == value || Math::IsNaN(value))
        return nearest;

    // An inexact conversion gives the `float` toward zero with its lowest bit set. The bit keeps
    // the result off a halfway point of the narrower type, where a second rounding to the
    // nearest value could differ from the direct rounding.
    uint32_t bits = uint32_t(FloatAsInt(nearest));
    // The bits of a `float` grow with its magnitude, so one step toward zero is `bits - 1`. An
    // infinity steps to the largest finite value in the same way.
    if (fabs(double(nearest)) > fabs(value))
        bits--;
    return IntAsFloat(int32_t(bits | 1));
}

// LLVM passes and returns a `half` in the low 16 bits of the first floating-point register. The
// C++ compiler that builds `slang-rt` has no type for it, and a `float` uses the same register,
// so the functions below carry a `half` as the low 16 bits of a `float`.
static float halfBitsAsRegister(uint16_t halfBits)
{
    return IntAsFloat(int32_t(halfBits));
}

// Returns the bits of the `half` nearest to `value`. A NaN gives a quiet NaN with the sign and the
// highest payload bits of `value`.
static uint16_t narrowFloatToHalf(float value)
{
    // `FloatToHalf` gives every NaN the same signaling encoding, and an operation on a signaling
    // NaN raises the invalid exception, so a NaN does not go through it.
    if (!Math::IsNaN(value))
        return FloatToHalf(value);

    // The highest of the 10 fraction bits of a `half` is the quiet bit. The other 9 take the
    // payload bits that follow the quiet bit of the `float`.
    const uint32_t bits = uint32_t(FloatAsInt(value));
    return uint16_t(((bits >> 16) & 0x8000u) | 0x7e00u | ((bits >> 13) & 0x01ffu));
}

// Parses the command line of the process into `__argc` and `__argv`, on the first call only.
//
// The startup code of a C runtime library does this before it calls `main`. A freestanding image
// has no such code, so nothing has parsed the command line when its entry point asks for the
// arguments, and we ask the C runtime library of `slang-rt` to do it. The mode is the default of
// an executable: an argument is taken as it is written, and a wildcard in it is not expanded to
// file names.
static void parseCommandLineOnce()
{
    static const errno_t result = _configure_narrow_argv(_crt_argv_unexpanded_arguments);

    // The call fails only if it cannot allocate the list of the arguments. `__argc` is then 0,
    // and `main` receives no arguments.
    SLANG_UNUSED(result);
}

extern "C"
{
    // The entry point of an executable calls the three functions below. See
    // `emitFreestandingExecutableEntryPoint` in slang-emit-llvm.cpp.

    /// End the process with `exitCode`. The entry point cannot return instead, because a process
    /// whose first thread returns keeps running while it has other threads.
    SLANG_RT_API void _slang_rt_exit(int exitCode)
    {
        exit(exitCode);
    }

    /// Return the number of command-line arguments of the process, as `main` receives it.
    SLANG_RT_API int _slang_rt_get_argc()
    {
        parseCommandLineOnce();
        return __argc;
    }

    /// Return the command-line arguments of the process, as `main` receives them.
    SLANG_RT_API char** _slang_rt_get_argv()
    {
        parseCommandLineOnce();
        return __argv;
    }

#define SLANG_RT_DEFINE_MATH_UNARY_FUNCTION(name)   \
    SLANG_RT_API float _slang_rt_##name##f(float x) \
    {                                               \
        return name##f(x);                          \
    }                                               \
    SLANG_RT_API double _slang_rt_##name(double x)  \
    {                                               \
        return name(x);                             \
    }
    SLANG_RT_C_MATH_UNARY_FUNCTIONS(SLANG_RT_DEFINE_MATH_UNARY_FUNCTION)
#undef SLANG_RT_DEFINE_MATH_UNARY_FUNCTION

#define SLANG_RT_DEFINE_MATH_BINARY_FUNCTION(name)           \
    SLANG_RT_API float _slang_rt_##name##f(float x, float y) \
    {                                                        \
        return name##f(x, y);                                \
    }                                                        \
    SLANG_RT_API double _slang_rt_##name(double x, double y) \
    {                                                        \
        return name(x, y);                                   \
    }
    SLANG_RT_C_MATH_BINARY_FUNCTIONS(SLANG_RT_DEFINE_MATH_BINARY_FUNCTION)
#undef SLANG_RT_DEFINE_MATH_BINARY_FUNCTION

    // The C library of Visual Studio has no `roundeven`. A value that is halfway between two
    // integers rounds to the even one, which is twice the rounding of half the value; `round`
    // is right for every other value. An infinity is returned first, because the difference
    // that finds a halfway value is not defined for it and would raise the invalid exception.
    SLANG_RT_API float _slang_rt_roundevenf(float x)
    {
        if (Math::IsInf(x))
            return x;
        return fabsf(x - truncf(x)) == 0.5f ? 2.0f * roundf(x * 0.5f) : roundf(x);
    }

    SLANG_RT_API double _slang_rt_roundeven(double x)
    {
        if (Math::IsInf(x))
            return x;
        return fabs(x - trunc(x)) == 0.5 ? 2.0 * round(x * 0.5) : round(x);
    }

    SLANG_RT_API float _slang_rt_fmaf(float x, float y, float z)
    {
        return fmaf(x, y, z);
    }

    SLANG_RT_API double _slang_rt_fma(double x, double y, double z)
    {
        return fma(x, y, z);
    }

    SLANG_RT_API double _slang_rt_frexp(double x, int* outExponent)
    {
        return frexp(x, outExponent);
    }

    SLANG_RT_API double _slang_rt_ldexp(double x, int exponent)
    {
        return ldexp(x, exponent);
    }

    SLANG_RT_API float _slang_rt_modff(float x, float* outIntegral)
    {
        return modff(x, outIntegral);
    }

    SLANG_RT_API double _slang_rt_modf(double x, double* outIntegral)
    {
        return modf(x, outIntegral);
    }

    SLANG_RT_API int _slang_rt_printf(const char* format, ...)
    {
        va_list args;
        va_start(args, format);
        const int result = vprintf(format, args);
        va_end(args);
        return result;
    }

    SLANG_RT_API int _slang_rt_puts(const char* text)
    {
        return puts(text);
    }

    SLANG_RT_API int _slang_rt_putchar(int character)
    {
        return putchar(character);
    }

    SLANG_RT_API void* _slang_rt_memcpy(void* dst, const void* src, size_t size)
    {
        return memcpy(dst, src, size);
    }

    SLANG_RT_API void* _slang_rt_memmove(void* dst, const void* src, size_t size)
    {
        return memmove(dst, src, size);
    }

    SLANG_RT_API void* _slang_rt_memset(void* dst, int value, size_t size)
    {
        return memset(dst, value, size);
    }

    SLANG_RT_API int _slang_rt_memcmp(const void* left, const void* right, size_t size)
    {
        return memcmp(left, right, size);
    }

    SLANG_RT_API size_t _slang_rt_strlen(const char* text)
    {
        return strlen(text);
    }

    SLANG_RT_API float _slang_rt_extendhfsf2(float halfInRegister)
    {
        return HalfToFloat(uint16_t(FloatAsInt(halfInRegister)));
    }

    SLANG_RT_API float _slang_rt_truncsfhf2(float value)
    {
        return halfBitsAsRegister(narrowFloatToHalf(value));
    }

    SLANG_RT_API float _slang_rt_truncdfhf2(double value)
    {
        return halfBitsAsRegister(narrowFloatToHalf(roundDoubleToOddFloat(value)));
    }
}

// `__chkstk` does not follow the calling convention of C, so a C++ function cannot forward to it.
// We export the function of the C runtime library itself under the name `_slang_rt_chkstk`.
#pragma comment(linker, "/EXPORT:_slang_rt_chkstk=__chkstk")

#endif // SLANG_RT_HAS_C_LIBRARY
