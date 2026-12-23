// unit-test-llvm-host-callable-library-loader.cpp

#include "core/slang-com-object.h"
#include "core/slang-shared-library.h"
#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

// A shared library loader that counts the requests for `slang-rt`. It loads every library with
// the default loader, except that it refuses `slang-rt` when `refusesSlangRuntime` is set.
class CountingSharedLibraryLoader : public ComBaseObject, public ISlangSharedLibraryLoader
{
public:
    SLANG_COM_BASE_IUNKNOWN_ALL

    explicit CountingSharedLibraryLoader(bool refusesSlangRuntime)
        : refusesSlangRuntime(refusesSlangRuntime)
    {
    }

    SLANG_NO_THROW SlangResult SLANG_MCALL
    loadSharedLibrary(const char* path, ISlangSharedLibrary** outSharedLibrary) SLANG_OVERRIDE
    {
        if (UnownedStringSlice(path) == UnownedStringSlice("slang-rt"))
        {
            slangRuntimeRequestCount++;
            if (refusesSlangRuntime)
                return SLANG_E_NOT_FOUND;
        }
        return DefaultSharedLibraryLoader::getSingleton()->loadSharedLibrary(
            path,
            outSharedLibrary);
    }

    int slangRuntimeRequestCount = 0;

private:
    ISlangUnknown* getInterface(const Guid& guid)
    {
        if (guid == ISlangUnknown::getTypeGuid() ||
            guid == ISlangSharedLibraryLoader::getTypeGuid())
            return static_cast<ISlangSharedLibraryLoader*>(this);
        return nullptr;
    }

    bool refusesSlangRuntime;
};

// A shared library that gives every symbol of `library` except `createLLVMBuilder_V4` and
// `getLLVMTargetCCallingConvention_V1`, which came with it. The rest is what the compiler sees
// of the `slang-llvm` library of a release before these functions.
class LibraryWithoutBuilderVersion4 : public ComBaseObject, public ISlangSharedLibrary
{
public:
    SLANG_COM_BASE_IUNKNOWN_ALL

    explicit LibraryWithoutBuilderVersion4(ISlangSharedLibrary* library)
        : library(library)
    {
    }

    SLANG_NO_THROW void* SLANG_MCALL castAs(const SlangUUID& guid) SLANG_OVERRIDE
    {
        return getInterface(guid);
    }

    SLANG_NO_THROW void* SLANG_MCALL findSymbolAddressByName(char const* name) SLANG_OVERRIDE
    {
        const UnownedStringSlice nameSlice(name);
        if (nameSlice == UnownedStringSlice("createLLVMBuilder_V4") ||
            nameSlice == UnownedStringSlice("getLLVMTargetCCallingConvention_V1"))
            return nullptr;
        return library->findSymbolAddressByName(name);
    }

private:
    ISlangUnknown* getInterface(const Guid& guid)
    {
        if (guid == ISlangUnknown::getTypeGuid() || guid == ISlangCastable::getTypeGuid() ||
            guid == ISlangSharedLibrary::getTypeGuid())
            return static_cast<ISlangSharedLibrary*>(this);
        return nullptr;
    }

    ComPtr<ISlangSharedLibrary> library;
};

// A shared library loader that loads `slang-llvm` as a `LibraryWithoutBuilderVersion4`, and
// every other library with the default loader.
class OlderSlangLLVMLoader : public ComBaseObject, public ISlangSharedLibraryLoader
{
public:
    SLANG_COM_BASE_IUNKNOWN_ALL

    SLANG_NO_THROW SlangResult SLANG_MCALL
    loadSharedLibrary(const char* path, ISlangSharedLibrary** outSharedLibrary) SLANG_OVERRIDE
    {
        ComPtr<ISlangSharedLibrary> library;
        SLANG_RETURN_ON_FAIL(DefaultSharedLibraryLoader::getSingleton()->loadSharedLibrary(
            path,
            library.writeRef()));
        if (UnownedStringSlice(path) == UnownedStringSlice("slang-llvm"))
            library = new LibraryWithoutBuilderVersion4(library);
        *outSharedLibrary = library.detach();
        return SLANG_OK;
    }

private:
    ISlangUnknown* getInterface(const Guid& guid)
    {
        if (guid == ISlangUnknown::getTypeGuid() ||
            guid == ISlangSharedLibraryLoader::getTypeGuid())
            return static_cast<ISlangSharedLibraryLoader*>(this);
        return nullptr;
    }
};

// Compiles `source` for the host-callable target of the LLVM backend in a new session of
// `globalSession`, and returns the result of loading the code and its diagnostics.
SlangResult loadHostCallableViaLLVM(
    slang::IGlobalSession* globalSession,
    const char* source,
    ComPtr<ISlangSharedLibrary>& outSharedLibrary,
    ComPtr<slang::IBlob>& outDiagnostics)
{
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
    SLANG_RETURN_ON_FAIL(globalSession->createSession(sessionDesc, session.writeRef()));

    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "llvmHostCallableLibraryLoader",
        "llvmHostCallableLibraryLoader.slang",
        source,
        outDiagnostics.writeRef()));
    if (!module)
        return SLANG_FAIL;

    ComPtr<slang::IComponentType> linked;
    SLANG_RETURN_ON_FAIL(module->link(linked.writeRef(), outDiagnostics.writeRef()));

    ComPtr<slang::IComponentType2> linked2;
    SLANG_RETURN_ON_FAIL(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef())));

    return linked2->getTargetHostCallable(
        0,
        outSharedLibrary.writeRef(),
        outDiagnostics.writeRef());
}

// Reports the text of `diagnostics` as the reason of a test failure.
void reportDiagnostics(slang::IBlob* diagnostics)
{
    if (diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
}

} // namespace

// JIT compiled code takes the functions of `slang-rt` from the library that the compiler loads
// with the shared library loader of the global session. A host that sets its own loader, for
// example because it keeps the libraries of Slang in a directory of its own, decides with it
// where `slang-rt` comes from, as it does for every other library that the compiler loads.
SLANG_UNIT_TEST(llvmHostCallableLibraryLoader, NoRenderApi)
{
    // The test replaces the loader of the global session, so it does not use the session that
    // the other tests share.
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    ComPtr<CountingSharedLibraryLoader> loader(new CountingSharedLibraryLoader(false));
    globalSession->setSharedLibraryLoader(loader);
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    // The initializer of `gCounter` allocates an object while the JIT loads the code, so the
    // code links against `slang-rt`. The generated code does not release a global variable
    // when the code is unloaded, so the code has `shutdown` for its host to call.
    const char* classSource = R"(
        // An object with a value that the function below adds to.
        class Counter
        {
            int value;
            __init(int v) { value = v; }
        }

        static Optional<Counter> gCounter = new Counter(40);

        export __extern_cpp int addToCounter(int x)
        {
            Counter counter = gCounter.value;
            counter.value += x;
            return counter.value;
        }

        export __extern_cpp void shutdown()
        {
            gCounter = none;
        }
        )";

    typedef int (*AddToCounterFunc)(int);
    typedef void (*ShutdownFunc)();

    // The compiler asks the loader of the global session for `slang-rt`, and the code runs with
    // the library that the loader returns.
    {
        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, classSource, sharedLibrary, diagnostics);
        if (SLANG_FAILED(loadResult))
            reportDiagnostics(diagnostics);
        SLANG_CHECK_ABORT(loadResult == SLANG_OK);
        SLANG_CHECK(loader->slangRuntimeRequestCount == 1);

        auto addToCounter = (AddToCounterFunc)sharedLibrary->findFuncByName("addToCounter");
        auto shutdown = (ShutdownFunc)sharedLibrary->findFuncByName("shutdown");
        SLANG_CHECK_ABORT(addToCounter != nullptr);
        SLANG_CHECK_ABORT(shutdown != nullptr);
        SLANG_CHECK(addToCounter(2) == 42);
        shutdown();
    }

    // The global session keeps the library, so a second compilation, in a session of its own,
    // does not ask the loader again.
    {
        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, classSource, sharedLibrary, diagnostics);
        if (SLANG_FAILED(loadResult))
            reportDiagnostics(diagnostics);
        SLANG_CHECK_ABORT(loadResult == SLANG_OK);
        SLANG_CHECK(loader->slangRuntimeRequestCount == 1);

        auto shutdown = (ShutdownFunc)sharedLibrary->findFuncByName("shutdown");
        SLANG_CHECK_ABORT(shutdown != nullptr);
        shutdown();
    }

    // A new loader decides anew: the global session does not keep the library of the loader
    // before.
    ComPtr<CountingSharedLibraryLoader> refusingLoader(new CountingSharedLibraryLoader(true));
    globalSession->setSharedLibraryLoader(refusingLoader);

    // Code that needs no function of the library loads without it.
    {
        const char* plainSource = R"(
            export __extern_cpp int addOne(int x)
            {
                return x + 1;
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, plainSource, sharedLibrary, diagnostics);
        if (SLANG_FAILED(loadResult))
            reportDiagnostics(diagnostics);
        SLANG_CHECK_ABORT(loadResult == SLANG_OK);
        SLANG_CHECK(refusingLoader->slangRuntimeRequestCount == 1);

        // The JIT links code without initializers at the first lookup of one of its functions,
        // so the lookup is what shows that the code links without the library. The test does
        // not call `addOne`: the function is the first of its code section, and the function
        // check of UBSan reads the bytes in front of a function that is called through a
        // pointer, where the JIT does not have to map memory.
        SLANG_CHECK(sharedLibrary->findFuncByName("addOne") != nullptr);
    }

    // Code that needs a function that nothing defines fails to load, and the diagnostic says
    // that the loader did not load `slang-rt`, which is where the JIT looks for such a function
    // last. A function of `slang-rt` itself does not show this in every process: on Windows, the
    // JIT finds the functions of a library that another global session has loaded.
    {
        const char* unresolvedSource = R"(
            __extern_cpp int _slang_test_function_without_definition();

            static int gValue = _slang_test_function_without_definition();

            export __extern_cpp int getValue()
            {
                return gValue;
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, unresolvedSource, sharedLibrary, diagnostics);
        SLANG_CHECK(SLANG_FAILED(loadResult));
        SLANG_CHECK(sharedLibrary == nullptr);

        // The session does not keep a failed load, so it has asked the loader again.
        SLANG_CHECK(refusingLoader->slangRuntimeRequestCount == 2);

        SLANG_CHECK_ABORT(diagnostics != nullptr);
        const UnownedStringSlice diagnosticText(
            (const char*)diagnostics->getBufferPointer(),
            diagnostics->getBufferSize());
        SLANG_CHECK(diagnosticText.indexOf(UnownedStringSlice("did not load `slang-rt`")) >= 0);
        SLANG_CHECK(
            diagnosticText.indexOf(UnownedStringSlice("_slang_test_function_without_definition")) >=
            0);
    }
}

// A build of the compiler can run with the `slang-llvm` library of an older release, which has
// no `createLLVMBuilder_V4`. Code that needs nothing of that version compiles with it, and code
// that needs the version gets a diagnostic that names the function.
SLANG_UNIT_TEST(llvmLibraryWithoutBuilderVersion4, NoRenderApi)
{
    // The test replaces the loader of the global session, so it does not use the session that
    // the other tests share.
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    ComPtr<OlderSlangLLVMLoader> loader(new OlderSlangLLVMLoader());
    globalSession->setSharedLibraryLoader(loader);
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    // Code without an atomic operation compiles with the builder of version 3.
    {
        const char* plainSource = R"(
            export __extern_cpp int addOne(int x)
            {
                return x + 1;
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, plainSource, sharedLibrary, diagnostics);
        if (SLANG_FAILED(loadResult))
            reportDiagnostics(diagnostics);
        SLANG_CHECK_ABORT(loadResult == SLANG_OK);
        SLANG_CHECK(sharedLibrary->findFuncByName("addOne") != nullptr);
    }

    // The code of a class counts references with atomic operations, which the builder has from
    // version 4 on. The compilation fails with an error about the library, and not with an
    // internal error of the compiler.
    {
        const char* classSource = R"(
            class Counter
            {
                int value;
                __init(int v) { value = v; }
            }

            export __extern_cpp int makeCounter(int x)
            {
                Counter counter = new Counter(x);
                return counter.value;
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, classSource, sharedLibrary, diagnostics);
        SLANG_CHECK(SLANG_FAILED(loadResult));
        SLANG_CHECK(sharedLibrary == nullptr);

        SLANG_CHECK_ABORT(diagnostics != nullptr);
        const UnownedStringSlice diagnosticText(
            (const char*)diagnostics->getBufferPointer(),
            diagnostics->getBufferSize());
        SLANG_CHECK(
            diagnosticText.indexOf(
                UnownedStringSlice("has no function 'createLLVMBuilder_V4', which an atomic "
                                   "operation needs")) >= 0);
        SLANG_CHECK(diagnosticText.indexOf(UnownedStringSlice("internal error")) < 0);
    }

    // A function that native code calls takes a vector as C passes a struct of its elements,
    // which depends on the calling convention of the target. The library tells the convention
    // from the release with version 4 on, so the compilation fails with the same error.
    {
        const char* vectorSource = R"(
            export __extern_cpp float sumOf(float2 v)
            {
                return v.x + v.y;
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, vectorSource, sharedLibrary, diagnostics);
        SLANG_CHECK(SLANG_FAILED(loadResult));
        SLANG_CHECK(sharedLibrary == nullptr);

        SLANG_CHECK_ABORT(diagnostics != nullptr);
        const UnownedStringSlice diagnosticText(
            (const char*)diagnostics->getBufferPointer(),
            diagnostics->getBufferSize());
        SLANG_CHECK(
            diagnosticText.indexOf(
                UnownedStringSlice("has no function 'getLLVMTargetCCallingConvention_V1', which "
                                   "the C calling convention of this function needs")) >= 0);
        SLANG_CHECK(diagnosticText.indexOf(UnownedStringSlice("internal error")) < 0);
    }

    // A `[DllImport]` function is called through the address that it loads, and the builder
    // emits a call through an address from version 4 on. The signature of this import needs no
    // calling convention, so the back end is the one that reports the library.
    {
        const char* importSource = R"(
            [DllImport("library-of-llvmLibraryWithoutBuilderVersion4", "parse")]
            int parse(NativeString text);

            export __extern_cpp int parseSeven()
            {
                return parse("7");
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, importSource, sharedLibrary, diagnostics);
        SLANG_CHECK(SLANG_FAILED(loadResult));
        SLANG_CHECK(sharedLibrary == nullptr);

        SLANG_CHECK_ABORT(diagnostics != nullptr);
        const UnownedStringSlice diagnosticText(
            (const char*)diagnostics->getBufferPointer(),
            diagnostics->getBufferSize());
        SLANG_CHECK(
            diagnosticText.indexOf(
                UnownedStringSlice("has no function 'createLLVMBuilder_V4', which a call "
                                   "through the address of a function needs")) >= 0);
        SLANG_CHECK(diagnosticText.indexOf(UnownedStringSlice("internal error")) < 0);
    }

    // A `[DllExport]` function is exported from the image that holds its code, and the builder
    // exports a function from version 4 on; an older one would leave the function out of the
    // exports without a word. The signature of this function needs no calling convention
    // either, so the back end reports the library.
    {
        const char* exportSource = R"(
            [DllExport]
            export int addTwo(int x)
            {
                return x + 2;
            }
            )";

        ComPtr<ISlangSharedLibrary> sharedLibrary;
        ComPtr<slang::IBlob> diagnostics;
        const SlangResult loadResult =
            loadHostCallableViaLLVM(globalSession, exportSource, sharedLibrary, diagnostics);
        SLANG_CHECK(SLANG_FAILED(loadResult));
        SLANG_CHECK(sharedLibrary == nullptr);

        SLANG_CHECK_ABORT(diagnostics != nullptr);
        const UnownedStringSlice diagnosticText(
            (const char*)diagnostics->getBufferPointer(),
            diagnostics->getBufferSize());
        SLANG_CHECK(
            diagnosticText.indexOf(
                UnownedStringSlice("has no function 'createLLVMBuilder_V4', which a "
                                   "[DllExport] function needs")) >= 0);
        SLANG_CHECK(diagnosticText.indexOf(UnownedStringSlice("internal error")) < 0);
    }
}
