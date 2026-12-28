#pragma once

#include "core/slang-shared-library.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

namespace SlangUnitTest
{

/// Loads the `slang-llvm` library with the shared library loader of `globalSession`, as the
/// compiler does, for a test of what a library with `createLLVMBuilder_V4` does. The test is
/// ignored when there is no library, and when the library is the one of a release before that
/// function, which a build that does not compile `slang-llvm` from source uses.
inline Slang::ComPtr<ISlangSharedLibrary> loadSlangLLVM(slang::IGlobalSession* globalSession)
{
    // The session gives no loader when it uses the default one.
    ISlangSharedLibraryLoader* loader = globalSession->getSharedLibraryLoader();
    if (!loader)
        loader = Slang::DefaultSharedLibraryLoader::getSingleton();

    Slang::ComPtr<ISlangSharedLibrary> library;
    const SlangResult result = loader->loadSharedLibrary("slang-llvm", library.writeRef());
    if (SLANG_FAILED(result) || !library || !library->findFuncByName("createLLVMBuilder_V4"))
    {
        SLANG_IGNORE_TEST;
    }
    return library;
}

} // namespace SlangUnitTest
