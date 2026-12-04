// test-context.h

#ifndef TEST_CONTEXT_H_INCLUDED
#define TEST_CONTEXT_H_INCLUDED

#include "compiler-core/slang-downstream-compiler-util.h"
#include "compiler-core/slang-downstream-compiler.h"
#include "compiler-core/slang-json-rpc-connection.h"
#include "core/slang-dictionary.h"
#include "core/slang-platform.h"
#include "core/slang-render-api-util.h"
#include "core/slang-std-writers.h"
#include "core/slang-string-util.h"
#include "core/slang-test-tool-util.h"
#include "filecheck.h"
#include "options.h"
#include "slang-com-ptr.h"

#include <atomic>
#include <mutex>

typedef uint32_t PassThroughFlags;
struct PassThroughFlag
{
    enum Enum : PassThroughFlags
    {
        Dxc = 1 << int(SLANG_PASS_THROUGH_DXC),
        Fxc = 1 << int(SLANG_PASS_THROUGH_FXC),
        Glslang = 1 << int(SLANG_PASS_THROUGH_GLSLANG),
        VisualStudio = 1 << int(SLANG_PASS_THROUGH_VISUAL_STUDIO),
        GCC = 1 << int(SLANG_PASS_THROUGH_GCC),
        Clang = 1 << int(SLANG_PASS_THROUGH_CLANG),
        Generic_C_CPP = 1 << int(SLANG_PASS_THROUGH_GENERIC_C_CPP),
        NVRTC = 1 << int(SLANG_PASS_THROUGH_NVRTC),
        LLVM = 1 << int(SLANG_PASS_THROUGH_LLVM),
        Metal = 1 << int(SLANG_PASS_THROUGH_METAL),
        Tint = 1 << int(SLANG_PASS_THROUGH_TINT),
    };
};

/// Structure that describes requirements needs to run - such as rendering APIs or
/// back-end availability
struct TestRequirements
{

    TestRequirements& addUsedRenderApi(Slang::RenderApiType type)
    {
        using namespace Slang;
        if (type != RenderApiType::Unknown)
        {
            usedRenderApiFlags |= RenderApiFlags(1) << int(type);
        }
        return *this;
    }
    TestRequirements& addUsedBackEnd(SlangPassThrough type)
    {
        if (type != SLANG_PASS_THROUGH_NONE)
        {
            usedBackendFlags |= PassThroughFlags(1) << int(type);
        }
        return *this;
    }
    TestRequirements& addUsedBackends(PassThroughFlags flags)
    {
        usedBackendFlags |= flags;
        return *this;
    }
    TestRequirements& addUsedRenderApis(Slang::RenderApiFlags flags)
    {
        usedRenderApiFlags |= flags;
        return *this;
    }
    /// True if has this render api as used
    bool isUsed(Slang::RenderApiType apiType) const
    {
        return (apiType != Slang::RenderApiType::Unknown) &&
               ((usedRenderApiFlags & (Slang::RenderApiFlags(1) << int(apiType))) != 0);
    }

    Slang::RenderApiType explicitRenderApi =
        Slang::RenderApiType::Unknown;            ///< The render api explicitly specified
    PassThroughFlags usedBackendFlags = 0;        ///< Used backends
    Slang::RenderApiFlags usedRenderApiFlags = 0; ///< Used render api flags (some might be implied)
};

struct FileTestInfo : public Slang::RefObject
{
};

class TestContext
{
public:
    typedef Slang::TestToolUtil::InnerMainFunc InnerMainFunc;
    typedef void (*CleanDeviceCacheFunc)();

    /// Get the slang session
    SlangSession* getSession() const { return m_session; }

    SlangResult init(const char* exePath);

    /// Get the inner main function (from shared library)
    InnerMainFunc getInnerMainFunc(const Slang::String& dirPath, const Slang::String& name);
    /// Set the function for the shared library
    void setInnerMainFunc(const Slang::String& name, InnerMainFunc func);

    /// Get the device cache cleanup function (from shared library)
    CleanDeviceCacheFunc getCleanDeviceCacheFunc(const Slang::String& name);

    void setTestRequirements(TestRequirements* req);

    TestRequirements* getTestRequirements() const;

    /// If true tests aren't being run just the information on testing is being accumulated
    bool isCollectingRequirements() const { return getTestRequirements() != nullptr; }
    /// If set, then tests are executed
    bool isExecuting() const { return getTestRequirements() == nullptr; }

    /// True if a render API filter is enabled
    bool isRenderApiFilterEnabled() const
    {
        return options.enabledApis != Slang::RenderApiFlag::AllOf && options.enabledApis != 0;
    }

    /// True if a test with the requiredFlags can in principal run (it may not be possible if the
    /// API is not available though).
    ///
    /// A test that needs no render API (requiredFlags is 0) is a compile test. It cannot run with
    /// `-compile-test false`, unless the caller passes
    /// `isNeededByGpuTests`. The caller does so for a test line that a GPU job needs although the
    /// line uses no API: a COMPILE line that prepares the input of a test that uses an API, or a
    /// line that uses a tool that only a machine with a GPU has.
    bool canRunTestWithRenderApiFlags(
        Slang::RenderApiFlags requiredFlags,
        bool isNeededByGpuTests = false);

    /// True if a unit test that uses the render APIs in `usedApis` can in principal run.
    ///
    /// A unit test can use several APIs one after another, so it can run when at least one of them
    /// is enabled, and it skips the others by itself. A unit test that uses no API is a compile
    /// test, so it cannot run with `-compile-test false`.
    bool canRunUnitTestUsingRenderApis(Slang::RenderApiFlags usedApis);

    /// How many requests this thread's test server has been asked to serve, counting the one
    /// about to be sent. Reset whenever the connection is (re)created, so it is the age of the
    /// CURRENT server process rather than a running total for the thread.
    ///
    /// Reported when a server dies, because it is the cheapest discriminator we have between
    /// the two explanations for a death: a server that consistently dies around the same
    /// ordinal is accumulating something across requests, while ordinals scattered uniformly
    /// point outward at the machine. Neither is visible from the request that happened to be
    /// in flight.
    int advanceRPCRequestOrdinal();

    /// Given a spawn type, return the final spawn type.
    /// In particular we want 'Default' spawn type to vary by the environment (for example running
    /// on test server on CI)
    SpawnType getFinalSpawnType(SpawnType spawnType);

    SpawnType getFinalSpawnType();

    /// Get compiler set
    Slang::DownstreamCompilerSet* getCompilerSet();
    Slang::IDownstreamCompiler* getDefaultCompiler(SlangSourceLanguage sourceLanguage);

    Slang::JSONRPCConnection* getOrCreateJSONRPCConnection();
    void destroyRPCConnection();

    /// Ctor
    TestContext();
    /// Dtor
    ~TestContext();

    Options options;
    TestCategorySet categorySet;

    /// If set then tests are not run, but their requirements are set

    PassThroughFlags availableBackendFlags = 0;
    Slang::RenderApiFlags availableRenderApiFlags = 0;
    bool isAvailableRenderApiFlagsValid = false;

    Slang::RefPtr<Slang::DownstreamCompilerSet> compilerSet;

    Slang::String exeDirectoryPath;
    Slang::String dllDirectoryPath;
    Slang::String exePath;

    /// Timeout time for communication over connection, in milliseconds.
    /// NOTE! If the timeout is hit, the connection will be destroyed, and then recreated.
    /// To test it, compile the core module, if it takes too much time, the core module will be
    /// repeatedly compiled and each time fail.
    /// NOTE! This timeout may be altered in the ctor for a specific target, the initializatoin
    /// value is just the default.
    ///
    /// TODO(JS): We could split the core module compilation from other actions, and have timeout
    /// specific for that. To do this we could have a 'compileCoreModule' RPC method.
    ///
    /// Current default is 120 seconds. Windows debug builds default to 300 seconds, and ARM debug
    /// builds default to 600 seconds. SLANG_TEST_RPC_TIMEOUT_MS can override the default with a
    /// value in the range 1..86400000 milliseconds.
    Slang::Int connectionTimeOutInMs = 120 * 1000;

    void setThreadIndex(int index);
    void setMaxTestRunnerThreadCount(int count);

    void setTestReporter(TestReporter* reporter);
    TestReporter* getTestReporter();
    SlangResult createLanguageServerJSONRPCConnection(Slang::RefPtr<Slang::JSONRPCConnection>& out);

    /// Identifies the operation whose synchronization policy lockContext selects.
    enum class LockUse
    {
        Shared,
        Requirements,
        LanguageServer,
        Executable,
        Launch,
        Count,
    };

    /// Locks the mutex selected for this operation until the returned lock is destroyed.
    /// By default, all uses share the context mutex except Launch, which returns an empty lock.
    /// With SLANG_TEST_CONTEXT_LOCKS=narrow, Shared uses the context mutex, LanguageServer and
    /// Launch each use a separate mutex, and Requirements and Executable return empty locks.
    /// An empty lock provides no synchronization; requirement data must remain worker-local,
    /// and executable tests must use createTestToolProcess to serialize process creation.
    /// Only Launch may be acquired while holding another use, and it must be released first.
    /// Do not nest other uses: they share a non-recursive mutex in the default mode.
    [[nodiscard]] std::unique_lock<std::mutex> lockContext(LockUse use);
    bool usesNarrowContextLocks() const { return m_narrowContextLocks; }
    SlangResult createTestToolProcess(
        const Slang::CommandLine& command,
        Slang::Process::Flags flags,
        Slang::RefPtr<Slang::Process>& out);

    Slang::RefPtr<Slang::JSONRPCConnection> m_languageServerConnection;

    bool isRetry = false;
    std::mutex mutexFailedTests;
    Slang::List<Slang::RefPtr<FileTestInfo>> failedFileTests;
    Slang::List<Slang::String> failedUnitTests;

    /// Set when too many consecutive failures indicate a systemic issue (e.g., GPU driver crash).
    /// Checked by the parallel test loop to stop scheduling new tests.
    std::atomic<bool> stopSchedulingTests{false};

    /// Track consecutive failures per-thread to detect catastrophic GPU failure.
    /// Returns true if the abort threshold was reached.
    bool reportTestFailure();

    /// Reset consecutive failure counter (called on test pass).
    void reportTestPass();

    Slang::IFileCheck* getFileCheck() { return m_fileCheck; };

    /// Invoke after it has been determined that the LLVM render target is enabled
    SlangResult locateLLVMFileCheck();

protected:
    SlangResult _createJSONRPCConnection(Slang::RefPtr<Slang::JSONRPCConnection>& out);


    struct SharedLibraryTool
    {
        Slang::ComPtr<ISlangSharedLibrary> m_sharedLibrary;
        InnerMainFunc m_func;
        CleanDeviceCacheFunc m_cleanDeviceCacheFunc;
    };

    /// Counts acquired locks and their cumulative acquisition wait time in nanoseconds.
    /// Empty locks are excluded. Values are accumulated only when profiling is enabled.
    struct ContextLockTiming
    {
        std::atomic<int64_t> count{0};
        std::atomic<int64_t> waitNs{0};
    };

    std::mutex m_contextMutex;
    std::mutex m_languageServerMutex;
    std::mutex m_processLaunchMutex;
    ContextLockTiming m_contextLockTimings[int(LockUse::Count)];
    bool m_narrowContextLocks = false;
    bool m_profileContextLocks = false;

    Slang::List<Slang::RefPtr<Slang::JSONRPCConnection>> m_jsonRpcConnections;
    /// Parallel to m_jsonRpcConnections: requests served by each thread's CURRENT server.
    /// Indexed by thread, so it needs no lock for the same reason the connections do not.
    Slang::List<int> m_rpcRequestOrdinals;
    Slang::List<TestReporter*> m_reporters;
    Slang::List<TestRequirements*> m_testRequirements;

    Slang::ComPtr<SlangSession> m_session;

    Slang::Dictionary<Slang::String, SharedLibraryTool> m_sharedLibTools;

    Slang::ComPtr<ISlangSharedLibrary> m_fileCheckLibrary;
    Slang::ComPtr<Slang::IFileCheck> m_fileCheck;
};

#endif // TEST_CONTEXT_H_INCLUDED
