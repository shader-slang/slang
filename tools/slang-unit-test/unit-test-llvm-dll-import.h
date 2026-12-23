// unit-test-llvm-dll-import.h
#pragma once

// The tests of the native boundary of the LLVM back end build a library and a program from
// Slang code, one with the LLVM back end and the other with the C++ back end, and run the
// program, so that the code of each back end calls the code of the other. This header shares
// the runner of such a pair of images between the tests of `[DllImport]` and `[DllExport]`
// functions and the tests of COM interfaces.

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
// When `consumerSource` is not empty, the LLVM back end also builds a shared library from it
// for each run, which the program loads. `name` starts the names of the files. The program
// source and the consumer source follow the definitions of `LIBRARY`, the path of the library
// that a `[DllImport]` names, of `C_LIBRARY`, the name of the C library of the host, and of
// `CONSUMER_LIBRARY`, the path of the shared library that the program loads.
void testProgramAndLibrary(
    UnitTestContext* unitTestContext,
    const char* name,
    ImageFromLLVM imageFromLLVM,
    const Slang::String& librarySource,
    const Slang::String& programSource,
    const Slang::String& consumerSource,
    const char* expectedOutput);

} // namespace LLVMDllImportTest
