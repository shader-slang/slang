// unit-test-global-variable-shutdown.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test-llvm-dll-import.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// A global variable holds its references until it is assigned. The generated code never
// releases them by itself, neither when the process ends nor when a library is unloaded, so a
// library that needs the objects of its global variables destroyed exports a function that
// assigns the variables, and its host calls the function before it unloads the library. The
// tests below check that this function destroys the objects, for a library that the test loads
// and for a library that a program imports.

namespace
{

// What the deinitializers of the library write, in the memory of the host: the id of each
// destroyed object in the order of destruction.
struct HostLog
{
    int32_t count;
    int32_t ids[16];
};

// The library whose global variables hold objects. `sumIds` uses every variable, so the image
// has all of them, and `shutdown` assigns every one of them.
const char* kLibrarySource = R"(
    struct HostLog
    {
        int count;
        int ids[16];
    }

    // The host owns the log, so the variable holds no reference.
    static HostLog* gHostLog = nullptr;

    class Tracker
    {
        int id;
        __init(int i) { id = i; }
        __deinit
        {
            // A failed check unloads the library before the host has passed its log.
            if (gHostLog == nullptr)
                return;
            let index = gHostLog.count;
            gHostLog.ids[index] = id;
            gHostLog.count = index + 1;
        }
    }

    static Optional<Tracker> gFirst = new Tracker(1);
    static Optional<Tracker> gSecond = new Tracker(2);

    struct Pair
    {
        Optional<Tracker> tracker;
        int tag;
    }

    struct Registry
    {
        static Optional<Tracker> sShared = new Tracker(6);
    }

    static Pair gPair = Pair(new Tracker(3), 30);
    static Optional<Tracker> gArray[2] = { new Tracker(4), new Tracker(5) };
    // A second reference to the object of `gFirst`.
    static Optional<Tracker> gAlias = gFirst;

    // The bytes of a string are an object without a deinitializer.
    String makeText()
    {
        return "text of a global variable";
    }
    static String gText = makeText();

    [DllExport]
    void setHostLog(HostLog* log)
    {
        gHostLog = log;
    }

    [DllExport]
    int sumIds()
    {
        return gFirst.value.id + gSecond.value.id + gPair.tracker.value.id + gPair.tag +
               gArray[0].value.id + gArray[1].value.id + Registry.sShared.value.id +
               (gAlias.value.id == 1 ? 0 : 100) + gText.length;
    }

    // Destroys the objects that the global variables refer to, in the order that the library
    // chooses. The object of `gFirst` lives until `gAlias` gives up its reference as well.
    [DllExport]
    void shutdown()
    {
        gSecond = none;
        gFirst = none;
        gPair = Pair(none, 0);
        gArray[0] = none;
        gArray[1] = none;
        gAlias = none;
        Registry.sShared = none;
        gText = "";
    }
    )";

// A library that tells how many objects `slang-rt` counts as alive, which are the objects of
// the code that the LLVM back end emits.
const char* kLiveObjectCountSource = R"(
    __extern_cpp int64_t _slang_rt_get_live_object_count();

    [DllExport]
    int64_t liveObjectCount()
    {
        return _slang_rt_get_live_object_count();
    }
    )";

// A library that a program imports, and the program. The library prints every line of the
// test, so that the lines have one order: the two images can have C libraries of their own,
// each with its own buffer for the output.
const char* kImportedLibrarySource = R"(
    class Loud
    {
        int id;
        __init(int i) { id = i; }
        __deinit { printf("deinit %d\n", id); }
    }

    // No function assigns `gKept`, so nothing destroys its object.
    static Loud gKept = new Loud(1);
    static Optional<Loud> gFirst = new Loud(2);
    static Optional<Loud> gSecond = new Loud(3);

    [DllExport]
    void libraryUseGlobals()
    {
        printf("ids: %d %d %d\n", gKept.id, gFirst.value.id, gSecond.value.id);
    }

    [DllExport]
    void libraryShutdown()
    {
        printf("shutdown\n");
        gSecond = none;
        gFirst = none;
        printf("end of the program\n");
    }
    )";

const char* kImportingProgramSource = R"(
    [DllImport(LIBRARY, "libraryUseGlobals")]
    void libraryUseGlobals();

    [DllImport(LIBRARY, "libraryShutdown")]
    void libraryShutdown();

    export __extern_cpp int main()
    {
        libraryUseGlobals();
        libraryShutdown();
        return 0;
    }
    )";

// What the library prints: `libraryShutdown` destroys the two objects in its order, and the
// end of the process does not destroy the object of `gKept`.
const char* kImportedLibraryExpectedOutput = "ids: 1 2 3\n"
                                             "shutdown\n"
                                             "deinit 3\n"
                                             "deinit 2\n"
                                             "end of the program\n";

// Compiles `source` for `format` with the C++ or the LLVM back end and loads the result.
// Returns null after reporting the diagnostics if that fails.
ComPtr<ISlangSharedLibrary> loadLibrary(
    slang::IGlobalSession* globalSession,
    SlangCompileTarget format,
    SlangEmitCPUMethod emitMethod,
    const char* moduleName,
    const char* source)
{
    slang::TargetDesc targetDesc = {};
    targetDesc.format = format;
    // The C++ back end marks the `[DllExport]` functions of a library as exports only when it
    // generates the whole program.
    if (emitMethod == SLANG_EMIT_CPU_VIA_CPP)
        targetDesc.flags = SLANG_TARGET_FLAG_GENERATE_WHOLE_PROGRAM;

    slang::CompilerOptionEntry emitOption = {};
    emitOption.name = slang::CompilerOptionName::EmitCPUMethod;
    emitOption.value.kind = slang::CompilerOptionValueKind::Int;
    emitOption.value.intValue0 = int(emitMethod);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = &emitOption;
    sessionDesc.compilerOptionEntryCount = 1;

    ComPtr<slang::ISession> session;
    if (SLANG_FAILED(globalSession->createSession(sessionDesc, session.writeRef())))
        return nullptr;

    ComPtr<slang::IBlob> diagnostics;
    auto reportDiagnostics = [&]()
    {
        if (diagnostics)
        {
            getTestReporter()->message(
                TestMessageType::TestFailure,
                (const char*)diagnostics->getBufferPointer());
        }
    };

    String fileName = String(moduleName) + ".slang";
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        moduleName,
        fileName.getBuffer(),
        source,
        diagnostics.writeRef()));
    if (!module)
    {
        reportDiagnostics();
        return nullptr;
    }

    ComPtr<slang::IComponentType> linked;
    if (SLANG_FAILED(module->link(linked.writeRef(), diagnostics.writeRef())))
    {
        reportDiagnostics();
        return nullptr;
    }

    ComPtr<slang::IComponentType2> linked2;
    if (SLANG_FAILED(linked->queryInterface(SLANG_IID_PPV_ARGS(linked2.writeRef()))))
        return nullptr;

    ComPtr<ISlangSharedLibrary> library;
    if (SLANG_FAILED(linked2->getTargetHostCallable(0, library.writeRef(), diagnostics.writeRef())))
    {
        reportDiagnostics();
        return nullptr;
    }
    return library;
}

// Loads the library for `format` with the back end `emitMethod`, calls its `shutdown`, and
// checks that the call destroyed the objects of its global variables and that the unload
// afterwards runs no deinitializer.
void checkGlobalVariableShutdown(
    slang::IGlobalSession* globalSession,
    SlangCompileTarget format,
    SlangEmitCPUMethod emitMethod)
{
    // The code of the LLVM back end counts its objects in `slang-rt`, so the count tells that
    // `shutdown` left no object behind, also one without a deinitializer such as the bytes of
    // a string. The C++ back end counts the objects of an image in the image.
    typedef int64_t (*LiveObjectCountFunc)();
    ComPtr<ISlangSharedLibrary> liveObjectCountLibrary;
    LiveObjectCountFunc liveObjectCount = nullptr;
    if (emitMethod == SLANG_EMIT_CPU_VIA_LLVM)
    {
        liveObjectCountLibrary = loadLibrary(
            globalSession,
            SLANG_HOST_HOST_CALLABLE,
            emitMethod,
            "globalVariableShutdownLiveObjectCount",
            kLiveObjectCountSource);
        SLANG_CHECK_ABORT(liveObjectCountLibrary != nullptr);
        liveObjectCount =
            (LiveObjectCountFunc)liveObjectCountLibrary->findFuncByName("liveObjectCount");
        SLANG_CHECK_ABORT(liveObjectCount != nullptr);
    }
    const int64_t liveObjectCountBeforeLoad = liveObjectCount ? liveObjectCount() : 0;

    // The ids in the order in which `shutdown` gives up the last reference to each object.
    const int32_t expectedIds[] = {2, 3, 4, 5, 1, 6};
    const int32_t expectedCount = int32_t(SLANG_COUNT_OF(expectedIds));

    HostLog log = {};
    {
        ComPtr<ISlangSharedLibrary> library = loadLibrary(
            globalSession,
            format,
            emitMethod,
            "globalVariableShutdown",
            kLibrarySource);
        SLANG_CHECK_ABORT(library != nullptr);

        typedef void (*SetHostLogFunc)(HostLog*);
        typedef int (*SumIdsFunc)();
        typedef void (*ShutdownFunc)();
        auto setHostLog = (SetHostLogFunc)library->findFuncByName("setHostLog");
        auto sumIds = (SumIdsFunc)library->findFuncByName("sumIds");
        auto shutdown = (ShutdownFunc)library->findFuncByName("shutdown");
        SLANG_CHECK_ABORT(setHostLog != nullptr);
        SLANG_CHECK_ABORT(sumIds != nullptr);
        SLANG_CHECK_ABORT(shutdown != nullptr);

        setHostLog(&log);

        // The ids of the six objects, the tag of `gPair`, and the 25 bytes of `gText`.
        SLANG_CHECK(sumIds() == 21 + 30 + 25);
        SLANG_CHECK(log.count == 0);
        if (liveObjectCount)
            SLANG_CHECK(liveObjectCount() > liveObjectCountBeforeLoad);

        shutdown();

        SLANG_CHECK(log.count == expectedCount);
        for (int32_t i = 0; i < expectedCount && i < log.count; i++)
            SLANG_CHECK(log.ids[i] == expectedIds[i]);
        if (liveObjectCount)
            SLANG_CHECK(liveObjectCount() == liveObjectCountBeforeLoad);
    }

    // The library is unloaded: the session, the module and the program that held it are gone.
    // The unload ran no deinitializer.
    SLANG_CHECK(log.count == expectedCount);
}

} // namespace

// The LLVM back end loads host-callable code with its JIT.
SLANG_UNIT_TEST(globalVariableShutdownLLVMHostCallable, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableShutdown(globalSession, SLANG_HOST_HOST_CALLABLE, SLANG_EMIT_CPU_VIA_LLVM);
}

// The LLVM back end links a shared library with the C++ compiler of the host.
SLANG_UNIT_TEST(globalVariableShutdownLLVMSharedLibrary, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)) ||
        SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableShutdown(globalSession, SLANG_HOST_SHARED_LIBRARY, SLANG_EMIT_CPU_VIA_LLVM);
}

// The C++ back end builds a shared library with the C++ compiler of the host.
SLANG_UNIT_TEST(globalVariableShutdownCppSharedLibrary, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableShutdown(globalSession, SLANG_HOST_SHARED_LIBRARY, SLANG_EMIT_CPU_VIA_CPP);
}

// The C++ back end builds host-callable code as a shared library as well.
SLANG_UNIT_TEST(globalVariableShutdownCppHostCallable, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableShutdown(globalSession, SLANG_HOST_HOST_CALLABLE, SLANG_EMIT_CPU_VIA_CPP);
}

// A program imports the library, calls the function that destroys the objects of the library,
// and ends with the library loaded. The two tests build the library with one back end and the
// program with the other one, and have no shared library that the program loads.

SLANG_UNIT_TEST(globalVariableShutdownLLVMImportedLibrary, NoRenderApi)
{
    LLVMDllImportTest::testProgramAndLibrary(
        unitTestContext,
        "global-variable-shutdown-llvm-library",
        LLVMDllImportTest::ImageFromLLVM::Library,
        kImportedLibrarySource,
        kImportingProgramSource,
        String(),
        kImportedLibraryExpectedOutput);
}

SLANG_UNIT_TEST(globalVariableShutdownCppImportedLibrary, NoRenderApi)
{
    LLVMDllImportTest::testProgramAndLibrary(
        unitTestContext,
        "global-variable-shutdown-cpp-library",
        LLVMDllImportTest::ImageFromLLVM::Program,
        kImportedLibrarySource,
        kImportingProgramSource,
        String(),
        kImportedLibraryExpectedOutput);
}
