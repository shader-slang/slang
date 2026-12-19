// slang-rt.h
#ifndef SLANG_RT_H
#define SLANG_RT_H

#include "core/slang-com-object.h"
#include "core/slang-smart-pointer.h"
#include "core/slang-string.h"

#ifdef SLANG_RT_DYNAMIC_EXPORT
#define SLANG_RT_API SLANG_DLL_EXPORT
#else
#define SLANG_RT_API
#endif

#if defined(_MSC_VER)
#define SLANG_PRELUDE_SHARED_LIB_EXPORT __declspec(dllexport)
#else
#define SLANG_PRELUDE_SHARED_LIB_EXPORT __attribute__((__visibility__("default")))
// #   define SLANG_PRELUDE_SHARED_LIB_EXPORT __attribute__ ((dllexport))
// __attribute__((__visibility__("default")))
#endif

#define SLANG_PRELUDE_EXPORT extern "C" SLANG_PRELUDE_SHARED_LIB_EXPORT

extern "C"
{
    // The functions take C strings, so that generated code can call them without the C++
    // `Slang::String` type: a `String` of generated code is an array object of the host prelude.
    // Each string argument is a non-null pointer to bytes that end with a zero byte, and the
    // functions keep no pointer to it.

    /// Print `errorMessage` and terminate the process. The function does not return.
    SLANG_RT_API void SLANG_MCALL _slang_rt_abort(const char* errorMessage);

    /// Return the handle of the shared library at `modulePath`, loading it on the first request,
    /// or terminate the process when it cannot be loaded. The runtime keeps the library loaded,
    /// so the caller does not release the handle.
    SLANG_RT_API void* SLANG_MCALL _slang_rt_load_dll(const char* modulePath);

    /// Return the address of the function `funcName` in the library `moduleHandle` (null stands
    /// for `_slang_rt_load_dll("")`), or terminate the process when there is none. `argSize` is
    /// the number of bytes of the function's arguments, from which its `stdcall` name is made.
    SLANG_RT_API void* SLANG_MCALL
    _slang_rt_load_dll_func(void* moduleHandle, const char* funcName, uint32_t argSize);
}

#endif
