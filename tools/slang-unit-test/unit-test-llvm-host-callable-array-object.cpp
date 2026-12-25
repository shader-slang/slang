// unit-test-llvm-host-callable-array-object.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Host code that the LLVM backend emits allocates an array object, which is also the storage of
// a `String` and of the containers of the `collections` module, with a function of `slang-rt`.
// A host-callable target has no link that provides `slang-rt`, so the JIT has to resolve that
// function when it loads the code (see `llvmHostCallableClass`).
SLANG_UNIT_TEST(llvmHostCallableArrayObject, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HOST_HOST_CALLABLE;

    // The `collections` module is an experimental module.
    slang::CompilerOptionEntry options[2] = {};
    options[0].name = slang::CompilerOptionName::EmitCPUMethod;
    options[0].value.kind = slang::CompilerOptionValueKind::Int;
    options[0].value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);
    options[1].name = slang::CompilerOptionName::ExperimentalFeature;
    options[1].value.kind = slang::CompilerOptionValueKind::Int;
    options[1].value.intValue0 = 1;

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options;
    sessionDesc.compilerOptionEntryCount = 2;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    // The initializer of `gTable` allocates an array object while the JIT loads the code.
    // `addToTable` fills a list with strings: the list allocates an array object for its
    // elements, and each string is an array object of its own. `lengthOfCopy` makes a string
    // from the bytes that the host passes. `liveObjectCount` shows that the objects are the
    // ones that `slang-rt` counts, and that the functions release what they allocate. The
    // generated code does not release a global variable when the code is unloaded, so the code
    // has `shutdown` for its host to call.
    const char* source = R"(
        import slang.collections;

        __extern_cpp int64_t _slang_rt_get_live_object_count();

        static Optional<RuntimeArrayObject<int>> gTable = new RuntimeArrayObject<int>(4);

        [noinline]
        String makeText(int index)
        {
            if (index % 2 == 0)
                return "even";
            return "odd";
        }

        export __extern_cpp int addToTable(int index, int value)
        {
            RuntimeArrayObject<int> table = gTable.value;
            table[index] += value;

            ArrayList<String> texts;
            for (int i = 0; i < value; i++)
                texts.append(makeText(i));
            int length = 0;
            for (int i = 0; i < texts.count; i++)
                length += texts[i].length;
            return table[index] * 100 + length;
        }

        export __extern_cpp void shutdown()
        {
            gTable = none;
        }

        export __extern_cpp int lengthOfCopy(NativeString text)
        {
            String copy = text;
            return copy.length;
        }

        // Native code passes the `String` parameter of a `[DllExport]` function as a pointer
        // to bytes, and the function gets a string of its own with a copy of these bytes.
        [DllExport]
        int lengthOfText(String text)
        {
            return text.length;
        }

        export __extern_cpp int liveObjectCount()
        {
            return int(_slang_rt_get_live_object_count());
        }
        )";

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmHostCallableArrayObject",
        "llvmHostCallableArrayObject.slang",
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

    typedef int (*AddToTableFunc)(int, int);
    typedef int (*LengthOfCopyFunc)(const char*);
    typedef int (*LengthOfTextFunc)(const char*);
    typedef int (*LiveObjectCountFunc)();
    typedef void (*ShutdownFunc)();

    auto addToTable = (AddToTableFunc)sharedLibrary->findFuncByName("addToTable");
    auto lengthOfCopy = (LengthOfCopyFunc)sharedLibrary->findFuncByName("lengthOfCopy");
    auto lengthOfText = (LengthOfTextFunc)sharedLibrary->findFuncByName("lengthOfText");
    auto liveObjectCount = (LiveObjectCountFunc)sharedLibrary->findFuncByName("liveObjectCount");
    auto shutdown = (ShutdownFunc)sharedLibrary->findFuncByName("shutdown");
    SLANG_CHECK_ABORT(addToTable != nullptr);
    SLANG_CHECK_ABORT(lengthOfCopy != nullptr);
    SLANG_CHECK_ABORT(lengthOfText != nullptr);
    SLANG_CHECK_ABORT(liveObjectCount != nullptr);
    SLANG_CHECK_ABORT(shutdown != nullptr);

    // The array of `gTable` is alive from the load on. The lengths of "even", "odd" and "even"
    // add up to 11, and the element of the table keeps what the calls have added to it.
    const int countAfterLoad = liveObjectCount();
    SLANG_CHECK(countAfterLoad >= 1);
    SLANG_CHECK(addToTable(1, 3) == 311);
    SLANG_CHECK(addToTable(1, 2) == 507);
    SLANG_CHECK(addToTable(2, 0) == 0);
    SLANG_CHECK(lengthOfCopy("copied") == 6);
    SLANG_CHECK(lengthOfCopy("") == 0);
    SLANG_CHECK(lengthOfText("passed") == 6);
    SLANG_CHECK(lengthOfText("") == 0);
    SLANG_CHECK(liveObjectCount() == countAfterLoad);

    // The code destroys the array of `gTable` before the test releases the code.
    shutdown();
    SLANG_CHECK(liveObjectCount() == countAfterLoad - 1);
}
