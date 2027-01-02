// unit-test-llvm-host-callable-class.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Host code that the LLVM backend emits takes the object runtime from `slang-rt`. An executable
// or a shared library gets `slang-rt` from the link that produces the image. A host-callable
// target has no such link: the JIT resolves the functions when it loads the code, and it has to
// find `slang-rt` by itself, because the host process does not need to have loaded the library.
SLANG_UNIT_TEST(llvmHostCallableClass, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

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

    // The initializer of `gCounter` allocates an object while the JIT loads the code, and
    // `addToCounter` allocates one and destroys it again. `liveObjectCount` shows that the
    // objects are the ones that `slang-rt` counts. The generated code does not release a global
    // variable when the code is unloaded, so the code has `shutdown` for its host to call.
    const char* source = R"(
        __extern_cpp int64_t _slang_rt_get_live_object_count();

        // An object with a value that the functions below read and add to.
        class Counter
        {
            int value;
            __init(int v) { value = v; }
        }

        static Optional<Counter> gCounter = new Counter(40);

        export __extern_cpp int addToCounter(int x)
        {
            Counter local = new Counter(x);
            Counter counter = gCounter.value;
            counter.value += local.value;
            return counter.value;
        }

        export __extern_cpp int liveObjectCount()
        {
            return int(_slang_rt_get_live_object_count());
        }

        export __extern_cpp void shutdown()
        {
            gCounter = none;
        }
        )";

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmHostCallableClass",
        "llvmHostCallableClass.slang",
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
    const SlangResult loadResult =
        linked2->getTargetHostCallable(0, sharedLibrary.writeRef(), diagnostics.writeRef());
    if (SLANG_FAILED(loadResult) && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(loadResult == SLANG_OK);

    typedef int (*AddToCounterFunc)(int);
    typedef int (*LiveObjectCountFunc)();
    typedef void (*ShutdownFunc)();

    auto addToCounter = (AddToCounterFunc)sharedLibrary->findFuncByName("addToCounter");
    auto liveObjectCount = (LiveObjectCountFunc)sharedLibrary->findFuncByName("liveObjectCount");
    auto shutdown = (ShutdownFunc)sharedLibrary->findFuncByName("shutdown");
    SLANG_CHECK_ABORT(addToCounter != nullptr);
    SLANG_CHECK_ABORT(liveObjectCount != nullptr);
    SLANG_CHECK_ABORT(shutdown != nullptr);

    // The object of `gCounter` is alive from the load on, and the object that `addToCounter`
    // allocates is gone when the function returns.
    const int countAfterLoad = liveObjectCount();
    SLANG_CHECK(countAfterLoad >= 1);
    SLANG_CHECK(addToCounter(2) == 42);
    SLANG_CHECK(addToCounter(3) == 45);
    SLANG_CHECK(liveObjectCount() == countAfterLoad);

    // The code destroys the object of `gCounter` before the test releases the code.
    shutdown();
    SLANG_CHECK(liveObjectCount() == countAfterLoad - 1);
}
