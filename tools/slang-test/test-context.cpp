// test-context.cpp
#include "test-context.h"

#include "compiler-core/slang-language-server-protocol.h"
#include "core/slang-io.h"
#include "core/slang-shared-library.h"
#include "core/slang-string-util.h"
#include "core/slang-test-tool-util.h"
#include "test-wall-clock.h"

#include <stdio.h>
#include <stdlib.h>

using namespace Slang;

thread_local int slangTestThreadIndex = 0;

// Number of consecutive failures across all threads before aborting.
// When GPU driver crashes, all threads fail simultaneously so this triggers quickly.
static constexpr int kConsecutiveFailureAbortThreshold = 32;
static std::atomic<int> s_consecutiveFailures{0};
static constexpr Int kMaxRPCConnectionTimeoutInMs = 24 * 60 * 60 * 1000;

TestContext::TestContext()
{
    /// If we are testing on arm, debug, we may want to increase the connection timeout.
#if (SLANG_PROCESSOR_ARM || SLANG_PROCESSOR_ARM_64) && defined(_DEBUG)
    // 10 mins(!). This seems to be the order of time needed for timeout on a CI ARM test system on
    // debug
    connectionTimeOutInMs = 1000 * 60 * 10;
#elif SLANG_WINDOWS_FAMILY && defined(_DEBUG)
    // Windows debug CI can spend more than two minutes in individual test-server requests.
    connectionTimeOutInMs = 1000 * 60 * 5;
#endif

    StringBuilder rpcTimeoutEnvValue;
    if (SLANG_SUCCEEDED(PlatformUtil::getEnvironmentVariable(
            UnownedStringSlice::fromLiteral("SLANG_TEST_RPC_TIMEOUT_MS"),
            rpcTimeoutEnvValue)))
    {
        Int64 rpcTimeoutInMs = 0;
        if (SLANG_SUCCEEDED(
                StringUtil::parseInt64(rpcTimeoutEnvValue.getUnownedSlice(), rpcTimeoutInMs)) &&
            rpcTimeoutInMs > 0 && rpcTimeoutInMs <= kMaxRPCConnectionTimeoutInMs)
        {
            connectionTimeOutInMs = Int(rpcTimeoutInMs);
        }
        else
        {
            String maxTimeoutInMs = String(kMaxRPCConnectionTimeoutInMs);
            StdWriters::getError().print(
                "warning: ignoring invalid SLANG_TEST_RPC_TIMEOUT_MS value '%s' "
                "(expected 1..%s milliseconds)\n",
                rpcTimeoutEnvValue.getBuffer(),
                maxTimeoutInMs.getBuffer());
        }
    }
}

void TestContext::setThreadIndex(int index)
{
    slangTestThreadIndex = index;
}

void TestContext::setMaxTestRunnerThreadCount(int count)
{
    m_jsonRpcConnections.setCount(count);
    m_rpcRequestOrdinals.setCount(count);
    for (auto& ordinal : m_rpcRequestOrdinals)
    {
        ordinal = 0;
    }
    m_testRequirements.setCount(count);
    for (auto& requirements : m_testRequirements)
    {
        requirements = nullptr;
    }
    m_reporters.setCount(count);
    for (auto& reporter : m_reporters)
    {
        reporter = nullptr;
    }
}

void TestContext::setTestRequirements(TestRequirements* req)
{
    m_testRequirements[slangTestThreadIndex] = req;
}

TestRequirements* TestContext::getTestRequirements() const
{
    return m_testRequirements[slangTestThreadIndex];
}

void TestContext::setTestReporter(TestReporter* reporter)
{
    m_reporters[slangTestThreadIndex] = reporter;
}

TestReporter* TestContext::getTestReporter()
{
    return m_reporters[slangTestThreadIndex];
}

SlangResult TestContext::locateLLVMFileCheck()
{
    DefaultSharedLibraryLoader* loader = DefaultSharedLibraryLoader::getSingleton();

    SLANG_RETURN_ON_FAIL(loader->loadSharedLibrary("slang-llvm", m_fileCheckLibrary.writeRef()));

    if (!m_fileCheckLibrary)
    {
        return SLANG_FAIL;
    }

    using CreateFileCheckFunc = SlangResult (*)(const SlangUUID&, void**);
    auto fn = reinterpret_cast<CreateFileCheckFunc>(
        m_fileCheckLibrary->findFuncByName("createLLVMFileCheck_V1"));
    if (!fn)
    {
        return SLANG_FAIL;
    }
    return fn(SLANG_IID_PPV_ARGS(m_fileCheck.writeRef()));
}

Result TestContext::init(const char* inExePath)
{
    SlangGlobalSessionDesc desc = {};
    desc.enableGLSL = true;
    SLANG_RETURN_ON_FAIL(slang::createGlobalSession(&desc, m_session.writeRef()));
    exePath = inExePath;
    SLANG_RETURN_ON_FAIL(TestToolUtil::getExeDirectoryPath(inExePath, exeDirectoryPath));
    SLANG_RETURN_ON_FAIL(TestToolUtil::getDllDirectoryPath(inExePath, dllDirectoryPath));

    return SLANG_OK;
}

TestContext::~TestContext()
{
    if (m_languageServerConnection)
    {
        m_languageServerConnection->sendCall(
            LanguageServerProtocol::ExitParams::methodName,
            JSONValue::makeInt(0));
    }

    if (isTestWallClockDiagnosticEnabled())
    {
        TestIOProfile::printAndReset(Process::getId(), 0, "runner-main", 0);
        TestWallClock::Stage shutdown("server-shutdown");
        m_jsonRpcConnections.clearAndDeallocate();
        shutdown.finish();
        TestIOProfile::printAndReset(Process::getId(), 0, "server-shutdown", 0);
    }
}

TestContext::InnerMainFunc TestContext::getInnerMainFunc(const String& dirPath, const String& name)
{
    {
        SharedLibraryTool* tool = m_sharedLibTools.tryGetValue(name);
        if (tool)
        {
            return tool->m_func;
        }
    }

    StringBuilder sharedLibToolBuilder;
    sharedLibToolBuilder.append(name);
    sharedLibToolBuilder.append("-tool");

    StringBuilder path;
    SharedLibrary::appendPlatformFileName(sharedLibToolBuilder.getUnownedSlice(), path);

    DefaultSharedLibraryLoader* loader = DefaultSharedLibraryLoader::getSingleton();

    SharedLibraryTool tool = {};

    if (SLANG_SUCCEEDED(
            loader->loadPlatformSharedLibrary(path.begin(), tool.m_sharedLibrary.writeRef())))
    {
        tool.m_func = (InnerMainFunc)tool.m_sharedLibrary->findFuncByName("innerMain");
        tool.m_cleanDeviceCacheFunc =
            (CleanDeviceCacheFunc)tool.m_sharedLibrary->findFuncByName("cleanDeviceCache");
    }

    m_sharedLibTools.add(name, tool);
    return tool.m_func;
}

void TestContext::setInnerMainFunc(const String& name, InnerMainFunc func)
{
    SharedLibraryTool* tool = m_sharedLibTools.tryGetValue(name);
    if (tool)
    {
        tool->m_sharedLibrary.setNull();
        tool->m_func = func;
    }
    else
    {
        SharedLibraryTool tool = {};
        tool.m_func = func;
        m_sharedLibTools.add(name, tool);
    }
}

TestContext::CleanDeviceCacheFunc TestContext::getCleanDeviceCacheFunc(const String& name)
{
    SharedLibraryTool* tool = m_sharedLibTools.tryGetValue(name);
    if (tool)
    {
        return tool->m_cleanDeviceCacheFunc;
    }

    return nullptr;
}

DownstreamCompilerSet* TestContext::getCompilerSet()
{
    auto lock = TestWallClock::lockContext(mutex);
    if (!compilerSet)
    {
        compilerSet = new DownstreamCompilerSet;

        DownstreamCompilerLocatorFunc locators[int(SLANG_PASS_THROUGH_COUNT_OF)] = {nullptr};

        DownstreamCompilerUtil::setDefaultLocators(locators);
        for (Index i = 0; i < Index(SLANG_PASS_THROUGH_COUNT_OF); ++i)
        {
            auto locator = locators[i];
            if (locator)
            {
                locator(String(), DefaultSharedLibraryLoader::getSingleton(), compilerSet);
            }
        }

        DownstreamCompilerUtil::updateDefaults(compilerSet);
    }
    return compilerSet;
}

SlangResult TestContext::_createJSONRPCConnection(RefPtr<JSONRPCConnection>& out)
{
    TestWallClock::Scope startup(TestWallClock::Work::ServerStartup);
    RefPtr<Process> process;

    {
        CommandLine cmdLine;
        cmdLine.setExecutableLocation(ExecutableLocation(exeDirectoryPath, "test-server"));
        cmdLine.addArg("-parent-pid");
        cmdLine.addArg(String(Process::getId()));

#if defined(_WIN32)
        // Hidden integration-test hook. stdout is the JSON-RPC channel, so the test-server parent
        // monitor test uses a named event instead of emitting a sentinel line.
        StringBuilder parentMonitorReadyEventName;
        if (SLANG_SUCCEEDED(PlatformUtil::getEnvironmentVariable(
                UnownedStringSlice::fromLiteral("SLANG_TEST_PARENT_MONITOR_READY_EVENT"),
                parentMonitorReadyEventName)))
        {
            cmdLine.addArg("-parent-monitor-ready-event");
            cmdLine.addArg(parentMonitorReadyEventName.produceString());
        }
#endif

        SLANG_RETURN_ON_FAIL(Process::create(
            cmdLine,
            Process::Flag::AttachDebugger | Process::Flag::DisableStdErrRedirection,
            process));
    }

    Stream* writeStream = process->getStream(StdStreamType::In);
    RefPtr<BufferedReadStream> readStream(
        new BufferedReadStream(process->getStream(StdStreamType::Out)));
    RefPtr<BufferedReadStream> readErrStream(
        new BufferedReadStream(process->getStream(StdStreamType::ErrorOut)));

    RefPtr<HTTPPacketConnection> connection = new HTTPPacketConnection(readStream, writeStream);
    RefPtr<JSONRPCConnection> rpcConnection = new JSONRPCConnection;

    SLANG_RETURN_ON_FAIL(
        rpcConnection->init(connection, JSONRPCConnection::CallStyle::Default, process));

    out = rpcConnection;

    return SLANG_OK;
}

SlangResult TestContext::createLanguageServerJSONRPCConnection(RefPtr<JSONRPCConnection>& out)
{
    RefPtr<Process> process;

    {
        CommandLine cmdLine;
        cmdLine.setExecutableLocation(ExecutableLocation(exeDirectoryPath, "slangd"));
        cmdLine.addArg("-periodic-diagnostic-update");
        cmdLine.addArg("false");
        // The RPC diagnostics write to stderr. Inherit the runner's stderr so a full
        // diagnostics pipe cannot block the server while the runner waits for a reply.
        SLANG_RETURN_ON_FAIL(Process::create(
            cmdLine,
            Process::Flag::AttachDebugger | Process::Flag::DisableStdErrRedirection,
            process));
    }

    Stream* writeStream = process->getStream(StdStreamType::In);
    RefPtr<BufferedReadStream> readStream(
        new BufferedReadStream(process->getStream(StdStreamType::Out)));

    RefPtr<HTTPPacketConnection> connection = new HTTPPacketConnection(readStream, writeStream);
    RefPtr<JSONRPCConnection> rpcConnection = new JSONRPCConnection;

    SLANG_RETURN_ON_FAIL(
        rpcConnection->init(connection, JSONRPCConnection::CallStyle::Object, process));

    out = rpcConnection;

    return SLANG_OK;
}

void TestContext::destroyRPCConnection()
{
    if (m_jsonRpcConnections[slangTestThreadIndex])
    {
        m_jsonRpcConnections[slangTestThreadIndex]->disconnect();
        m_jsonRpcConnections[slangTestThreadIndex].setNull();
    }
    // The next server starts at zero: the ordinal measures the age of one server process,
    // not of the thread.
    m_rpcRequestOrdinals[slangTestThreadIndex] = 0;
}

int TestContext::advanceRPCRequestOrdinal()
{
    return ++m_rpcRequestOrdinals[slangTestThreadIndex];
}

Slang::JSONRPCConnection* TestContext::getOrCreateJSONRPCConnection()
{
    if (!m_jsonRpcConnections[slangTestThreadIndex])
    {
        if (SLANG_FAILED(_createJSONRPCConnection(m_jsonRpcConnections[slangTestThreadIndex])))
        {
            return nullptr;
        }
        // Paired with the reset in destroyRPCConnection so the invariant holds however the
        // slot became empty, not only on the path that empties it today.
        m_rpcRequestOrdinals[slangTestThreadIndex] = 0;
    }

    return m_jsonRpcConnections[slangTestThreadIndex];
}


Slang::IDownstreamCompiler* TestContext::getDefaultCompiler(SlangSourceLanguage sourceLanguage)
{
    DownstreamCompilerSet* set = getCompilerSet();
    return set ? set->getDefaultCompiler(sourceLanguage) : nullptr;
}

bool TestContext::canRunTestWithRenderApiFlags(
    Slang::RenderApiFlags requiredFlags,
    bool isNeededByGpuTests)
{
    // A compile test does not run with `-compile-test false`, unless GPU tests need it.
    if (requiredFlags == 0 && !options.compileTest && !isNeededByGpuTests)
    {
        return false;
    }
    // Are the required rendering APIs enabled from the -api command line switch
    return (requiredFlags & options.enabledApis) == requiredFlags;
}

bool TestContext::canRunUnitTestUsingRenderApis(Slang::RenderApiFlags usedApis)
{
    if (usedApis == 0)
    {
        return options.compileTest;
    }
    return (usedApis & options.enabledApis) != 0;
}

SpawnType TestContext::getFinalSpawnType(SpawnType spawnType)
{
    if (spawnType == SpawnType::Default)
    {
        if (options.outputMode == TestOutputMode::Default)
        {
            return SpawnType::UseSharedLibrary;
        }
        else
        {
            return SpawnType::UseTestServer;
        }
    }

    // Just return whatever spawnType was passed in
    return spawnType;
}

SpawnType TestContext::getFinalSpawnType()
{
    return getFinalSpawnType(options.defaultSpawnType);
}

bool TestContext::reportTestFailure()
{
    int count = s_consecutiveFailures.fetch_add(1) + 1;
    if (count >= kConsecutiveFailureAbortThreshold)
    {
        stopSchedulingTests.store(true);
        return true;
    }
    return false;
}

void TestContext::reportTestPass()
{
    s_consecutiveFailures.store(0);
}
