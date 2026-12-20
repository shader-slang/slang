// unit-test-llvm-dll-import.h
#pragma once

#include "core/slang-string.h"
#include "unit-test/slang-unit-test.h"

namespace LLVMDllImportTest
{

// The image of a test that the LLVM back end builds. The C++ back end builds the other one.
enum class ImageFromLLVM
{
    Library,
    Program,
};

// Builds a library from `librarySource` and a program from `programSource`, runs the program,
// and checks that it returns 0 and prints `expectedOutput`. The LLVM back end builds
// `imageFromLLVM` once without and once with optimization, and the program runs with each.
// `name` starts the names of the files. The program source follows the definitions of
// `LIBRARY`, the path of the library that a `[DllImport]` names, and of `C_LIBRARY`, the name
// of the C library of the host.
void testProgramAndLibrary(
    UnitTestContext* unitTestContext,
    const char* name,
    ImageFromLLVM imageFromLLVM,
    const Slang::String& librarySource,
    const Slang::String& programSource,
    const char* expectedOutput);

} // namespace LLVMDllImportTest
