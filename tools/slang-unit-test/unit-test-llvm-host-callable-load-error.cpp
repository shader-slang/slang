// unit-test-llvm-host-callable-load-error.cpp

#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test-slang-llvm.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// The JIT of a host-callable target links the code when it loads it, so it is the JIT, and not
// a linker, that finds out that nothing defines a function that the code calls. The error of
// the JIT has to reach the caller of the compiler as a diagnostic.
SLANG_UNIT_TEST(llvmHostCallableLoadError, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;

    // The test needs a `slang-llvm` library that has `createLLVMBuilder_V4`: the library of a
    // release before that function fails to load the code as well, but it writes the reason to
    // the standard error stream of the process.
    SlangUnitTest::loadSlangLLVM(globalSession);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_HOST_CALLABLE;

    slang::CompilerOptionEntry emitViaLLVM = {};
    emitViaLLVM.name = slang::CompilerOptionName::EmitCPUMethod;
    emitViaLLVM.value.kind = slang::CompilerOptionValueKind::Int;
    emitViaLLVM.value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = &emitViaLLVM;
    sessionDesc.compilerOptionEntryCount = 1;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    // The initializer of `gValue` runs while the JIT loads the code, and it calls a function
    // that neither the process nor `slang-rt` defines.
    const char* source = R"(
        __extern_cpp int _slang_test_function_without_definition();

        static int gValue = _slang_test_function_without_definition();

        export __extern_cpp int getValue()
        {
            return gValue;
        }
        )";

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmHostCallableLoadError",
        "llvmHostCallableLoadError.slang",
        source,
        diagnostics.writeRef()));
    if (!module && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    ComPtr<slang::IComponentType2> linked2;
    SLANG_CHECK_ABORT(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())) == SLANG_OK);

    ComPtr<ISlangSharedLibrary> sharedLibrary;
    ComPtr<slang::IBlob> loadDiagnostics;
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, sharedLibrary.writeRef(), loadDiagnostics.writeRef());
    SLANG_CHECK(SLANG_FAILED(loadResult));
    SLANG_CHECK(sharedLibrary == nullptr);

    // The diagnostic says which step failed and names the function that is missing.
    SLANG_CHECK_ABORT(loadDiagnostics != nullptr);
    const UnownedStringSlice loadDiagnosticText(
        (const char*)loadDiagnostics->getBufferPointer(),
        loadDiagnostics->getBufferSize());
    SLANG_CHECK(
        loadDiagnosticText.indexOf(
            UnownedStringSlice("Unable to initialize the JIT compiled code")) >= 0);
    SLANG_CHECK(
        loadDiagnosticText.indexOf(UnownedStringSlice("_slang_test_function_without_definition")) >=
        0);
}
