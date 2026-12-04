// options.h

#ifndef OPTIONS_H_INCLUDED
#define OPTIONS_H_INCLUDED

#include "core/slang-dictionary.h"
#include "core/slang-render-api-util.h"
#include "core/slang-smart-pointer.h"
#include "test-reporter.h"

// A category that a test can be tagged with
struct TestCategory : public Slang::RefObject
{
    // The name of the category, from the user perspective
    Slang::String name;

    // The logical "super-category" of this category
    TestCategory* parent;
};

// The number of test servers that slang-test uses when the user does not pass `-server-count`.
//
// We pick the number of logical CPU cores, so that each test server can keep one core busy.
// A cloud virtual machine can report many more cores than it can actually use, so we cap
// the result at 32. When the core count is unknown, we use 4. For example, an unknown
// core count gives 4, 2 cores give 2, 8 cores give 8, and 128 cores give 32.
int getDefaultServerCount();

struct TestCategorySet
{
public:
    /// Find a category with the specified name. Returns nullptr if not found
    TestCategory* find(Slang::String const& name);
    /// Adds a category with the specified name, and parent. Returns the category object.
    /// Parent can be nullptr
    TestCategory* add(Slang::String const& name, TestCategory* parent);
    /// Finds a category by name, else reports and writes an error
    TestCategory* findOrError(Slang::String const& name);

    Slang::RefPtr<TestCategory> defaultCategory; ///< The default category

protected:
    Slang::Dictionary<Slang::String, Slang::RefPtr<TestCategory>> m_categoryMap;
};

enum class SpawnType
{
    Default,          ///< Default - typically uses shared library, on CI may use TestServer
    UseExe,           ///< Tests using executable (for example slangc)
    UseSharedLibrary, ///< Runs testing in process (a crash tan take down the
    UseTestServer,    ///< Use the test server to isolate testing
    UseFullyIsolatedTestServer, ///< Uses a test server for each test (slow!)
};

enum class VerbosityLevel
{
    Failure, ///< Only show failures and errors
    Info,    ///< Show test discovery and results (default)
    Verbose, ///< Show detailed output including command lines
};

struct Options
{
    char const* appName = "slang-test";

    // Directory to use when looking for binaries to run. If empty it's not set.
    Slang::String binDir;

    // Root directory to use when looking for test cases
    Slang::String testDir;

    // only run test cases with names have one of these prefixes.
    Slang::List<Slang::String> testPrefixes;

    // skip test cases with names that have one of these prefixes.
    Slang::List<Slang::String> excludePrefixes;

    // verbosity level for output
    VerbosityLevel verbosity = VerbosityLevel::Info;

    // When true results from ignored tests are not shown
    bool hideIgnored = false;

    // When false the compile tests, which are the tests that use no render API, do not run. Such
    // a test line (for example a SIMPLE line) compiles code and checks the output. The compile
    // tests that GPU tests need still run (see TestContext::canRunTestWithRenderApiFlags).
    bool compileTest = true;

    // Use verbose paths
    bool verbosePaths = false;

    // force generation of baselines for HLSL tests
    bool generateHLSLBaselines = false;

    // Skip generation of reference images for render tests, assume they already exist
    bool skipReferenceImageGeneration = false;

    // Whether to skip the step of creating test devices to check if an API is actually available.
    bool skipApiDetection = false;

    // Dump expected/actual output on failures, for debugging.
    // This is especially intended for use in continuous
    // integration builds.
    bool dumpOutputOnFailure = false;

    // When true it will run with debug layer (e.g. vulkan validation layer)
    bool enableDebugLayers = false;

    // Set the default spawn type to use
    // Having tests isolated, slows down testing considerably, so using UseSharedLibrary is the most
    // desirable default usually.
    SpawnType defaultSpawnType = SpawnType::Default;

    // kind of output to generate
    TestOutputMode outputMode = TestOutputMode::Default;

    // Only run tests that match one of the given categories
    Slang::Dictionary<TestCategory*, TestCategory*> includeCategories;

    // Exclude test that match one these categories
    Slang::Dictionary<TestCategory*, TestCategory*> excludeCategories;

    // By default we can test against all apis. If is set to anything other than AllOf only tests
    // that *require* the API will be run.
    Slang::RenderApiFlags enabledApis = Slang::RenderApiFlag::AllOf;

    // The subCommand to execute. Will be empty if there is no subCommand
    Slang::String subCommand;

    // Arguments to the sub command. Note that if there is a subCommand the first parameter is
    // always the subCommand itself.
    Slang::List<Slang::String> subCommandArgs;

    // The APIs for which `slang-test` runs the lines of COMPARE_COMPUTE, COMPARE_COMPUTE_EX and
    // COMPARE_RENDER_COMPUTE, and for which it adds tests of the other commands that do not name an
    // API. The default is all APIs. A line chooses its own targets with `targets=`, and a test that
    // cannot run on a target writes `targets=all-<name>`.
    Slang::RenderApiFlags synthesizedTestApis = Slang::RenderApiFlag::AllOf;

    // If true, print detailed adapter information
    bool showAdapterInfo = false;

    // Maximum number of test servers to run. The default depends on the core count of the machine.
    // See `chooseDefaultServerCount`.
    int serverCount = getDefaultServerCount();

    // The slangc optimization-level argument injected for tests that do not specify their own
    // optimization level. It can be set from "-O0" through "-O3" and defaults to "-O0".
    Slang::String defaultOptimizationLevel = "-O0";

    bool emitSPIRVDirectly = true;

    // Whether to enable RHI device caching in render-test (default: true in slang-test)
    bool cacheRhiDevice = true;

    Slang::HashSet<Slang::String> capabilities;
    Slang::HashSet<Slang::String> expectedFailureList;

    // Per-file info for loaded test list files: (fileName, count) pairs, in order added.
    struct TestListFileInfo
    {
        Slang::String fileName;
        int count;
    };
    Slang::List<TestListFileInfo> expectedFailureFiles;

    // The entries of the `-skip-list` and `-exclude-list` files
    Slang::List<Slang::String> skipList;
    Slang::List<TestListFileInfo> skipListFiles;

    // The entries of the `-include-list` files. Options::parse adds them to testPrefixes.
    Slang::List<Slang::String> includeList;
    Slang::List<TestListFileInfo> includeListFiles;

    /// Parse the args, report any errors into stdError, and write the results into optionsOut
    static SlangResult parse(
        int argc,
        char** argv,
        TestCategorySet* categorySet,
        Slang::WriterHelper stdOut,
        Slang::WriterHelper stdError,
        Options* optionsOut);

    /// Display help message
    static void showHelp(Slang::WriterHelper stdOut);

    /// Whether to shuffle tests
    bool shuffleTests = false;

    /// Seed for shuffling deterministically
    uint32_t shuffleSeed = 1;

    /// Whether to run tests in the order specified by test prefixes
    bool explicitTestOrder = false;

    /// Whether to run the tests that need a GPU device in the order of their device key (see
    /// `-order-by-device`). With `-shuffle-tests` or `-explicit-test-order`, the tests of one
    /// device key keep the order of the files.
    bool orderByDevice = true;

    /// Whether to list tests without running them
    bool dryRun = false;

    /// Whether to disable automatic retries of failed tests
    bool disableRetries = false;

    /// Only run API detection and print results, then exit
    bool apiDetectionOnly = false;

    /// Synthesize compile-only tests for all available backends from GPU-requiring tests.
    /// This exercises backend code generation paths (emit HLSL, GLSL, SPIRV, etc.)
    /// without needing a GPU, improving code coverage of emit/codegen code.
    bool synthesizeCompileTargets = false;

    /// When true, only run synthesized compile-target tests (skip original tests).
    /// Implies -synthesize-compile-targets.
    bool onlySynthesized = false;
};

#endif // OPTIONS_H_INCLUDED
