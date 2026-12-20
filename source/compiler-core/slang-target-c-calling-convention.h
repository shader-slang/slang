// slang-target-c-calling-convention.h
//
// The compiler and the `slang-llvm` library share the enumeration in this file. `slang-llvm`
// reads a target triple, because LLVM knows the architectures and the operating systems that a
// triple can name, and reports the C calling convention of the target as one of the values. The
// compiler chooses by that value the rules by which `lowerNativeCallingConvention` rewrites the
// signature of a function that native code defines or calls.

#ifndef SLANG_TARGET_C_CALLING_CONVENTION_H
#define SLANG_TARGET_C_CALLING_CONVENTION_H

#include <cstdint>

namespace Slang
{

/// The C calling convention of a target that code is generated for through LLVM.
///
/// LLVM passes a scalar as the convention of the target requires, but it leaves the rules for an
/// aggregate, and for the extension of a small integer, to the front end. The values name the
/// conventions whose rules the compiler implements.
enum class TargetCCallingConvention : uint32_t
{
    /// A target whose convention the compiler does not implement.
    Unknown = 0,
    /// The System V convention for x86-64, which Linux, macOS and the BSDs use.
    X86_64SystemV,
    /// The Microsoft convention for x86-64.
    X86_64Windows,
    /// The procedure call standard for AArch64, which Linux and Windows use.
    AArch64,
    /// The variant of the AArch64 standard that the Apple platforms use: the caller extends a
    /// small integer.
    AArch64Darwin,
    /// The AArch64 standard as Windows applies it. A C function follows the same rules as with
    /// `AArch64`, and a C++ member function returns every aggregate through memory. Only
    /// `getLLVMTargetCCallingConvention_V2` reports the value; the first version of the query
    /// reports `AArch64` for Windows as well.
    AArch64Windows,
};

} // namespace Slang

#endif
