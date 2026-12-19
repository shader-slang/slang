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

// Returns the name of the entry point that the LLVM backend defines in the object code of an
// executable or a shared library, or an empty name where the C library of the system starts the
// image. The backend defines the entry point on Windows, where the image links no C runtime.
UnownedStringSlice getLLVMFreestandingEntryPointName();

// Generates an ISlangSharedLibrary or an error.
SlangResult emitLLVMJITFromIR(
    CodeGenContext* codeGenContext,
    IRModule* irModule,
    IArtifact** outArtifact);

} // namespace Slang

#endif
