// unit-test-llvm-shared-library.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// The LLVM backend produces a host shared library by linking the object code that it emits. A
// host that loads the library finds the `export` functions in the export table of the image, and
// the initializers of the global variables have run by the time the load returns.
SLANG_UNIT_TEST(llvmSharedLibraryExports, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)) ||
        SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        // The image is linked by the C++ compiler of the host.
        SLANG_IGNORE_TEST;
    }

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_SHARED_LIBRARY;

    // The library is compiled without optimization, so that the initializer of `gBase` below
    // stays in the global constructor. With optimization, LLVM evaluates the initializer at
    // compile time in an image that registers its constructor in `llvm.global_ctors`, and the
    // test would pass even when nothing runs the constructor.
    slang::CompilerOptionEntry options[2] = {};
    options[0].name = slang::CompilerOptionName::EmitCPUMethod;
    options[0].value.kind = slang::CompilerOptionValueKind::Int;
    options[0].value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);
    options[1].name = slang::CompilerOptionName::Optimization;
    options[1].value.kind = slang::CompilerOptionValueKind::Int;
    options[1].value.intValue0 = int(SLANG_OPTIMIZATION_LEVEL_NONE);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options;
    sessionDesc.compilerOptionEntryCount = SLANG_COUNT_OF(options);

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    // `gBase` has an initializer that is not a constant, so `addBase` returns the right value
    // only when the library has run its global initializers while it was loaded. `scale` calls a
    // function of the C library, which the image has to resolve without the host's help. The
    // function is `cos`, which LLVM calls in the C library. LLVM computes a function such as
    // `floor` with an instruction on some targets, AArch64 for one, and then calls nothing.
    // `isEmittedByLLVM` tells whether the LLVM backend emitted the library: the C++ backend
    // builds a library that passes the other checks.
    const char* source = R"(
        export __extern_cpp int isEmittedByLLVM()
        {
            __target_switch
            {
            case llvm:
                return 1;
            case cpp:
                return 0;
            }
        }

        int computeBase()
        {
            return 40;
        }

        static int gBase = computeBase();

        export __extern_cpp int addBase(int x)
        {
            return x + gBase;
        }

        export __extern_cpp float scale(float x)
        {
            return cos(x) * 2.0f;
        }
        )";

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmSharedLibraryExports",
        "llvmSharedLibraryExports.slang",
        source,
        diagnostics.writeRef()));
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    ComPtr<slang::IComponentType2> linked2;
    SLANG_CHECK_ABORT(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())) == SLANG_OK);

    ComPtr<ISlangSharedLibrary> sharedLibrary;
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, sharedLibrary.writeRef(), diagnostics.writeRef());
    if (SLANG_FAILED(loadResult) && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(loadResult == SLANG_OK);

    typedef int (*IsEmittedByLLVMFunc)();
    typedef int (*AddBaseFunc)(int);
    typedef float (*ScaleFunc)(float);

    auto isEmittedByLLVM = (IsEmittedByLLVMFunc)sharedLibrary->findFuncByName("isEmittedByLLVM");
    auto addBase = (AddBaseFunc)sharedLibrary->findFuncByName("addBase");
    auto scale = (ScaleFunc)sharedLibrary->findFuncByName("scale");
    SLANG_CHECK_ABORT(isEmittedByLLVM != nullptr);
    SLANG_CHECK_ABORT(addBase != nullptr);
    SLANG_CHECK_ABORT(scale != nullptr);

    SLANG_CHECK(isEmittedByLLVM() == 1);
    SLANG_CHECK(addBase(2) == 42);
    SLANG_CHECK(scale(0.0f) == 2.0f);
}
