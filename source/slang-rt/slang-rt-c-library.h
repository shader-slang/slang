// slang-rt-c-library.h
#ifndef SLANG_RT_C_LIBRARY_H
#define SLANG_RT_C_LIBRARY_H

// On Windows, an executable or shared library that the LLVM backend emits is linked without a C
// runtime library, and `slang-rt` is its only dependency. The object code still refers to
// functions of the C library by name: the ones that the Slang code calls (`printf`), and the ones
// that LLVM calls on its own to implement an operation (`sinf` for `sin(x)`, `memcpy` for a large
// copy, `memcmp` for a chain of comparisons of adjacent fields, `strlen` for a loop that looks
// for a zero byte, `__chkstk` for a large stack frame).
//
// This file lists those functions, so that `slang-rt` and the compiler agree on them. `slang-rt`
// exports each function `name` as `_slang_rt_name`, and the compiler tells the linker to use that
// export where the image refers to `name`. The functions keep their C names in the object code,
// so the same object code also links against a C runtime library.
//
// A file that uses the lists defines `SLANG_RT_C_FUNCTION(cName, rtName)` and then expands
// `SLANG_RT_C_LIBRARY_FUNCTIONS`.

// The functions exist in a `slang-rt` that is built for Windows with the C runtime library of
// Visual Studio. On the other platforms the C library is a part of the system, and an image
// links it directly.
#if defined(_WIN32) && defined(_MSC_VER)
#define SLANG_RT_HAS_C_LIBRARY 1
#else
#define SLANG_RT_HAS_C_LIBRARY 0
#endif

// The functions of `<math.h>` that LLVM calls for the math intrinsics of the core module. A name
// stands for two functions: `sin` is `sinf` for `float` and `sin` for `double`.
#define SLANG_RT_C_MATH_UNARY_FUNCTIONS(X) \
    X(sin)                                 \
    X(cos)                                 \
    X(tan)                                 \
    X(asin)                                \
    X(acos)                                \
    X(atan)                                \
    X(sinh)                                \
    X(cosh)                                \
    X(tanh)                                \
    X(exp)                                 \
    X(exp2)                                \
    X(log)                                 \
    X(log2)                                \
    X(log10)                               \
    X(floor)                               \
    X(ceil)                                \
    X(trunc)                               \
    X(round)

#define SLANG_RT_C_MATH_BINARY_FUNCTIONS(X) \
    X(pow)                                  \
    X(fmod)                                 \
    X(atan2)

// The functions that have a signature of their own. `__chkstk` probes the pages of a large stack
// frame, and `__extendhfsf2`, `__truncsfhf2` and `__truncdfhf2` convert between `half` and the
// other floating-point types.
#define SLANG_RT_C_OTHER_FUNCTIONS(X)       \
    X(roundevenf, _slang_rt_roundevenf)     \
    X(roundeven, _slang_rt_roundeven)       \
    X(fmaf, _slang_rt_fmaf)                 \
    X(fma, _slang_rt_fma)                   \
    X(frexp, _slang_rt_frexp)               \
    X(ldexp, _slang_rt_ldexp)               \
    X(modff, _slang_rt_modff)               \
    X(modf, _slang_rt_modf)                 \
    X(printf, _slang_rt_printf)             \
    X(puts, _slang_rt_puts)                 \
    X(putchar, _slang_rt_putchar)           \
    X(memcpy, _slang_rt_memcpy)             \
    X(memmove, _slang_rt_memmove)           \
    X(memset, _slang_rt_memset)             \
    X(memcmp, _slang_rt_memcmp)             \
    X(strlen, _slang_rt_strlen)             \
    X(__chkstk, _slang_rt_chkstk)           \
    X(__extendhfsf2, _slang_rt_extendhfsf2) \
    X(__truncsfhf2, _slang_rt_truncsfhf2)   \
    X(__truncdfhf2, _slang_rt_truncdfhf2)

#define SLANG_RT_C_MATH_FUNCTION_PAIR(name)           \
    SLANG_RT_C_FUNCTION(name##f, _slang_rt_##name##f) \
    SLANG_RT_C_FUNCTION(name, _slang_rt_##name)

#define SLANG_RT_C_LIBRARY_FUNCTIONS                                \
    SLANG_RT_C_MATH_UNARY_FUNCTIONS(SLANG_RT_C_MATH_FUNCTION_PAIR)  \
    SLANG_RT_C_MATH_BINARY_FUNCTIONS(SLANG_RT_C_MATH_FUNCTION_PAIR) \
    SLANG_RT_C_OTHER_FUNCTIONS(SLANG_RT_C_FUNCTION)

#endif
