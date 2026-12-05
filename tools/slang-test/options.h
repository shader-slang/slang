// options.h

#ifndef OPTIONS_H_INCLUDED
#define OPTIONS_H_INCLUDED

#include "core/slang-dictionary.h"
#include "core/slang-render-api-util.h"
#include "test-reporter.h"

// Returns true when the directive `command`, followed in the test file by `cursor`, carries the
// removed category syntax (shader-slang/slang#14864): a `(<category list>)` after TEST or
// DIAGNOSTIC_TEST, or a TEST_CATEGORY directive. slang-test fails the gather of such a file, so
// the line cannot parse to nothing and silently disappear from a run. The recognized directives
// are TEST, DIAGNOSTIC_TEST (both also through their DISABLE_TEST spelling, whose `DISABLE_`
// prefix the gather strips first) and TEST_CATEGORY. Parked comment spellings such as
// TEST_DISABLED are not directives and stay inert. `cursor` points just past the directive name
// in the file buffer and is read only for the TEST and DIAGNOSTIC_TEST spellings.
bool isRemovedTestCategoryDirective(const Slang::UnownedStringSlice& command, char const* cursor);

// Limits `enabledApis` to the APIs this machine has (`availableApis`, from the API probe), while
// `synthesizedTestApis` keeps the APIs the user enabled with `-api` (all of them when no `-api`
// was given) even when this machine lacks them: the target expansion makes their tests, and the
// run loop reports those as ignored instead of silently dropping them (shader-slang/slang#14864).
// `userEnabledApis` is the user's `-api` selection before the availability filter.
void applyApiAvailability(
    Options* options,
    Slang::RenderApiFlags userEnabledApis,
    Slang::RenderApiFlags availableApis);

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
    // cannot run on a target writes `targets=all-<name>`. The set keeps the APIs the user enabled
    // with `-api` (or all of them), but not the APIs that are merely available: a target test of an
    // unavailable API is created and then reported as ignored, so the run shows why it did not run
    // (see `_canIgnore`), instead of silently dropping it.
    Slang::RenderApiFlags synthesizedTestApis = Slang::RenderApiFlag::AllOf;

    // If true, print detailed adapter information
    bool showAdapterInfo = false;

    // Maximum number of test servers to run.
    int serverCount = 1;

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
