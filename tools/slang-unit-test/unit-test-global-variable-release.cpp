// unit-test-global-variable-release.cpp

#include "slang-com-ptr.h"
#include "slang-rt/slang-rt-c-library.h"
#include "slang.h"
#include "unit-test-llvm-dll-import.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// A global variable holds its references until it is assigned, and a program does not release
// them when it ends. An image that is unloaded while its process keeps running releases them:
// the objects would otherwise stay behind for the rest of the process, with deinitializers whose
// code is gone. The tests below load code, unload it, and check which deinitializers ran, and
// they run a program that ends with a library loaded, and check that none ran.

namespace
{

// What the deinitializers of the library write, in the memory of the host: the id of each
// destroyed object in the order of destruction, and whether `gOptional` still referred to an
// object when that deinitializer ran.
struct HostLog
{
    int32_t count;
    int32_t ids[16];
    int32_t optionalHadValue[16];
};

// The library whose global variables hold objects. `sumIds` uses every variable, so the image
// has all of them.
const char* kLibrarySource = R"(
    struct HostLog
    {
        int count;
        int ids[16];
        int optionalHadValue[16];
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
            gHostLog.optionalHadValue[index] = gOptional.hasValue ? 1 : 0;
            gHostLog.count = index + 1;
        }
    }

    Tracker makeAfter(Tracker previous)
    {
        return new Tracker(previous.id + 1);
    }

    // The initializer of each of these variables reads the variable that is declared after it,
    // so the image initializes them in the reverse of the order of their declarations.
    static Tracker gThird = makeAfter(gSecond);
    static Tracker gSecond = makeAfter(gFirst);
    static Tracker gFirst = new Tracker(1);

    struct Pair
    {
        Tracker tracker;
        int tag;
    }

    struct Registry
    {
        static Tracker sShared = new Tracker(9);
    }

    static Pair gPair = Pair(new Tracker(4), 40);
    static Tracker gArray[2] = { new Tracker(5), new Tracker(6) };
    static Optional<Tracker> gOptional = new Tracker(7);
    static Optional<Tracker> gEmpty = none;
    // A second reference to the object of `gFirst`, which is destroyed once.
    static Tracker gAlias = gFirst;

    // The bytes of a string are an object without a deinitializer.
    String makeText()
    {
        return "text of a global variable";
    }
    static String gText = makeText();

    int getLocalStaticId()
    {
        static Tracker sLocal = new Tracker(8);
        return sLocal.id;
    }

    export __extern_cpp void setHostLog(HostLog* log)
    {
        gHostLog = log;
    }

    export __extern_cpp int sumIds()
    {
        return gFirst.id + gSecond.id + gThird.id + gPair.tracker.id + gArray[0].id +
               gArray[1].id + gOptional.value.id + getLocalStaticId() + Registry.sShared.id +
               (gEmpty.hasValue ? 100 : 0) + (gAlias.id == 1 ? 0 : 100) + gText.length;
    }
    )";

// A library whose only variable that holds a reference has no initializer, so the image has
// no code to run when it is loaded, and the variable gets its object from a call.
const char* kLateAssignmentSource = R"(
    static int* gDestroyedCount = nullptr;

    class Counted
    {
        __deinit
        {
            *gDestroyedCount = *gDestroyedCount + 1;
        }
    }

    static Optional<Counted> gLate;

    export __extern_cpp void createLate(int* destroyedCount)
    {
        gDestroyedCount = destroyedCount;
        gLate = new Counted();
    }
    )";

// A library that tells how many objects `slang-rt` counts as alive, which are the objects of
// the code that the LLVM back end emits.
const char* kLiveObjectCountSource = R"(
    __extern_cpp int64_t _slang_rt_get_live_object_count();

    export __extern_cpp int64_t liveObjectCount()
    {
        return _slang_rt_get_live_object_count();
    }
    )";

// A library that a program loads and never unloads, and the program. The library prints every
// line of the test, so that the lines have one order: the two images can have C libraries of
// their own, each with its own buffer for the output.
const char* kProcessEndLibrarySource = R"(
    class Loud
    {
        int id;
        __init(int i) { id = i; }
        __deinit { printf("deinit %d\n", id); }
    }

    static Loud gKept = new Loud(1);
    static Optional<Loud> gCleared = new Loud(2);

    [DllExport]
    export void libraryUseGlobals()
    {
        printf("ids: %d %d\n", gKept.id, gCleared.value.id);
        // The assignment destroys the object, which shows that the test sees what a
        // deinitializer prints.
        gCleared = none;
        printf("end of the program\n");
    }
    )";

const char* kProcessEndProgramSource = R"(
    [DllImport(LIBRARY, "libraryUseGlobals")]
    void libraryUseGlobals();

    export __extern_cpp int main()
    {
        libraryUseGlobals();
        return 0;
    }
    )";

// What the library prints when the end of the process does not destroy the object of `gKept`.
const char* kProcessEndExpectedOutput = "ids: 1 2\n"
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
    // The C++ back end exports the `export` functions of a whole program only.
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

// Returns how many entries of `log` hold `id`.
int countEntries(const HostLog& log, int32_t id)
{
    int count = 0;
    for (int32_t i = 0; i < log.count; i++)
        count += log.ids[i] == id;
    return count;
}

// Returns the position of the first entry of `log` that holds `id`, or -1.
int32_t findEntry(const HostLog& log, int32_t id)
{
    for (int32_t i = 0; i < log.count; i++)
    {
        if (log.ids[i] == id)
            return i;
    }
    return -1;
}

// Loads the library for `format` with the back end `emitMethod`, uses it, unloads it, and
// checks that the unload destroyed the objects of its global variables.
void checkGlobalVariableRelease(
    slang::IGlobalSession* globalSession,
    SlangCompileTarget format,
    SlangEmitCPUMethod emitMethod)
{
    // The code of the LLVM back end counts its objects in `slang-rt`, which outlives the
    // library, so the count tells that the unload left no object behind, also one without a
    // deinitializer such as the bytes of a string. The C++ back end counts the objects of an
    // image in the image, so nothing can ask for its count after the unload.
    typedef int64_t (*LiveObjectCountFunc)();
    ComPtr<ISlangSharedLibrary> liveObjectCountLibrary;
    LiveObjectCountFunc liveObjectCount = nullptr;
    if (emitMethod == SLANG_EMIT_CPU_VIA_LLVM)
    {
        liveObjectCountLibrary = loadLibrary(
            globalSession,
            SLANG_HOST_HOST_CALLABLE,
            emitMethod,
            "globalVariableReleaseLiveObjectCount",
            kLiveObjectCountSource);
        SLANG_CHECK_ABORT(liveObjectCountLibrary != nullptr);
        liveObjectCount =
            (LiveObjectCountFunc)liveObjectCountLibrary->findFuncByName("liveObjectCount");
        SLANG_CHECK_ABORT(liveObjectCount != nullptr);
    }
    const int64_t liveObjectCountBeforeLoad = liveObjectCount ? liveObjectCount() : 0;

    HostLog log = {};
    {
        ComPtr<ISlangSharedLibrary> library =
            loadLibrary(globalSession, format, emitMethod, "globalVariableRelease", kLibrarySource);
        SLANG_CHECK_ABORT(library != nullptr);

        typedef void (*SetHostLogFunc)(HostLog*);
        typedef int (*SumIdsFunc)();
        auto setHostLog = (SetHostLogFunc)library->findFuncByName("setHostLog");
        auto sumIds = (SumIdsFunc)library->findFuncByName("sumIds");
        SLANG_CHECK_ABORT(setHostLog != nullptr);
        SLANG_CHECK_ABORT(sumIds != nullptr);

        setHostLog(&log);

        // The ids of the nine objects, and the 25 bytes of `gText`.
        SLANG_CHECK(sumIds() == 45 + 25);
        SLANG_CHECK(log.count == 0);
        if (liveObjectCount)
            SLANG_CHECK(liveObjectCount() > liveObjectCountBeforeLoad);
    }

    // The library is unloaded: the session, the module and the program that held it are gone.
    // Each of the nine objects was destroyed once.
    SLANG_CHECK(log.count == 9);
    for (int32_t id = 1; id <= 9; id++)
        SLANG_CHECK(countEntries(log, id) == 1);

    // The variables are released in the reverse of the order of their initialization, which is
    // the order of the declarations of these three.
    const int32_t thirdIndex = findEntry(log, 3);
    const int32_t secondIndex = findEntry(log, 2);
    const int32_t firstIndex = findEntry(log, 1);
    SLANG_CHECK(thirdIndex >= 0 && thirdIndex < secondIndex && secondIndex < firstIndex);

    // A variable is null before the object that it referred to is destroyed, so the
    // deinitializer of the object of `gOptional` found the variable empty.
    const int32_t optionalIndex = findEntry(log, 7);
    SLANG_CHECK(optionalIndex >= 0 && log.optionalHadValue[optionalIndex] == 0);

    if (liveObjectCount)
        SLANG_CHECK(liveObjectCount() == liveObjectCountBeforeLoad);

    // An image without initializers releases the object that a call stored into its variable
    // all the same.
    int32_t destroyedCount = 0;
    {
        ComPtr<ISlangSharedLibrary> library = loadLibrary(
            globalSession,
            format,
            emitMethod,
            "globalVariableReleaseLateAssignment",
            kLateAssignmentSource);
        SLANG_CHECK_ABORT(library != nullptr);

        typedef void (*CreateLateFunc)(int32_t*);
        auto createLate = (CreateLateFunc)library->findFuncByName("createLate");
        SLANG_CHECK_ABORT(createLate != nullptr);

        createLate(&destroyedCount);
        SLANG_CHECK(destroyedCount == 0);
    }
    SLANG_CHECK(destroyedCount == 1);
    if (liveObjectCount)
        SLANG_CHECK(liveObjectCount() == liveObjectCountBeforeLoad);
}

} // namespace

// The LLVM back end loads host-callable code with its JIT. The library object that the
// compiler returns unloads the code when its last reference is released, on every platform.
SLANG_UNIT_TEST(globalVariableReleaseLLVMHostCallable, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableRelease(globalSession, SLANG_HOST_HOST_CALLABLE, SLANG_EMIT_CPU_VIA_LLVM);
}

// A shared library is told that it is unloaded by the loader of Windows. The loaders of Linux
// and macOS run the same functions of a library when it is unloaded and when the process ends,
// so a library does not release its global variables there, and the three tests below do not
// run.

// The LLVM back end links a shared library whose entry point the loader calls, where it links
// an image without the C library of the system (`SLANG_RT_HAS_C_LIBRARY`).
SLANG_UNIT_TEST(globalVariableReleaseLLVMSharedLibrary, NoRenderApi)
{
#if SLANG_RT_HAS_C_LIBRARY
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)) ||
        SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        // The image is linked by the C++ compiler of the host.
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableRelease(globalSession, SLANG_HOST_SHARED_LIBRARY, SLANG_EMIT_CPU_VIA_LLVM);
#else
    SLANG_UNUSED(unitTestContext);
    SLANG_IGNORE_TEST;
#endif
}

// The C++ back end builds a shared library whose `DllMain` the loader calls.
SLANG_UNIT_TEST(globalVariableReleaseCppSharedLibrary, NoRenderApi)
{
#if SLANG_WINDOWS_FAMILY
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableRelease(globalSession, SLANG_HOST_SHARED_LIBRARY, SLANG_EMIT_CPU_VIA_CPP);
#else
    SLANG_UNUSED(unitTestContext);
    SLANG_IGNORE_TEST;
#endif
}

// The C++ back end builds host-callable code as a shared library as well, which the library
// object that the compiler returns unloads when its last reference is released.
SLANG_UNIT_TEST(globalVariableReleaseCppHostCallable, NoRenderApi)
{
#if SLANG_WINDOWS_FAMILY
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    checkGlobalVariableRelease(globalSession, SLANG_HOST_HOST_CALLABLE, SLANG_EMIT_CPU_VIA_CPP);
#else
    SLANG_UNUSED(unitTestContext);
    SLANG_IGNORE_TEST;
#endif
}

// A library that a program loaded and did not unload is still loaded when the process ends, and
// it releases nothing then, on every platform. The loader of Windows calls a library for the
// end of the process as it does for an unload, with a reserved pointer that is not null.

// The LLVM back end builds the library, whose entry point the loader calls.
SLANG_UNIT_TEST(globalVariableKeptAtProcessEndLLVMSharedLibrary, NoRenderApi)
{
    LLVMDllImportTest::testProgramAndLibrary(
        unitTestContext,
        "global-variable-kept-llvm-library",
        LLVMDllImportTest::ImageFromLLVM::Library,
        kProcessEndLibrarySource,
        kProcessEndProgramSource,
        kProcessEndExpectedOutput);
}

// The C++ back end builds the library, whose `DllMain` the loader calls.
SLANG_UNIT_TEST(globalVariableKeptAtProcessEndCppSharedLibrary, NoRenderApi)
{
    LLVMDllImportTest::testProgramAndLibrary(
        unitTestContext,
        "global-variable-kept-cpp-library",
        LLVMDllImportTest::ImageFromLLVM::Program,
        kProcessEndLibrarySource,
        kProcessEndProgramSource,
        kProcessEndExpectedOutput);
}
