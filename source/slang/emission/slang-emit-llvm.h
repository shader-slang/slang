// slang-emit-llvm.h
#ifndef SLANG_EMIT_LLVM_H
#define SLANG_EMIT_LLVM_H

#include "core/slang-basic.h"
#include "slang/ir-passes/slang-ir-link.h"

namespace Slang
{

// Generates a string blob for the given target triple
SlangResult emitLLVMAssemblyFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact);

// Generates an object code blob for the given target triple
SlangResult emitLLVMObjectFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact);

// Returns whether the code that the LLVM backend emits for `target` needs a C runtime library
// (CRT) in the image that it becomes a part of, to start the image and to provide the functions
// of the C library. Only a freestanding image does not: an executable or a shared library that
// a compiler built for Windows with Visual Studio links (`SLANG_RT_HAS_C_LIBRARY`).
bool doesTargetRequireLinkingWithCRT(CodeGenTarget target);

// Returns the name of the entry point that the LLVM backend defines in the object code of a
// freestanding image.
UnownedStringSlice getLLVMFreestandingImageEntryPointName();

// Generates an ISlangSharedLibrary or an error.
SlangResult emitLLVMJITFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact);

} // namespace Slang

#endif
