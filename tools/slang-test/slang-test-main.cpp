// slang-test-main.cpp

#include "compiler-core/slang-artifact-desc-util.h"
#include "compiler-core/slang-artifact-helper.h"
#include "core/slang-byte-encode-util.h"
#include "core/slang-castable.h"
#include "core/slang-char-util.h"
#include "core/slang-hex-dump-util.h"
#include "core/slang-io.h"
#include "core/slang-memory-arena.h"
#include "core/slang-process-util.h"
#include "core/slang-render-api-util.h"
#include "core/slang-shared-library.h"
#include "core/slang-std-writers.h"
#include "core/slang-string-escape-util.h"
#include "core/slang-string-util.h"
#include "core/slang-test-tool-util.h"
#include "core/slang-token-reader.h"
#include "core/slang-type-text-util.h"
#include "slang-com-helper.h"
#include "unit-test/slang-unit-test.h"
#undef SLANG_UNIT_TEST

#include "compiler-core/slang-artifact-associated-impl.h"
#include "compiler-core/slang-downstream-compiler.h"
#include "compiler-core/slang-language-server-protocol.h"
#include "compiler-core/slang-nvrtc-compiler.h"
#include "debugger-test.h"
#include "diagnostic-annotation-util.h"
#include "directory-util.h"
#include "options.h"
#include "parse-diagnostic-util.h"
#include "render-test/slang-support.h"
#include "slang-test-optimization-options.h"
#include "slangc-tool.h"
#include "slangi-tool.h"
#include "test-context.h"
#include "test-keyword-util.h"
#include "test-output-path-util.h"
#include "test-reporter.h"
#include "test-target-util.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <math.h>
#include <random>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define SLANG_PRELUDE_NAMESPACE CPPPrelude
#include "slang-cpp-types.h"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <thread>

#if SLANG_UNIX_FAMILY
#include <signal.h>
#endif

#if defined(_WIN32)
#include <slang-rhi/agility-sdk.h>
SLANG_RHI_EXPORT_AGILITY_SDK
#endif

using namespace Slang;

// Constants for slang-test specific options
static const char* kPreserveEmbeddedSourceOption = "-preserve-embedded-source";
static const char* kValidateWithDownstreamCompilerOption = "-validate-with-downstream-compiler";
static const char* kSkipSPIRVValidationOption = "-skip-spirv-validation";
/// The test option that keeps `runSimpleTest` from adding the option above to a test by default.
static const char* kNoDownstreamValidationTestOption = "no-downstream-validation";

// Options for a particular test
struct TestOptions
{
    // Small helper to help consistently interrogating for filecheck usage
    bool getFileCheckPrefix(String& prefix) const
    {
        return commandOptions.tryGetValue("filecheck", prefix);
    }
    bool getFileCheckBufferPrefix(String& prefix) const
    {
        return commandOptions.tryGetValue("filecheck-buffer", prefix);
    }
    bool getDiagTestPrefix(String& prefix) const
    {
        return commandOptions.tryGetValue("diag", prefix);
    }
    bool isHGVMInterpreterTest() const { return commandOptions.containsKey("hgvm"); }
    bool isNonExhaustiveDiagTest() const { return commandOptions.containsKey("non-exhaustive"); }

    /// Return false when the test line has the option `cache-device=false`.
    ///
    /// A test can grow the memory that a device holds, and the device keeps that memory until it
    /// is destroyed. For example, `tests/bugs/stk-chk.slang` puts 16 KB arrays on the stack of
    /// each thread, and the Vulkan driver then holds about 4 GB of memory for the device. A
    /// cached device stays alive for the next tests in the same test-server, so such a test opts
    /// out of the cache and gets a device that is destroyed when the test ends.
    bool allowsDeviceCache() const
    {
        String value;
        return !commandOptions.tryGetValue("cache-device", value) || value != "false";
    }

    /// Returns the name that the option `id=` gives to this test, or an empty string. A test of
    /// the same file can wait for this test with `wait=`. See TestIdState.
    String getId() const
    {
        String id;
        commandOptions.tryGetValue("id", id);
        return id;
    }

    /// Returns the names in the option `wait=`, which separates them with '+'. The test starts
    /// after the tests that have these names have finished.
    List<String> getWaitIds() const
    {
        List<String> ids;
        String value;
        if (commandOptions.tryGetValue("wait", value))
        {
            List<UnownedStringSlice> names;
            StringUtil::split(value.getUnownedSlice(), '+', names);
            for (const auto& name : names)
                ids.add(String(name.trim()));
        }
        return ids;
    }

    String command;
    List<String> args;

    Dictionary<String, String> commandOptions;

    bool isEnabled = true;
    // True for a test that the synthesis of other APIs, or the synthesis of compile-only tests,
    // made from another test line. The test of one target of a line with `targets=` is not one of
    // them: it has `target`.
    bool isSynthesized = false;

    // For the test of one target of a line with `targets=`, the index of that line in the test list
    // of the file. The test reads the expected file of the line, for example
    // `foo.slang.1.expected.txt` for the line at index 1. It is -1 for any other test.
    Index sourceIndex = -1;

    // The target (a `TestTargetFlag`, for example `Vk`) that this test runs for. It is one bit for
    // the test of one target of a line with `targets=`, and 0 for any other test.
    TestTargetFlags target = 0;
};

struct FileTestInfoImpl : public FileTestInfo
{
    String testName;
    String filePath;
    String outputStem;
    TestOptions options;
};

struct TestDetails
{
    TestDetails() {}
    explicit TestDetails(const TestOptions& inOptions)
        : options(inOptions)
    {
    }

    TestOptions options;           ///< The options for the test
    TestRequirements requirements; ///< The requirements for the test to work
};

// Information on tests to run for a particular file
struct FileTestList
{
    List<TestDetails> tests;
};


struct TestInput
{
    // Path to the input file for the test
    String filePath;

    // Prefix for the path that test output should write to
    // (usually the same as `filePath`, but will differ when
    // we run multiple tests out of the same file)
    String outputStem;

    // Arguments for the test (usually to be interpreted
    // as command line args)
    TestOptions const* testOptions;

    // Determines how the test will be spawned
    SpawnType spawnType;
};

typedef TestResult (*TestCallback)(TestContext* context, TestInput& input);

// Globals

// Pre declare
static void _addRenderTestOptions(
    const Options& options,
    CommandLine& ioCmdLine,
    bool allowCacheRHI);

/* !!!!!!!!!!!!!!!!!!!!!!!!!!!!! Functions !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! */

// Tries to read in order
// - The file specific to this test:      input.outputStem + suffix
// - The general file for a set of tests: input.fileName + suffix;
//
// The test of one target of a line reads the expected file of the line, for example
// `foo.slang.1.expected.txt` for the line at index 1. It does not read the file of its position in
// the test list. That position is not an index that the author wrote, and it can be the index of
// another line. For example, in a file with a `COMPARE_COMPUTE` line at index 0 and a
// `CROSS_COMPILE` line at index 1, the test of a target of the line 0 is at position 2, and it must
// not read `foo.slang.2.expected`, which belongs to the line at index 2.
static SlangResult _readTestFile(const TestInput& input, const String& suffix, String& out)
{
    StringBuilder buf;
    if (input.testOptions && input.testOptions->sourceIndex >= 0)
    {
        buf << input.filePath;
        if (input.testOptions->sourceIndex != 0)
            buf << "." << input.testOptions->sourceIndex;
    }
    else
    {
        buf << input.outputStem;
    }
    buf << suffix;
    if (auto r = Slang::File::readAllText(buf, out); SLANG_SUCCEEDED(r))
    {
        return r;
    }

    buf.clear();
    buf << input.filePath << suffix;
    return Slang::File::readAllText(buf, out);
}


bool match(char const** ioCursor, char const* expected)
{
    char const* cursor = *ioCursor;
    while (*expected && *cursor == *expected)
    {
        cursor++;
        expected++;
    }
    if (*expected != 0)
        return false;

    *ioCursor = cursor;
    return true;
}

void skipHorizontalSpace(char const** ioCursor)
{
    char const* cursor = *ioCursor;
    for (;;)
    {
        switch (*cursor)
        {
        case ' ':
        case '\t':
            cursor++;
            continue;

        default:
            break;
        }

        break;
    }
    *ioCursor = cursor;
}

void skipToEndOfLine(char const** ioCursor)
{
    char const* cursor = *ioCursor;
    for (;;)
    {
        int c = *cursor;
        switch (c)
        {
        default:
            cursor++;
            continue;

        case '\r':
        case '\n':
            {
                cursor++;
                int d = *cursor;
                if ((c ^ d) == ('\r' ^ '\n'))
                {
                    cursor++;
                }
            }
            [[fallthrough]];
        case 0:
            *ioCursor = cursor;
            return;
        }
    }
}

String getString(char const* textBegin, char const* textEnd)
{
    StringBuilder sb;
    sb.append(textBegin, textEnd - textBegin);
    return sb.produceString();
}

String collectRestOfLine(char const** ioCursor)
{
    char const* cursor = *ioCursor;

    char const* textBegin = cursor;
    skipToEndOfLine(&cursor);
    char const* textEnd = cursor;

    *ioCursor = cursor;
    return getString(textBegin, textEnd);
}

static bool _isEndOfLineOrParens(char c)
{
    switch (c)
    {
    case '\n':
    case '\r':
    case 0:
    case ')':
        {
            return true;
        }
    default:
        return false;
    }
}

static SlangResult _parseCommandArguments(char const** ioCursor, TestOptions& out)
{
    char const* cursor = *ioCursor;

    // If don't have ( we don't have any additional options
    if (*cursor == '(')
    {
        cursor++;
        const char* const start = cursor;

        // Find the end
        for (; !_isEndOfLineOrParens(*cursor); ++cursor)
            ;
        if (*cursor != ')')
        {
            *ioCursor = cursor;
            return SLANG_FAIL;
        }
        cursor++;

        List<UnownedStringSlice> options;
        StringUtil::split(UnownedStringSlice(start, cursor - 1), ',', options);

        for (auto& option : options)
        {
            auto i = option.indexOf('=');
            if (i == -1)
            {
                out.commandOptions.add(option.trim(), "");
            }
            else
            {
                out.commandOptions.add(option.head(i).trim(), option.tail(i + 1).trim());
            }
        }
    }

    *ioCursor = cursor;
    return SLANG_OK;
}

static SlangResult _parseArg(const char** ioCursor, UnownedStringSlice& outArg)
{
    const char* cursor = *ioCursor;
    const char* const argBegin = cursor;

    // Let's try to read one option
    for (;;)
    {
        switch (*cursor)
        {
        default:
            {
                ++cursor;
                break;
            }
        case '"':
            {
                // If we have quotes let's just parse them as is and make output
                auto escapeHandler = StringEscapeUtil::getHandler(StringEscapeUtil::Style::Space);
                SLANG_RETURN_ON_FAIL(escapeHandler->lexQuoted(cursor, &cursor));
                break;
            }
        case 0:
        case '\r':
        case '\n':
        case ' ':
        case '\t':
            {
                char const* argEnd = cursor;
                SLANG_ASSERT(argBegin != argEnd);

                outArg = UnownedStringSlice(argBegin, argEnd);
                *ioCursor = cursor;
                return SLANG_OK;
            }
        }
    }
}

static SlangResult _gatherTestOptions(char const** ioCursor, TestOptions& outOptions)
{
    char const* cursor = *ioCursor;

    if (*cursor != ':')
    {
        return SLANG_FAIL;
    }
    cursor++;

    // Next scan for a sub-command name
    char const* commandStart = cursor;
    for (;;)
    {
        switch (*cursor)
        {
        default:
            cursor++;
            continue;

        case '(':
        case ':':
            break;

        case 0:
        case '\r':
        case '\n':
            return SLANG_FAIL;
        }

        break;
    }
    char const* commandEnd = cursor;

    outOptions.command = getString(commandStart, commandEnd);

    // Allow parameterizing the test command separately from the arguments, this
    // is because the arguments are often passed to the compiler verbatim, and
    // it's messy to have the test runner rifling through and picking things
    // out
    // Format is: (foo=bar, baz = 2)
    SLANG_RETURN_ON_FAIL(_parseCommandArguments(&cursor, outOptions));

    if (*cursor == ':')
        cursor++;
    else
    {
        return SLANG_FAIL;
    }

    // Now scan for arguments. For now we just assume that
    // any whitespace separation indicates a new argument
    for (;;)
    {
        skipHorizontalSpace(&cursor);

        // End of line? then no more options.
        switch (*cursor)
        {
        case 0:
        case '\r':
        case '\n':
            skipToEndOfLine(&cursor);

            *ioCursor = cursor;
            return SLANG_OK;

        default:
            break;
        }

        // Let's try to read one option
        UnownedStringSlice arg;
        SLANG_RETURN_ON_FAIL(_parseArg(&cursor, arg));

        outOptions.args.add(arg);
    }
}


static RenderApiFlags _getRequiredRenderApisByCommand(const UnownedStringSlice& name);

static SlangResult _extractCommand(const char** ioCursor, UnownedStringSlice& outCommand)
{
    const char* cursor = *ioCursor;
    const char* const start = cursor;

    while (true)
    {
        const char c = *cursor;

        if (CharUtil::isAlpha(c) || c == '_')
        {
            cursor++;
            continue;
        }

        if (c == ':' || c == '(' || c == 0 || c == '\n' || c == '\r')
        {
            *ioCursor = cursor;
            outCommand = UnownedStringSlice(start, cursor);
            return SLANG_OK;
        }

        return SLANG_FAIL;
    }
}

static void applyMacroSubstitution(String filePath, TestDetails& details)
{
    for (auto& arg : details.options.args)
    {
        arg = StringUtil::replaceAll(
            arg.getUnownedSlice(),
            toSlice("$dirname"),
            Path::getParentDirectory(filePath).getUnownedSlice());
    }
}

// Normalizes and validates the output-path arguments of a parsed test directive, reporting any
// rejection (an absolute `-o` / `-separate-debug-info-output` path) as a run error against
// `filePath` so the test fails rather than silently running with an unportable path.
static SlangResult _normalizeTestOutputPaths(
    const String& filePath,
    List<String>& args,
    TestContext* context)
{
    String error;
    const SlangResult res = normalizeTestOutputPathsForTestFile(filePath, args, error);
    if (SLANG_FAILED(res))
    {
        // Every path that reaches directive parsing installs a reporter first, so a missing one is
        // a programming error rather than a case to handle.
        SLANG_ASSERT(context && context->getTestReporter());
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "Invalid test directive in file '%s': %s",
            filePath.getBuffer(),
            error.getBuffer());
    }
    return res;
}

static RenderApiType _getRenderApiFromArgs(const List<String>& args);

// Returns the first target that runs on the render API of the arguments, for example `vk` for `-vk`
// and `metal` for `-mtl`. It returns null if the arguments have no render API. The function only
// tells the author which option replaces the argument. The target of a test is
// `TestOptions::target`.
static const TestTarget* _findTestTargetOfArgs(const List<String>& args)
{
    const RenderApiType api = _getRenderApiFromArgs(args);
    for (Index i = 0; i < getTestTargetCount(); ++i)
    {
        if (getTestTargetAt(i).api == api)
            return &getTestTargetAt(i);
    }
    return nullptr;
}

// Returns true if an argument of `args` names a language that implies a render API, for example
// `-hlsl-rewrite` (Direct3D 11) or `-wgsl` (WebGPU). The language `slang` does not count, because
// it is the default.
static bool _hasImplicitDeviceLanguageArg(const List<String>& args)
{
    for (const auto& arg : args)
    {
        if (arg.getLength() < 2 || arg[0] != '-')
            continue;

        const UnownedStringSlice name(
            arg.getUnownedSlice().begin() + 1,
            arg.getUnownedSlice().end());
        if (name == "slang")
            continue;
        if (name == "glsl" ||
            RenderApiUtil::findImplicitLanguageRenderApiType(name) != RenderApiType::Unknown)
            return true;
    }
    return false;
}

// Returns the option `targets=` that replaces the arguments of the test line that choose the
// target, for example `targets=vk` for `-vk`, or `targets=glsl` for `-emit-spirv-via-glsl`. The
// arguments are a render API (`-vk`), a language that implies one (`-wgsl`), or the path of the
// compiler to the code of the target (`-emit-spirv-via-glsl`). It returns an empty string if the
// arguments do not choose the target.
static String _getTargetsOptionForArgs(const List<String>& args)
{
    // The path of the compiler is part of the target: `vk` and `glsl` differ in this path, and so
    // do `cpu` and `llvm`.
    static const struct
    {
        const char* argument;
        const char* target;
    } kPathArguments[] = {
        {"-emit-spirv-directly", "vk"},
        {"-emit-spirv-via-glsl", "glsl"},
        {"-emit-cpu-via-cpp", "cpu"},
        {"-emit-cpu-via-llvm", "llvm"},
    };
    for (const auto& path : kPathArguments)
    {
        if (args.contains(path.argument))
            return String("targets=") + path.target;
    }

    if (const TestTarget* target = _findTestTargetOfArgs(args))
    {
        StringBuilder option;
        option << "targets=" << target->label;
        return option.produceString();
    }
    return _hasImplicitDeviceLanguageArg(args) ? String("targets=<name>") : String();
}

// Returns true if the test is a line that runs once for each of its targets: a line of a
// COMPARE_COMPUTE command that does not choose its target with an argument.
//
// Consider this line:
//
//     //TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK): -output-using-type
//
// The author does not choose an API. `slang-test` runs the line for each target (`targets=all`),
// and the line itself does not run. A line with an argument that chooses the target, as in
// `-output-using-type -vk`, has the old format. It is not a line of this kind: `slang-test` runs
// it as one test, like the lines of the other commands, and `_addTestLine` prints a warning. The
// test of one target has the same command, but it has the target in `TestOptions::target`, so it
// is not a line.
static bool _isMultiTargetLine(const TestOptions& options)
{
    return isTargetsOptionSupportedByCommand(options.command.getUnownedSlice()) &&
           options.target == 0 && _getTargetsOptionForArgs(options.args).getLength() == 0;
}

// Adds the test line `testDetails` to `outTestList`, after it checks the line.
//
// The author of a COMPARE_COMPUTE line chooses the targets with the `targets=` option, and
// `slang-test` makes one test for each target. A line that still names a render API in its
// arguments (`-vk`) has the old format. It runs as one test on that API, and the function prints a
// warning that tells the author to write `targets=vk`. A line that has both `targets=` and such an
// argument is an error, because the two choose the target twice.
//
// Returns a failure, after it reports a run error, if the line is wrong. A test line that is wrong
// must fail, because a silent skip would run the test on fewer targets than the author wants.
static SlangResult _addTestLine(
    const String& filePath,
    TestDetails& testDetails,
    FileTestList* outTestList,
    TestContext* context)
{
    auto reportError = [&](const char* message, const String& detail)
    {
        if (context && context->getTestReporter())
        {
            context->getTestReporter()->messageFormat(
                TestMessageType::RunError,
                "Invalid test line in file '%s': %s%s",
                filePath.getBuffer(),
                message,
                detail.getBuffer());
        }
        else
        {
            fprintf(
                stderr,
                "Invalid test line in file '%s': %s%s\n",
                filePath.getBuffer(),
                message,
                detail.getBuffer());
        }
        return SLANG_E_INVALID_ARG;
    };

    String cacheDeviceValue;
    if (testDetails.options.commandOptions.tryGetValue("cache-device", cacheDeviceValue) &&
        cacheDeviceValue != "false")
    {
        return reportError(
            "the only value of the option 'cache-device=' is 'false'. The value is ",
            cacheDeviceValue);
    }

    const bool isMultiTargetLine = _isMultiTargetLine(testDetails.options);

    String targetsValue;
    const bool hasTargetsOption =
        testDetails.options.commandOptions.tryGetValue("targets", targetsValue);

    // A line of the old format chooses its target with an argument. `targets=` would choose it a
    // second time.
    if (isTargetsOptionSupportedByCommand(testDetails.options.command.getUnownedSlice()) &&
        !isMultiTargetLine)
    {
        const String option = _getTargetsOptionForArgs(testDetails.options.args);
        if (option.getLength())
        {
            if (hasTargetsOption)
            {
                return reportError(
                    "the test line has the option 'targets=' and an argument that chooses the "
                    "target. Remove the argument. The value of 'targets=' is ",
                    targetsValue);
            }

            // A line that `DISABLE_TEST` disables does not run, so it needs no warning.
            if (testDetails.options.isEnabled)
            {
                fprintf(
                    stderr,
                    "warning: the test line in file '%s' chooses the target with a render API or "
                    "a SPIR-V path in its arguments. Remove the argument and add the option "
                    "'%s'.\n",
                    filePath.getBuffer(),
                    option.getBuffer());
                fflush(stderr);
            }
            outTestList->tests.add(testDetails);
            return SLANG_OK;
        }
    }

    if (!hasTargetsOption)
    {
        outTestList->tests.add(testDetails);
        return SLANG_OK;
    }

    if (!isMultiTargetLine)
    {
        return reportError(
            "the 'targets=' option is not supported by the command. Use it with COMPARE_COMPUTE, "
            "COMPARE_COMPUTE_EX or COMPARE_RENDER_COMPUTE, not with ",
            testDetails.options.command);
    }

    // A comma ends the value of `targets=`, because it also separates the options. In
    // `(targets=vk,cpu)` the option `cpu` is a bare option, and the test would run on `vk` only.
    for (const auto& [key, value] : testDetails.options.commandOptions)
    {
        if (isTestTargetName(key.getUnownedSlice()))
        {
            return reportError(
                "the list of targets has a comma. Separate the names with '+', for example "
                "targets=vk+cpu. The unexpected option is ",
                key);
        }
    }

    TestTargetFlags targets;
    String error;
    if (SLANG_FAILED(parseTestTargets(targetsValue.getUnownedSlice(), targets, error)))
        return reportError("the 'targets=' option is wrong: ", error);

    outTestList->tests.add(testDetails);
    return SLANG_OK;
}

// Reports a gather-phase message on the reporter, or to stderr when no reporter exists (a
// gather pass without a context). The two sinks disagree about who owns the line ending: the
// stderr form appends it, while the reporter path relies on the reporter adding it for
// error messages. Stating each message once keeps the gather paths of `_gatherTestsForFile`
// short.
static void _reportGatherMessage(
    TestReporter* testReporter,
    TestMessageType type,
    const char* format,
    ...)
{
    va_list args;
    va_start(args, format);
    StringBuilder builder;
    StringUtil::append(format, args, builder);
    va_end(args);

    if (testReporter)
        testReporter->message(type, builder.produceString());
    else
        fprintf(stderr, "%s\n", builder.getBuffer());
}

// Try to read command-line options from the test file itself
static SlangResult _gatherTestsForFile(
    String filePath,
    FileTestList* outTestList,
    TestContext* context = nullptr)
{
    outTestList->tests.clear();

    String fileContents;

    TestReporter* testReporter = nullptr;
    if (context)
        testReporter = context->getTestReporter();

    // Try reading the file with retries on failure to handle intermittent I/O errors
    // (commonly seen on macOS in CI environments)
    SlangResult readResult = SLANG_FAIL;
    for (int retryCount = 0; retryCount < 3 && SLANG_FAILED(readResult); ++retryCount)
    {
        if (retryCount)
        {
            _reportGatherMessage(
                testReporter,
                TestMessageType::Info,
                "Retrying to read test file '%s' (attempt %d)",
                filePath.getBuffer(),
                retryCount + 1);
            std::this_thread::sleep_for(std::chrono::milliseconds(retryCount * 100));
        }
        readResult = Slang::File::readAllText(filePath, fileContents);
    }
    if (SLANG_FAILED(readResult))
    {
        // Log file reading failure with details (thread-safe)
        _reportGatherMessage(
            testReporter,
            TestMessageType::RunError,
            "Failed to read test file '%s' (error: 0x%08X)",
            filePath.getBuffer(),
            (unsigned int)readResult);
        return readResult;
    }

    // Walk through the lines of the file, looking for test commands
    char const* cursor = fileContents.begin();

    bool warnedDeprecatedDiagnosticTest = false;

    while (*cursor)
    {
        // We are at the start of a line of input.

        skipHorizontalSpace(&cursor);

        if (!match(&cursor, "//"))
        {
            skipToEndOfLine(&cursor);
            continue;
        }

        // Skip any extra slashes and spaces to handle malformed directives like ///TEST or // TEST.
        // render-test's `ShaderInputLayoutParser::parse` uses the same prefix rule for
        // `TEST_INPUT:` lines.
        while (*cursor == '/')
        {
            cursor++;
        }
        skipHorizontalSpace(&cursor);

        UnownedStringSlice command;

        if (SLANG_FAILED(_extractCommand(&cursor, command)))
        {
            // Couldn't find a command so skip
            skipToEndOfLine(&cursor);
            continue;
        }

        // Look for a pattern that matches what we want
        if (command == "TEST_IGNORE_FILE")
        {
            outTestList->tests.clear();
            return SLANG_OK;
        }

        const UnownedStringSlice disablePrefix = UnownedStringSlice::fromLiteral("DISABLE_");

        // The keyword as the file spells it, for error messages; `command` below loses the
        // DISABLE_ prefix to the strip.
        const UnownedStringSlice originalCommand = command;

        TestDetails testDetails;

        // Whether the line carried the DISABLE_ prefix, so an error about the line can name
        // the keyword that preserves its state.
        bool hadDisablePrefix = false;

        {
            if (command.startsWith(disablePrefix))
            {
                testDetails.options.isEnabled = false;
                command = command.tail(disablePrefix.getLength());
                hadDisablePrefix = true;
            }
        }

        // TestKeywordUtil::classify owns which tokens count as test keywords, and its unit tests
        // pin the outcomes.
        const auto decision = TestKeywordUtil::classify(command);

        if (decision == TestKeywordUtil::Decision::RunDeprecatedDiagnosticTest &&
            !warnedDeprecatedDiagnosticTest)
        {
            // The line still runs as a TEST. One warning per file is enough to find the lines.
            warnedDeprecatedDiagnosticTest = true;
            fprintf(
                stderr,
                "warning: the DIAGNOSTIC_TEST keyword is deprecated, and slang-test handles it as "
                "TEST for now. Use %s in file '%s': the diag= option does the diagnostic work. "
                "A later change makes this an error: "
                "https://github.com/shader-slang/slang/issues/14970\n",
                TestKeywordUtil::getDiagnosticTestReplacement(hadDisablePrefix),
                filePath.getBuffer());
        }

        if (decision == TestKeywordUtil::Decision::RunTest ||
            decision == TestKeywordUtil::Decision::RunDeprecatedDiagnosticTest)
        {
            SlangResult testRes = _gatherTestOptions(&cursor, testDetails.options);
            if (SLANG_FAILED(testRes))
            {
                _reportGatherMessage(
                    testReporter,
                    TestMessageType::RunError,
                    "Failed to parse TEST directive in file '%s' (error: 0x%08X)",
                    filePath.getBuffer(),
                    (unsigned int)testRes);
                return testRes;
            }
            applyMacroSubstitution(filePath, testDetails);

            // See if the type of test needs certain APIs available
            const RenderApiFlags testRequiredApis =
                _getRequiredRenderApisByCommand(testDetails.options.command.getUnownedSlice());
            testDetails.requirements.addUsedRenderApis(testRequiredApis);

            SLANG_RETURN_ON_FAIL(
                _normalizeTestOutputPaths(filePath, testDetails.options.args, context));

            SLANG_RETURN_ON_FAIL(_addTestLine(filePath, testDetails, outTestList, context));
        }
        else
        {
            // An unrecognized directive that is shaped like a test keyword is likely a misspelled
            // or stale one, for example `//DISABLED_TEST:`. Silently skipping such a line drops
            // its tests from the run without a trace, so we fail the file instead. Directives of
            // another shape, for example `//CHECK:` annotations and `//TEST_INPUT:` inputs, are
            // not test keywords and stay silently ignored.
            if (decision == TestKeywordUtil::Decision::FailUnrecognized)
            {
                // The message spells the keyword as the file does, before the DISABLE_ strip, so
                // the reader can find the line it names.
                _reportGatherMessage(
                    testReporter,
                    TestMessageType::RunError,
                    "Unrecognized test keyword '%.*s' in file '%s'. "
                    "The test keywords are TEST, DISABLE_TEST and TEST_IGNORE_FILE. "
                    "A line with an unknown keyword is not a test, so its tests would not run.",
                    (int)originalCommand.getLength(),
                    originalCommand.begin(),
                    filePath.getBuffer());
                return SLANG_FAIL;
            }
            // The line is data (classified Ignore), not a test; skip it.
            skipToEndOfLine(&cursor);
        }
    }

    return SLANG_OK;
}

static void SLANG_STDCALL _fileCheckDiagnosticCallback(
    void* data,
    const TestMessageType messageType,
    const char* message) noexcept
{
    auto& testReporter = *reinterpret_cast<TestReporter*>(data);
    testReporter.message(messageType, message);
}
struct bool2
{
    bool x, y;
};
//
// Check some generated output with FileCheck
//
static TestResult _fileCheckTest(
    TestContext& context,
    const String& fileCheckRules,
    const String& fileCheckPrefix,
    const String& outputToCheck)
{
    auto& testReporter = *context.getTestReporter();

    IFileCheck* fc = context.getFileCheck();
    if (!fc)
    {
        // Ignore if FileCheck is not available.
        // We could report an error, but our ARM64 CI doesn't have FileCheck yet.
        testReporter.message(TestMessageType::Info, "FileCheck is not available");
        return TestResult::Ignored;
    }

    const bool coloredOutput = true;
    testReporter.message(TestMessageType::Info, outputToCheck.getBuffer());
    return fc->performTest(
        "slang-test",
        fileCheckRules.begin(),
        fileCheckPrefix.begin(),
        outputToCheck.begin(),
        "actual-output",
        _fileCheckDiagnosticCallback,
        &testReporter,
        coloredOutput);
}

//
// Check diagnostic annotations in the source file
//
static TestResult _diagnosticAnnotationTest(
    TestContext& context,
    const TestInput& input,
    const String& diagPrefix,
    const String& outputToCheck)
{
    auto& testReporter = *context.getTestReporter();

    // Read the source file to get annotations
    String sourceText;
    if (SLANG_FAILED(File::readAllText(input.filePath, sourceText)))
    {
        testReporter.messageFormat(
            TestMessageType::RunError,
            "Failed to read source file for diagnostic annotations: '%s'",
            input.filePath.getBuffer());
        return TestResult::Fail;
    }

    // Extract standard error from the formatted output
    // Format: "result code = X\nstandard error = {\n<content>\n}\n..."
    String standardError;
    {
        UnownedStringSlice output = outputToCheck.getUnownedSlice();
        Index stderrStart = output.indexOf(UnownedStringSlice::fromLiteral("standard error = {\n"));
        if (stderrStart != -1)
        {
            stderrStart += strlen("standard error = {\n");
            // Search for "\n}" after stderrStart
            UnownedStringSlice remaining = output.tail(stderrStart);
            Index stderrEnd = remaining.indexOf(UnownedStringSlice::fromLiteral("\n}"));
            if (stderrEnd != -1)
            {
                standardError = String(remaining.head(stderrEnd));
            }
        }
    }

    // Check if exhaustive mode (default) or non-exhaustive
    bool exhaustive = !input.testOptions->isNonExhaustiveDiagTest();

    // Check diagnostic annotations
    String errorMessage;
    if (!DiagnosticAnnotationUtil::checkDiagnosticAnnotations(
            sourceText.getUnownedSlice(),
            diagPrefix.getUnownedSlice(),
            standardError.getUnownedSlice(),
            exhaustive,
            errorMessage))
    {
        testReporter.message(TestMessageType::TestFailure, errorMessage.getBuffer());
        return TestResult::Fail;
    }

    return TestResult::Pass;
}

template<typename Compare>
static TestResult _fileComparisonTest(
    TestContext& context,
    const TestInput& input,
    const char* defaultExpectedContent,
    const char* expectedFileSuffix,
    const String& actualOutput,
    Compare compare)
{
    String expectedOutput;

    if (SLANG_FAILED(_readTestFile(input, expectedFileSuffix, expectedOutput)))
    {
        if (defaultExpectedContent)
        {
            expectedOutput = defaultExpectedContent;
        }
        else
        {
            context.getTestReporter()->messageFormat(
                TestMessageType::RunError,
                "Unable to read %s output for '%s'\n",
                expectedFileSuffix,
                input.outputStem.getBuffer());
            return TestResult::Fail;
        }
    }

    // Otherwise we compare to the expected output
    if (!compare(actualOutput, expectedOutput))
    {
        context.getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
        return TestResult::Fail;
    }
    return TestResult::Pass;
}

static bool _areLinesEqual(const String& a, const String& e)
{
    return StringUtil::areLinesEqual(a.getUnownedSlice(), e.getUnownedSlice());
}

// Either run diagnostic annotation check, FileCheck, or compare with a .expected file
// On a comparison failure, dump the difference
// On any failure, write a .actual file.
template<typename Compare = decltype(_areLinesEqual)>
static TestResult _validateOutput(
    TestContext* const context,
    const TestInput& input,
    const String& actualOutput,
    const bool forceFailure = false,
    const char* defaultExpectedContent = nullptr,
    const Compare compare = _areLinesEqual)
{
    TestResult result = TestResult::Fail;

    // Check for diagnostic annotations first
    String diagPrefix;
    if (input.testOptions->getDiagTestPrefix(diagPrefix))
    {
        result = _diagnosticAnnotationTest(*context, input, diagPrefix, actualOutput);
    }
    else
    {
        // Fall back to filecheck or file comparison
        String fileCheckPrefix;
        result = input.testOptions->getFileCheckPrefix(fileCheckPrefix)
                     ? _fileCheckTest(*context, input.filePath, fileCheckPrefix, actualOutput)
                     : _fileComparisonTest(
                           *context,
                           input,
                           defaultExpectedContent,
                           ".expected",
                           actualOutput,
                           compare);
    }

    // If the test failed, then we write the actual output to a file
    // so that we can easily diff it from the command line and
    // diagnose the problem.
    if (result == TestResult::Fail || forceFailure)
    {
        String actualOutputPath = input.outputStem + ".actual";
        Slang::File::writeAllText(actualOutputPath, actualOutput);
        return TestResult::Fail;
    }
    else
    {
        return result;
    }
}

Result spawnAndWaitExe(
    TestContext* context,
    const String& testPath,
    const CommandLine& cmdLine,
    ExecuteResult& outRes)
{
    const auto& options = context->options;

    if (options.verbosity == VerbosityLevel::Verbose)
    {
        String commandLine = cmdLine.toString();
        context->getTestReporter()->messageFormat(
            TestMessageType::Info,
            "%s\n",
            commandLine.begin());
    }

    // The lock covers only the start of the process. A thread that waits for its child does not
    // hold the lock, so the other threads keep running their tests while the child runs. On
    // Windows, `Process::create` makes pipes that a child can inherit. Two threads that start
    // processes at the same time can leak pipe handles into each other's children, so we start
    // the processes one at a time.
    RefPtr<Process> process;
    Result res;
    {
        std::lock_guard<std::mutex> lock(context->mutex);
        res = Process::create(cmdLine, 0, process);
    }
    if (SLANG_SUCCEEDED(res))
        res = ProcessUtil::readUntilTermination(process, outRes);
    if (SLANG_FAILED(res))
    {
        //        fprintf(stderr, "failed to run test '%S'\n", testPath.ToWString());
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "failed to run test '%S'",
            testPath.toWString().begin());
    }
    return res;
}


Result spawnAndWaitSharedLibrary(
    TestContext* context,
    const String& testPath,
    const CommandLine& cmdLine,
    ExecuteResult& outRes)
{
    std::lock_guard<std::mutex> lock(context->mutex);

    const auto& options = context->options;
    String exeName = Path::getFileNameWithoutExt(cmdLine.m_executableLocation.m_pathOrName);

    if (options.verbosity == VerbosityLevel::Verbose)
    {
        CommandLine testCmdLine;

        testCmdLine.setExecutableLocation(ExecutableLocation("slang-test"));

        if (options.binDir.getLength())
        {
            testCmdLine.addArg("-bindir");
            testCmdLine.addArg(options.binDir);
        }

        testCmdLine.addArg(exeName);
        testCmdLine.m_args.addRange(cmdLine.m_args);

        context->getTestReporter()->messageFormat(
            TestMessageType::Info,
            "%s\n",
            testCmdLine.toString().getBuffer());
    }

    auto func = context->getInnerMainFunc(context->options.binDir, exeName);
    if (func)
    {
        StringBuilder stdErrorString;
        StringBuilder stdOutString;
        renderer_test::CoreDebugCallback coreDebugCallback;
        renderer_test::CoreToRHIDebugBridge rhiDebugBridge;
        rhiDebugBridge.setCoreCallback(&coreDebugCallback);

        // Say static so not released
        StringWriter stdError(&stdErrorString, WriterFlag::IsStatic);
        // Use IsConsole on stdout because we have tests which output spirv
        // which we want to have disassembled
        StringWriter stdOut(&stdOutString, WriterFlag::IsConsole | WriterFlag::IsStatic);

        StdWriters* prevStdWriters = StdWriters::getSingleton();

        StdWriters stdWriters;
        stdWriters.setWriter(SLANG_WRITER_CHANNEL_STD_ERROR, &stdError);
        stdWriters.setWriter(SLANG_WRITER_CHANNEL_STD_OUTPUT, &stdOut);
        stdWriters.setDebugCallback(&coreDebugCallback);

        if (exeName == "slangc" || exeName == "slangi")
        {
            stdWriters.setWriter(SLANG_WRITER_CHANNEL_DIAGNOSTIC, &stdError);
        }

        String exePath = Path::combine(context->exeDirectoryPath, exeName);

        List<const char*> args;
        args.add(exePath.getBuffer());
        for (const auto& cmdArg : cmdLine.m_args)
        {
            args.add(cmdArg.getBuffer());
        }

        SlangResult res =
            func(&stdWriters, context->getSession(), int(args.getCount()), args.begin());

        StdWriters::setSingleton(prevStdWriters);

        outRes.standardError = stdErrorString;
        outRes.standardOutput = stdOutString;
        outRes.debugLayer = coreDebugCallback.getString();

        outRes.resultCode = (int)TestToolUtil::getReturnCode(res);

        return SLANG_OK;
    }

    return SLANG_FAIL;
}


Result spawnAndWaitProxy(
    TestContext* context,
    const String& testPath,
    const CommandLine& inCmdLine,
    ExecuteResult& outRes)
{
    std::lock_guard<std::mutex> lock(context->mutex);

    // Get the name of the thing to execute
    String exeName = Path::getFileNameWithoutExt(inCmdLine.m_executableLocation.m_pathOrName);

    if (exeName == "slangc" || exeName == "slangi")
    {
        // If the test is slangc there is a command line version we can just directly use
        // return spawnAndWaitExe(context, testPath, inCmdLine, outRes);
        return spawnAndWaitSharedLibrary(context, testPath, inCmdLine, outRes);
    }

    CommandLine cmdLine(inCmdLine);

    // Make the first arg the name of the tool to invoke
    cmdLine.m_args.insert(0, exeName);
    cmdLine.setExecutableLocation(ExecutableLocation(context->exeDirectoryPath, "test-proxy"));

    const auto& options = context->options;
    if (options.verbosity == VerbosityLevel::Verbose)
    {
        String commandLine = cmdLine.toString();
        context->getTestReporter()->messageFormat(
            TestMessageType::Info,
            "%s\n",
            commandLine.begin());
    }

    // Execute
    Result res = ProcessUtil::execute(cmdLine, outRes);
    if (SLANG_FAILED(res))
    {
        //        fprintf(stderr, "failed to run test '%S'\n", testPath.ToWString());
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "failed to run test '%S'",
            testPath.toWString().begin());
    }

    return res;
}

/// Why an RPC attempt did not produce a result.
///
/// The distinction that matters is Lost vs TimedOut. A lost connection says nothing at all
/// about the test that was in flight -- the request never completed, so there is no verdict
/// to report -- whereas a timeout is a statement about this test: it ran and did not finish.
/// Collapsing the two, as this code used to, means a server that dies for its own reasons is
/// recorded as "this test failed", which is simply false.
enum class RPCAttemptOutcome
{
    Ok,            ///< A result came back (whatever the test's own verdict is).
    Lost,          ///< The connection closed or errored: a running server went away.
    StartFailed,   ///< No server could be spawned, so nothing ever ran.
    TimedOut,      ///< The server is alive but did not answer in connectionTimeOutInMs.
    ProtocolError, ///< A reply arrived but was not the expected result message.
    SendFailed     ///< The request could not even be written.
};

/// Describe the death of a test server as precisely as the OS will let us.
///
/// Everything here was previously discarded. The transport already distinguishes a closed
/// pipe from a read error from a timeout (HTTPPacketConnection::getReadState), and the
/// process object already knows the exit status -- but the only thing that reached the log
/// was the name of the function that failed, which is the one detail that cannot tell an
/// OOM kill from a segfault from a clean exit.
static void _reportServerLoss(
    TestContext* context,
    JSONRPCConnection* rpcConnection,
    RPCAttemptOutcome outcome,
    int requestOrdinal,
    const char* phase)
{
    StringBuilder detail;

    SLANG_RELEASE_ASSERT(rpcConnection);
    auto* connection = rpcConnection->getUnderlyingConnection();

    switch (outcome)
    {
    case RPCAttemptOutcome::SendFailed:
        detail << "the request could not be written, though the server is still running";
        break;
    case RPCAttemptOutcome::TimedOut:
        detail << "no reply within the timeout";
        break;
    case RPCAttemptOutcome::Lost:
        if (!connection)
        {
            detail << "no transport";
        }
        else if (connection->getReadState() == HTTPPacketConnection::ReadState::Closed)
        {
            detail << "the server closed the connection";
        }
        else if (connection->getReadState() == HTTPPacketConnection::ReadState::Error)
        {
            detail << "the connection errored";
        }
        else
        {
            // Header, Content or Done: the transport saw no failure, so the loss was
            // established by the process being gone rather than by the pipe. Header does
            // mean nothing was read on this connection, but Content and Done reach here too
            // (via the sendCall path, where an earlier packet was read), so this says only
            // what is certain -- not that the death fell between requests.
            detail << "the server is gone";
        }
        break;
    default:
        // Ok and ProtocolError are not losses. Reaching here means a caller labelled an
        // outcome wrongly, and the result would be a "test server lost" line for a server
        // that is fine -- the same misreporting this whole change exists to remove.
        SLANG_RELEASE_ASSERT(!"_reportServerLoss called with a non-loss outcome");
        break;
    }

    // How the server ended separates the leading explanations at a glance: killed by SIGKILL
    // is the OOM killer, SIGSEGV is a crash, and an ordinary exit status means it chose to
    // stop. Reported as a signal rather than as a shell-style 137/139 because that is what
    // the OS actually told us -- Unix exit statuses are narrowed to int8_t to round-trip
    // negative return codes, so 137 would surface as -119 and a signal death would surface
    // as nothing at all.
    if (auto* process = rpcConnection->getProcess())
    {
        if (!process->isTerminated())
        {
            detail << ", server process still running";
        }
        else if (const int32_t signalNumber = process->getTerminationSignal())
        {
            detail << ", server killed by signal " << signalNumber;
#if SLANG_UNIX_FAMILY
            // Named only where the constants exist: signal.h is Unix-guarded above, and the
            // MSVC CRT has no SIGKILL at all. The number is always printed, so a Windows
            // build loses nothing but the gloss -- and cannot report a signal anyway.
            if (signalNumber == SIGKILL)
            {
                detail << " (SIGKILL -- typically the OOM killer)";
            }
            else if (signalNumber == SIGSEGV)
            {
                detail << " (SIGSEGV -- a crash)";
            }
#endif
        }
        else
        {
            detail << ", server exited with status " << process->getReturnValue();
        }
    }

    // The lead phrase follows the OUTCOME. Hardcoding "lost" made a timeout claim the server
    // was gone when it is alive-but-slow, and made a send failure emit "test server lost ...
    // the request could not be written, though the server is still running" -- one line
    // asserting both halves of a contradiction, in a change whose whole point is that these
    // logs stop lying about what happened.
    const char* lead = "test server lost";
    switch (outcome)
    {
    case RPCAttemptOutcome::TimedOut:
        lead = "test server did not answer";
        break;
    case RPCAttemptOutcome::SendFailed:
        lead = "test server could not be sent to";
        break;
    default:
        break;
    }

    // "died ON request N", not "after serving N": advanceRPCRequestOrdinal() numbers the request
    // being sent, so the server had answered N-1 of them. Stated as the ordinal it died on
    // because that is the number worth comparing across runs -- if deaths cluster near a fixed
    // ordinal the server is accumulating something per request, and an off-by-one in the
    // instrument would misplace exactly that clustering.
    context->getTestReporter()->messageFormat(
        TestMessageType::RunError,
        "%s in %s on request #%d of this connection (it had answered %d): %s",
        lead,
        phase,
        requestOrdinal,
        requestOrdinal - 1,
        detail.produceString().getBuffer());
}

/// One RPC attempt.
///
/// Records no pass/fail VERDICT for the test -- the caller decides what a non-Ok outcome
/// means. Server-loss diagnostics are still emitted from here, which is the distinction the
/// old wording blurred. outRes is written only on Ok, so a failed attempt leaves whatever the
/// caller initialised it with rather than a half-populated result.
static RPCAttemptOutcome _executeRPCOnce(
    TestContext* context,
    SpawnType spawnType,
    const UnownedStringSlice& method,
    const RttiInfo* rttiInfo,
    const void* args,
    ExecuteResult& outRes)
{
    // If we are 'fully isolated', we cannot share a test server.
    // So tear down the RPC connection if there is one currently.
    if (spawnType == SpawnType::UseFullyIsolatedTestServer)
    {
        context->destroyRPCConnection();
    }

    JSONRPCConnection* rpcConnection = context->getOrCreateJSONRPCConnection();
    if (!rpcConnection)
    {
        // NOT Lost. Nothing was spawned, so no server closed a connection and no request
        // was ever sent -- attributing this to the test would let a missing test-server
        // binary or a fork failure be reported as "this test killed a freshly spawned test
        // server twice", which names an innocent input for a broken machine.
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "JSON RPC failure: getOrCreateJSONRPCConnection() -- no test server could be "
            "spawned, so this test never ran");
        return RPCAttemptOutcome::StartFailed;
    }

    const int requestOrdinal = context->advanceRPCRequestOrdinal();

    // Execute
    if (SLANG_FAILED(rpcConnection->sendCall(method, rttiInfo, args)))
    {
        // A write that fails because the peer is GONE is a lost server, not a bad request.
        // A server that dies between requests leaves the next test writing into a closed
        // pipe, and that test has not run at all yet -- blaming it would be the same false
        // verdict this function exists to stop, just moved one step earlier. Asked of the
        // process rather than the transport because nothing has been read on this connection,
        // so the read state has no opinion to give.
        //
        // Give the OS a moment to answer, rather than asking once and believing a "no". The
        // write can fail before the peer's exit has been observed, and WinProcess's
        // isTerminated() is a zero-timeout wait that then reports a dead server as running --
        // which classified the loss as SendFailed, skipped the retry, and failed a test that
        // had not run. Only on the failure path, so a healthy run pays nothing.
        bool serverGone = !rpcConnection->isActive();
        if (!serverGone)
        {
            if (auto* process = rpcConnection->getProcess())
            {
                static const Int kServerExitGraceInMs = 250;
                serverGone = process->waitForTermination(kServerExitGraceInMs);
            }
        }
        const RPCAttemptOutcome outcome =
            serverGone ? RPCAttemptOutcome::Lost : RPCAttemptOutcome::SendFailed;

        _reportServerLoss(context, rpcConnection, outcome, requestOrdinal, "sendCall");

        context->destroyRPCConnection();
        return outcome;
    }

    // Wait for the result
    const bool waitFailed =
        SLANG_FAILED(rpcConnection->waitForResult(context->connectionTimeOutInMs));

    if (waitFailed || !rpcConnection->hasMessage())
    {
        // A malformed HTTP header or JSON value leaves the connection unusable just like EOF,
        // but starting a fresh server cannot repair a protocol disagreement. Keep it out of the
        // loss retry and attribution paths.
        const auto readError = rpcConnection->getReadError();
        if (readError == JSONRPCConnection::ReadError::Protocol)
        {
            context->getTestReporter()->message(
                TestMessageType::RunError,
                "JSON RPC protocol error: the test server returned a malformed HTTP or JSON "
                "response");
            context->destroyRPCConnection();
            return RPCAttemptOutcome::ProtocolError;
        }

        // A live-but-slow server has no read error and is a timeout (this test's problem), while
        // EOF or a transport failure is a lost connection (not this test's problem).
        const bool serverGone = readError == JSONRPCConnection::ReadError::ConnectionClosed ||
                                readError == JSONRPCConnection::ReadError::Transport;
        const RPCAttemptOutcome outcome =
            serverGone ? RPCAttemptOutcome::Lost : RPCAttemptOutcome::TimedOut;

        _reportServerLoss(context, rpcConnection, outcome, requestOrdinal, "waitForResult");

        // Either way the connection is unusable now: a timed-out request may still land later
        // and would then be read as the answer to the NEXT request.
        context->destroyRPCConnection();
        return outcome;
    }

    if (rpcConnection->getMessageType() != JSONRPCMessageType::Result)
    {
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "JSON RPC failure: getMessageType() != JSONRPCMessageType::Result");

        context->destroyRPCConnection();
        return RPCAttemptOutcome::ProtocolError;
    }

    // Get the result
    TestServerProtocol::ExecutionResult exeRes;
    if (SLANG_FAILED(rpcConnection->getMessage(&exeRes)))
    {
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "JSON RPC failure: getMessage()");

        context->destroyRPCConnection();
        return RPCAttemptOutcome::ProtocolError;
    }

    outRes.resultCode = exeRes.returnCode;
    outRes.standardError = exeRes.stdError;
    outRes.standardOutput = exeRes.stdOut;
    outRes.debugLayer = exeRes.debugLayer;

    return RPCAttemptOutcome::Ok;
}

static Result _executeRPC(
    TestContext* context,
    SpawnType spawnType,
    const UnownedStringSlice& method,
    const RttiInfo* rttiInfo,
    const void* args,
    ExecuteResult& outRes)
{
    const RPCAttemptOutcome first =
        _executeRPCOnce(context, spawnType, method, rttiInfo, args, outRes);

    if (first == RPCAttemptOutcome::Ok)
    {
        return SLANG_OK;
    }

    // Lost and StartFailed retry, kept distinct because only Lost can be charged to the test:
    // nothing ran on a server that never started.
    //
    // ProtocolError retries too. This used to reason that a wire-format disagreement would
    // repeat on a new process, but the errors seen are not that: ~7 per 6300-test run, on
    // different tests each time, each passing on other runs (#12534). They are replies
    // corrupted in flight, which a fresh server discriminates -- and a real disagreement
    // still repeats and is charged to the test below.
    //
    // The rest do not:
    // - TimedOut re-pays connectionTimeOutInMs plus a core-module recompile on the new server.
    // - SendFailed never got a reply to corrupt; the request was never written.
    const bool isRetryable = first == RPCAttemptOutcome::Lost ||
                             first == RPCAttemptOutcome::StartFailed ||
                             first == RPCAttemptOutcome::ProtocolError;
    if (!isRetryable)
    {
        return SLANG_FAIL;
    }

    // _executeRPCOnce already tore the connection down, so this attempt gets a server that
    // has served nothing else. That is what makes the retry a DISCRIMINATOR rather than a
    // mask: an ambient death (whatever the server had accumulated, or whatever the machine
    // was doing) does not reproduce on a virgin process, while an input that genuinely kills
    // the compiler kills this one too -- and then the failure is reported against the test,
    // where it belongs, instead of being retried until it looks green.
    //
    // One message per cause: only Lost and ProtocolError can be charged to the test, so the
    // spawn path must not promise that a second failure will be.
    const char* retryMessage = nullptr;
    switch (first)
    {
    case RPCAttemptOutcome::StartFailed:
        retryMessage =
            "no test server could be spawned; retrying once, and a second failure to spawn "
            "will fail this test without blaming its input";
        break;
    case RPCAttemptOutcome::ProtocolError:
        retryMessage =
            "retrying once on a freshly spawned test server; a second unreadable reply will "
            "be reported against this test";
        break;
    case RPCAttemptOutcome::Lost:
        retryMessage =
            "retrying once on a freshly spawned test server; a second loss will be reported "
            "against this test";
        break;
    default:
        // Unreachable: isRetryable above admits exactly the three cases handled here. Listed
        // rather than defaulted so that adding a fourth retryable outcome fails here instead
        // of silently inheriting one of these messages.
        SLANG_ASSERT(!"unhandled retryable outcome");
        retryMessage = "retrying once on a freshly spawned test server";
        break;
    }
    context->getTestReporter()->message(TestMessageType::RunError, retryMessage);

    // Straight into outRes, as the first attempt does: _executeRPCOnce writes it only on
    // success, so a second loss leaves the caller's own init() value intact rather than a
    // half-populated copy.
    const RPCAttemptOutcome second =
        _executeRPCOnce(context, spawnType, method, rttiInfo, args, outRes);

    if (second == RPCAttemptOutcome::Ok)
    {
        // The RPC is fine; if a server was actually lost, keep that loss countable. A recovered
        // StartFailed means no server existed, so recording it here would make the summary claim
        // that one died.
        if (first == RPCAttemptOutcome::Lost)
        {
            context->getTestReporter()->recordTestServerLoss();
        }
        else if (first == RPCAttemptOutcome::ProtocolError)
        {
            context->getTestReporter()->recordTestServerProtocolError();
        }
        return SLANG_OK;
    }

    // Only a genuine second LOSS implicates the input. A spawn failure repeating means the
    // machine still cannot start a server, which says nothing about the test.
    if (second == RPCAttemptOutcome::Lost && first == RPCAttemptOutcome::Lost)
    {
        context->getTestReporter()->messageFormat(
            TestMessageType::TestFailure,
            "this test killed a freshly spawned test server twice in a row; treating it as a "
            "crash caused by this input rather than as an unrelated server loss");
    }

    // Likewise a repeated PROTOCOL ERROR: two fresh servers failing to frame a reply to this
    // one request reproduces, so it is the test's to answer for.
    if (second == RPCAttemptOutcome::ProtocolError && first == RPCAttemptOutcome::ProtocolError)
    {
        context->getTestReporter()->messageFormat(
            TestMessageType::TestFailure,
            "this test drew an unreadable reply from a freshly spawned test server twice in a "
            "row; treating it as caused by this input rather than as an unrelated malformed "
            "response");
    }

    return SLANG_FAIL;
}

template<typename T>
static Result _executeRPC(
    TestContext* context,
    SpawnType spawnType,
    const UnownedStringSlice& method,
    const T* msg,
    ExecuteResult& outRes)
{
    return _executeRPC(context, spawnType, method, GetRttiInfo<T>::get(), (const void*)msg, outRes);
}

Result spawnAndWaitTestServer(
    TestContext* context,
    SpawnType spawnType,
    const String& testPath,
    const CommandLine& inCmdLine,
    ExecuteResult& outRes)
{
    String exeName = Path::getFileNameWithoutExt(inCmdLine.m_executableLocation.m_pathOrName);

    // This is a test tool execution
    TestServerProtocol::ExecuteToolTestArgs args;

    args.toolName = exeName;
    args.args = inCmdLine.m_args;

    return _executeRPC(
        context,
        spawnType,
        TestServerProtocol::ExecuteToolTestArgs::g_methodName,
        &args,
        outRes);
}

static SlangResult _extractArg(const CommandLine& cmdLine, const String& argName, String& outValue)
{
    SLANG_ASSERT(argName.getLength() > 0 && argName[0] == '-');
    Index index = cmdLine.findArgIndex(argName.getUnownedSlice());

    if (index >= 0 && index < cmdLine.getArgCount() - 1)
    {
        outValue = cmdLine.m_args[index + 1];
        return SLANG_OK;
    }
    return SLANG_FAIL;
}

static bool _hasOption(const List<String>& args, const String& argName)
{
    return args.indexOf(argName) != Index(-1);
}

static PassThroughFlags _getPassThroughFlagsForTarget(SlangCompileTarget target)
{
    switch (target)
    {
    case SLANG_TARGET_UNKNOWN:

    case SLANG_HLSL:
    case SLANG_GLSL:
    case SLANG_C_SOURCE:
    case SLANG_CPP_SOURCE:
    case SLANG_CPP_HEADER:
    case SLANG_CPP_PYTORCH_BINDING:
    case SLANG_HOST_CPP_SOURCE:
    case SLANG_CUDA_SOURCE:
    case SLANG_CUDA_HEADER:
    case SLANG_METAL:
    case SLANG_WGSL:
    case SLANG_HOST_VM:
    case SLANG_HOST_LLVM_IR:
    case SLANG_HOST_OBJECT_CODE:
    case SLANG_SHADER_LLVM_IR:
    case SLANG_OBJECT_CODE:
    case SLANG_HGBC:
        {
            return 0;
        }
    case SLANG_WGSL_SPIRV:
    case SLANG_WGSL_SPIRV_ASM:
        {
            return PassThroughFlag::Tint;
        }
    case SLANG_DXBC:
    case SLANG_DXBC_ASM:
        {
            return PassThroughFlag::Fxc;
        }
    case SLANG_SPIRV:
    case SLANG_SPIRV_ASM:
        {
            return PassThroughFlag::Glslang;
        }
    case SLANG_DXIL:
    case SLANG_DXIL_ASM:
        {
            return PassThroughFlag::Dxc;
        }

    case SLANG_METAL_LIB:
    case SLANG_METAL_LIB_ASM:
        {
            return PassThroughFlag::Metal;
        }

    case SLANG_SHADER_HOST_CALLABLE:
    case SLANG_HOST_HOST_CALLABLE:

    case SLANG_HOST_EXECUTABLE:
    case SLANG_SHADER_SHARED_LIBRARY:
    case SLANG_HOST_SHARED_LIBRARY:
        {
            return PassThroughFlag::Generic_C_CPP;
        }
    case SLANG_PTX:
        {
            return PassThroughFlag::NVRTC;
        }

    default:
        {
            SLANG_ASSERT(!"Unknown type");
            return 0;
        }
    }
}

/// Returns the compile target that the arguments of a test select with `-target`, or
/// `SLANG_TARGET_UNKNOWN` if there is none.
static SlangCompileTarget _findTargetInArgs(const List<String>& args)
{
    const Index targetIndex = args.indexOf("-target");
    if (targetIndex == Index(-1) || targetIndex + 1 >= args.getCount())
        return SLANG_TARGET_UNKNOWN;
    return TypeTextUtil::findCompileTargetFromName(args[targetIndex + 1].getUnownedSlice());
}

/// Returns true if the shader model that the arguments of a test select is 6.0 or higher.
///
/// The test names the shader model in `-profile` (for example `sm_6_0` or `cs_6_6`) or in
/// `-capability` (for example `sm_6_6`). Without any of them, an HLSL target uses the shader
/// model 5.1, as `slangc` does. A ray tracing `-stage` raises the shader model to 6.3, as
/// `getEffectiveProfile` does. A stage that only a `[shader(...)]` attribute names is not seen
/// here.
static bool _usesShaderModel6OrHigher(const List<String>& args)
{
    const Index stageIndex = args.indexOf("-stage");
    if (stageIndex != Index(-1) && stageIndex + 1 < args.getCount())
    {
        for (const char* stage :
             {"raygeneration", "intersection", "closesthit", "anyhit", "miss", "callable"})
        {
            if (args[stageIndex + 1] == stage)
                return true;
        }
    }
    for (Index i = 0; i + 1 < args.getCount(); i++)
    {
        if (args[i] != "-profile" && args[i] != "-capability")
            continue;
        const UnownedStringSlice value = args[i + 1].getUnownedSlice();
        for (const char* model : {"_6_", "_7_", "_8_", "_9_"})
        {
            if (value.indexOf(UnownedStringSlice(model)) != Index(-1))
                return true;
        }
    }
    return false;
}

/// Returns the flag of the downstream tool that `slangc -validate-with-downstream-compiler` uses
/// to validate the output of the test with the given arguments, or 0 if the option needs no tool
/// that `slang-test` can check.
///
/// `_getPassThroughFlagsForTarget` cannot be used for this, because it returns 0 for the text
/// targets: a test with `-target metal` does not need a downstream compiler to run, but its
/// validation does. A binary target such as `metallib` is not in this mapping, because `slangc`
/// already runs its downstream compiler on it. A target with no downstream tool is not in this
/// mapping either: `slangc` reports an error for it, and that error is a real test failure.
static PassThroughFlags _getValidationPassThroughFlags(const List<String>& args)
{
    switch (_findTargetInArgs(args))
    {
    case SLANG_SPIRV:
    case SLANG_SPIRV_ASM:
    case SLANG_GLSL:
        return PassThroughFlag::Glslang;
    case SLANG_HLSL:
        return _usesShaderModel6OrHigher(args) ? PassThroughFlag::Dxc : PassThroughFlag::Fxc;
    case SLANG_METAL:
        return PassThroughFlag::Metal;
    case SLANG_WGSL:
        return PassThroughFlag::Tint;
    case SLANG_CUDA_SOURCE:
        return PassThroughFlag::NVRTC;
    case SLANG_CPP_SOURCE:
    case SLANG_HOST_CPP_SOURCE:
        return PassThroughFlag::Generic_C_CPP;
    case SLANG_HOST_LLVM_IR:
    case SLANG_SHADER_LLVM_IR:
        return PassThroughFlag::LLVM;
    default:
        return 0;
    }
}

/// Prints a warning for each target whose `-validate-with-downstream-compiler` validation `SIMPLE`
/// tests skip, because the machine does not have the downstream tool.
///
/// `runSimpleTest` removes the option from the `slangc` command line in this case. Without the
/// warning, a run on a machine without the tool (for example, the Metal compiler on Linux) would
/// not tell that these checks did not happen.
static void _reportDisabledDownstreamValidation(TestContext* context)
{
    struct ValidationTool
    {
        const char* targetName;
        PassThroughFlags flag;
        const char* toolName;
    };
    static const ValidationTool tools[] = {
        {"spirv", PassThroughFlag::Glslang, "SPIR-V validator (slang-glslang)"},
        {"glsl", PassThroughFlag::Glslang, "glslang"},
        {"hlsl (shader model 6 and higher)", PassThroughFlag::Dxc, "DXC"},
        {"hlsl (shader model 5.1 and lower)", PassThroughFlag::Fxc, "FXC"},
        {"metal", PassThroughFlag::Metal, "Metal compiler"},
        {"wgsl", PassThroughFlag::Tint, "Tint"},
        {"cuda", PassThroughFlag::NVRTC, "NVRTC"},
        {"cpp", PassThroughFlag::Generic_C_CPP, "C++ compiler"},
        {"llvm-host-ir and llvm-shader-ir", PassThroughFlag::LLVM, "LLVM verifier (slang-llvm)"},
    };
    for (const auto& tool : tools)
    {
        if (context->availableBackendFlags & tool.flag)
            continue;
        StdWriters::getOut().print(
            "warning: %s not found; %s is removed from SIMPLE tests with -target %s\n",
            tool.toolName,
            kValidateWithDownstreamCompilerOption,
            tool.targetName);
    }
}

static SlangResult _extractRenderTestRequirements(
    const CommandLine& cmdLine,
    TestRequirements* ioRequirements)
{
    const auto& args = cmdLine.m_args;

    // TODO(JS):
    // This is rather convoluted in that it has to work out from the command line parameters passed
    // to render-test what renderer will be used.
    // That a similar logic has to be kept inside the implementation of render-test and both this
    // and render-test will have to be kept in sync.

    bool useDxbc = cmdLine.findArgIndex(UnownedStringSlice::fromLiteral("-use-dxbc")) >= 0;

    bool usePassthru = false;

    // Work out what kind of render will be used
    RenderApiType renderApiType;
    {
        RenderApiType foundRenderApiType = RenderApiType::Unknown;
        RenderApiType foundLanguageRenderType = RenderApiType::Unknown;

        for (const auto& arg : args)
        {
            Slang::UnownedStringSlice argSlice = arg.getUnownedSlice();
            if (argSlice.getLength() && argSlice[0] == '-')
            {
                // Look up the rendering API if set
                UnownedStringSlice argName =
                    UnownedStringSlice(argSlice.begin() + 1, argSlice.end());
                RenderApiType renderApiType = RenderApiUtil::findApiTypeByName(argName);

                if (renderApiType != RenderApiType::Unknown)
                {
                    foundRenderApiType = renderApiType;

                    // There should be only one explicit api
                    SLANG_ASSERT(
                        ioRequirements->explicitRenderApi == RenderApiType::Unknown ||
                        ioRequirements->explicitRenderApi == renderApiType);

                    // Set the explicitly set render api
                    ioRequirements->explicitRenderApi = renderApiType;
                    continue;
                }

                // Lookup the target language type
                RenderApiType languageRenderType =
                    RenderApiUtil::findImplicitLanguageRenderApiType(argName);
                if (languageRenderType != RenderApiType::Unknown)
                {
                    foundLanguageRenderType = languageRenderType;

                    // Use the pass thru compiler if these are the sources
                    usePassthru |= (argName == "hlsl" || argName == "glsl");

                    continue;
                }
            }
        }

        // If a render option isn't set use defaultRenderType
        renderApiType = (foundRenderApiType == RenderApiType::Unknown) ? foundLanguageRenderType
                                                                       : foundRenderApiType;
    }

    // The native language for the API
    SlangCompileTarget target = SLANG_TARGET_NONE;
    SlangPassThrough passThru = SLANG_PASS_THROUGH_NONE;

    switch (renderApiType)
    {
    case RenderApiType::D3D11:
        target = SLANG_DXBC;
        passThru = SLANG_PASS_THROUGH_FXC;
        break;
    case RenderApiType::D3D12:
        target = SLANG_DXIL;
        passThru = SLANG_PASS_THROUGH_DXC;
        if (useDxbc)
        {
            target = SLANG_DXBC;
            passThru = SLANG_PASS_THROUGH_FXC;
        }
        break;
    case RenderApiType::Vulkan:
        target = SLANG_SPIRV;
        passThru = SLANG_PASS_THROUGH_GLSLANG;
        break;
    case RenderApiType::Metal:
        target = SLANG_METAL_LIB;
        passThru = SLANG_PASS_THROUGH_METAL;
        break;
    case RenderApiType::CPU:
        target = SLANG_SHADER_HOST_CALLABLE;
        passThru = SLANG_PASS_THROUGH_GENERIC_C_CPP;
        break;
    case RenderApiType::CUDA:
        target = SLANG_PTX;
        passThru = SLANG_PASS_THROUGH_NVRTC;
        break;
    case RenderApiType::WebGPU:
        target = SLANG_WGSL;
        passThru = SLANG_PASS_THROUGH_TINT;
        break;
    case RenderApiType::LLVM:
        target = SLANG_SHADER_HOST_CALLABLE;
        passThru = SLANG_PASS_THROUGH_NONE;
        break;
    }

    if (!usePassthru)
    {
        passThru = SLANG_PASS_THROUGH_NONE;
    }

    // In compile-only mode, we need neither the GPU API nor downstream compilers.
    // render-test will use text output targets (HLSL, GLSL, MSL, CUDA source)
    // that only exercise Slang's own emit code.
    bool isCompileOnly =
        cmdLine.findArgIndex(UnownedStringSlice::fromLiteral("-compile-only")) >= 0;
    if (!isCompileOnly)
    {
        if (passThru == SLANG_PASS_THROUGH_NONE)
        {
            ioRequirements->addUsedBackends(_getPassThroughFlagsForTarget(target));
        }
        else
        {
            ioRequirements->addUsedBackEnd(passThru);
        }

        ioRequirements->addUsedRenderApi(renderApiType);
    }

    return SLANG_OK;
}

static SlangResult _extractSlangCTestRequirements(
    const CommandLine& cmdLine,
    TestRequirements* ioRequirements)
{
    // This determines what the requirements are for a slangc like command line
    // First check pass through
    {
        String passThrough;
        if (SLANG_SUCCEEDED(_extractArg(cmdLine, "-pass-through", passThrough)))
        {
            ioRequirements->addUsedBackEnd(
                TypeTextUtil::findPassThrough(passThrough.getUnownedSlice()));
        }
    }

    // The target if set will also imply a backend
    {
        String targetName;
        if (SLANG_SUCCEEDED(_extractArg(cmdLine, "-target", targetName)))
        {
            const SlangCompileTarget target =
                TypeTextUtil::findCompileTargetFromName(targetName.getUnownedSlice());
            ioRequirements->addUsedBackends(_getPassThroughFlagsForTarget(target));
        }
    }

    // `-emit-cpu-via-llvm` routes CPU/host-callable code generation through the slang-llvm
    // backend regardless of the `-target`, so a test using it depends on that backend.
    if (_hasOption(cmdLine.m_args, "-emit-cpu-via-llvm"))
    {
        ioRequirements->addUsedBackEnd(SLANG_PASS_THROUGH_LLVM);
    }

    return SLANG_OK;
}

/// Returns the render API of the device that HGVM creates when a program names no API. HGVM then
/// asks slang-rhi for `DeviceType::Default`, and `RHI::createDeviceImpl` creates a D3D12 device on
/// Windows, a Vulkan device on Linux and a Metal device on macOS. On Windows slang-rhi falls back
/// to Vulkan when it cannot create a D3D12 device, which does not happen in practice, because
/// Windows provides the WARP software device.
static RenderApiType _getHGVMDefaultRenderApi()
{
#if SLANG_WINDOWS_FAMILY
    return RenderApiType::D3D12;
#elif SLANG_APPLE_FAMILY
    return RenderApiType::Metal;
#else
    return RenderApiType::Vulkan;
#endif
}

/// Records the render API of the device that HGVM creates for `apiName`, so that a test that runs
/// an HGVM program is ignored when the API is unavailable or disabled, exactly like a render-test
/// test that selects an API with `-<name>`. `apiName` is the value of the `-api` option of
/// `slangi`, or of the `api` argument of a debug adapter launch request.
///
/// Consider `//TEST:INTERPRET(hgvm): -api cuda`: on a machine without CUDA the test is reported as
/// ignored instead of failing with a missing NVRTC. The name `default` lets HGVM create the default
/// device of the platform, which is a GPU device too. Consider
/// `//TEST:INTERPRET(hgvm): -api default` on Windows: the test runs on D3D12, so a run with
/// `-api cpu+llvm`, which is how the CI jobs without a GPU run, ignores it. A named API is the
/// explicit render API of the test. The default device is not, because the test line does not
/// name its API.
static void _addHGVMDeviceRequirement(
    const UnownedStringSlice& apiName,
    TestRequirements* ioRequirements)
{
    if (apiName == "default")
    {
        ioRequirements->addUsedRenderApi(_getHGVMDefaultRenderApi());
        return;
    }

    const RenderApiType renderApiType = RenderApiUtil::findApiTypeByName(apiName);
    ioRequirements->explicitRenderApi = renderApiType;
    ioRequirements->addUsedRenderApi(renderApiType);
}

/// Returns the name of the API that the option `-api <name>` selects among the `slangi` arguments
/// `args`, or `default` when the arguments do not have the option.
static String _getSlangiApiName(const List<String>& args)
{
    const Index index = args.indexOf("-api");
    return index >= 0 && index + 1 < args.getCount() ? args[index + 1] : String("default");
}

/// Records the device that a `slangi` command line needs. `slangi` runs a program on HGVM, which
/// creates the device that `-api <name>` selects, or the default device without the option. The
/// legacy bytecode interpreter, which `-legacy` selects, creates no device.
static SlangResult _extractSlangiTestRequirements(
    const CommandLine& cmdLine,
    TestRequirements* ioRequirements)
{
    if (_hasOption(cmdLine.m_args, "-legacy"))
    {
        return SLANG_OK;
    }

    _addHGVMDeviceRequirement(_getSlangiApiName(cmdLine.m_args).getUnownedSlice(), ioRequirements);
    return SLANG_OK;
}

static SlangResult _extractReflectionTestRequirements(
    const CommandLine& cmdLine,
    TestRequirements* ioRequirements)
{
    // There are no specialized constraints for a reflection test
    return SLANG_OK;
}

static SlangResult _extractTestRequirements(const CommandLine& cmdLine, TestRequirements* ioInfo)
{
    String exeName = Path::getFileNameWithoutExt(cmdLine.m_executableLocation.m_pathOrName);

    if (exeName == "render-test")
    {
        return _extractRenderTestRequirements(cmdLine, ioInfo);
    }
    else if (exeName == "slangc")
    {
        return _extractSlangCTestRequirements(cmdLine, ioInfo);
    }
    else if (exeName == "slangi")
    {
        return _extractSlangiTestRequirements(cmdLine, ioInfo);
    }
    else if (exeName == "slang")
    {
        // The dispatcher tests run commands that create no device, such as `slang version`.
        return SLANG_OK;
    }
    else if (exeName == "slang-reflection-test")
    {
        return _extractReflectionTestRequirements(cmdLine, ioInfo);
    }

    SLANG_ASSERT(!"Unknown tool type");
    return SLANG_FAIL;
}

static RenderApiFlags _getAvailableRenderApiFlags(TestContext* context)
{
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    // Only evaluate if it hasn't already been evaluated (the actual evaluation is slow...)
    if (!context->isAvailableRenderApiFlagsValid)
    {
        // Call the render-test tool asking it only to startup a specified render api
        // (taking into account adapter options)

        // Only the positive "Check <api>: Supported" lines are noise to hide below Info verbosity
        // (e.g. `-v failure`); the "Not Supported" lines and the accompanying startup-failure
        // stderr/stdout dump are always shown, since a missing backend explains why tests are
        // skipped and is exactly what someone running `-v failure` needs to see. CI runs at default
        // (Info) and greps this output, so gating only the positive line keeps CI detection
        // working.
        const bool showDiscovery = context->options.verbosity >= VerbosityLevel::Info;

        RenderApiFlags availableRenderApiFlags = 0;
        for (int i = 0; i < int(RenderApiType::CountOf); ++i)
        {
            const RenderApiType apiType = RenderApiType(i);

            if (apiType == RenderApiType::CPU)
            {
                if ((context->availableBackendFlags & PassThroughFlag::Generic_C_CPP) == 0)
                {
                    continue;
                }

                // Check that the session has the generic C/CPP compiler availability - which is all
                // we should need for CPU target
                if (SLANG_SUCCEEDED(context->getSession()->checkPassThroughSupport(
                        SLANG_PASS_THROUGH_GENERIC_C_CPP)))
                {
                    availableRenderApiFlags |= RenderApiFlags(1) << int(apiType);
                    if (showDiscovery)
                        StdWriters::getOut().print(
                            "Check %s: Supported\n",
                            RenderApiUtil::getApiName(apiType).begin());
                }
                else
                {
                    StdWriters::getOut().print(
                        "Check %s: Not Supported\n",
                        RenderApiUtil::getApiName(apiType).begin());
                }
                continue;
            }

            // See if it's possible the api is available
            if (RenderApiUtil::calcHasApi(apiType))
            {
                if (context->options.skipApiDetection)
                {
                    availableRenderApiFlags |= RenderApiFlags(1) << int(apiType);
                    continue;
                }
                // Try starting up the device
                CommandLine cmdLine;
                cmdLine.setExecutableLocation(
                    ExecutableLocation(context->options.binDir, "render-test"));
                // Don't cache startup devices: a cached non-experimental device would prevent
                // D3D12EnableExperimentalFeatures from succeeding in subsequent test runs.
                _addRenderTestOptions(context->options, cmdLine, false);
                // We just want to see if the device can be started up
                cmdLine.addArg("-only-startup");

                // Select what api to use
                StringBuilder builder;
                builder << "-" << RenderApiUtil::getApiName(apiType);
                cmdLine.addArg(builder);
                // Run the render-test tool and see if the device could startup
                ExecuteResult exeRes;
                if (SLANG_SUCCEEDED(
                        spawnAndWaitSharedLibrary(context, "device-startup", cmdLine, exeRes)) &&
                    TestToolUtil::getReturnCodeFromInt(exeRes.resultCode) ==
                        ToolReturnCode::Success)
                {
                    availableRenderApiFlags |= RenderApiFlags(1) << int(apiType);
                    if (showDiscovery)
                        StdWriters::getOut().print(
                            "Check %s: Supported\n",
                            RenderApiUtil::getApiName(apiType).begin());
                }
                else
                {
                    StdWriters::getOut().print(
                        "Check %s: Not Supported\n",
                        RenderApiUtil::getApiName(apiType).begin());
                    const auto out = exeRes.standardOutput;
                    const auto err = exeRes.standardError;
                    if (err.getLength())
                        StdWriters::getOut().print("%s\n", err.getBuffer());
                    if (out.getLength())
                        StdWriters::getOut().print("%s\n", out.getBuffer());
                }
            }
        }

        // After determining available APIs, print adapter info for each one
        if (context->options.showAdapterInfo && availableRenderApiFlags)
        {
            StdWriters::getOut().print("\nAdapter Information for Available APIs:\n");
            for (int i = 0; i < int(RenderApiType::CountOf); ++i)
            {
                const RenderApiType apiType = RenderApiType(i);
                const RenderApiFlags apiFlag = RenderApiFlags(1) << int(apiType);

                if (availableRenderApiFlags & apiFlag)
                {
                    // Create command line to query adapter info
                    CommandLine cmdLine;
                    cmdLine.setExecutableLocation(
                        ExecutableLocation(context->options.binDir, "render-test"));

                    // Add the API type
                    StringBuilder builder;
                    builder << "-" << RenderApiUtil::getApiName(apiType);
                    cmdLine.addArg(builder);

                    // Add flags to show adapter info and only startup
                    cmdLine.addArg("-show-adapter-info");
                    cmdLine.addArg("-only-startup");

                    // Run render-test to get adapter info
                    ExecuteResult exeRes;
                    if (SLANG_SUCCEEDED(
                            spawnAndWaitSharedLibrary(context, "adapter-info", cmdLine, exeRes)))
                    {
                        // Output the adapter info
                        StdWriters::getOut().print(
                            "\n%s:\n%s",
                            RenderApiUtil::getApiName(apiType).begin(),
                            exeRes.standardOutput.getBuffer());
                    }
                }
            }
            StdWriters::getOut().print("\n");
        }

        context->availableRenderApiFlags = availableRenderApiFlags;
        context->isAvailableRenderApiFlagsValid = true;
    }

    return context->availableRenderApiFlags;
}

ToolReturnCode getReturnCode(const ExecuteResult& exeRes)
{
    return TestToolUtil::getReturnCodeFromInt(exeRes.resultCode);
}

ToolReturnCode spawnAndWait(
    TestContext* context,
    const String& testPath,
    SpawnType spawnType,
    const CommandLine& cmdLine,
    ExecuteResult& outExeRes)
{
    if (context->isCollectingRequirements())
    {
        std::lock_guard<std::mutex> lock(context->mutex);
        // If we just want info... don't bother running anything
        const SlangResult res = _extractTestRequirements(cmdLine, context->getTestRequirements());
        // Keep compiler happy on release
        SLANG_UNUSED(res);
        SLANG_ASSERT(SLANG_SUCCEEDED(res));

        return ToolReturnCode::Success;
    }

    const auto& options = context->options;

    const auto finalSpawnType = context->getFinalSpawnType(spawnType);

    SlangResult spawnResult = SLANG_FAIL;
    switch (finalSpawnType)
    {
    case SpawnType::UseExe:
        {
            spawnResult = spawnAndWaitExe(context, testPath, cmdLine, outExeRes);
            break;
        }
    case SpawnType::Default:
    case SpawnType::UseSharedLibrary:
        {
            spawnResult = spawnAndWaitSharedLibrary(context, testPath, cmdLine, outExeRes);
            break;
        }
    case SpawnType::UseFullyIsolatedTestServer:
    case SpawnType::UseTestServer:
        {
            spawnResult =
                spawnAndWaitTestServer(context, finalSpawnType, testPath, cmdLine, outExeRes);
            break;
        }
    default:
        break;
    }

    if (SLANG_FAILED(spawnResult))
    {
        return ToolReturnCode::FailedToRun;
    }

    return getReturnCode(outExeRes);
}

// Remove embedded source code from SPIR-V assembly output to prevent filecheck from matching
// against embedded source instead of actual SPIR-V instructions
String removeEmbeddedSourceFromSPIRV(const String& spirvOutput)
{
    StringBuilder filteredOutput;
    List<UnownedStringSlice> lines;
    StringUtil::calcLines(spirvOutput.getUnownedSlice(), lines);

    if (spirvOutput.endsWith("\n"))
    {
        // The last empty line should be removed,
        // because `StringUtil::calcLines()` turns "A\nB\n" into three lines; not two.
        SLANG_ASSERT(lines[lines.getCount() - 1] == "");
        lines.setCount(lines.getCount() - 1);
    }

    // First pass: Find OpString IDs that are referenced by DebugSource
    List<String> sourceStringIds;
    for (const auto& line : lines)
    {
        UnownedStringSlice trimmedLine = line.trim();

        if (trimmedLine.indexOf(UnownedStringSlice(" DebugSource ")) == Index(-1))
            continue;

        // Extract the last parameter which is the source string ID
        // Pattern: %4 = OpExtInst %void %2 DebugSource %5 %1
        List<UnownedStringSlice> tokens;
        StringUtil::split(trimmedLine, ' ', tokens);

        // The last token should be the source string ID
        UnownedStringSlice lastToken = tokens.getLast();
        if (lastToken.startsWith(UnownedStringSlice("%")))
        {
            sourceStringIds.add(String(lastToken));
        }
    }

    // Second pass: Process embedded source strings to replace content with informative message
    bool insideSourceString = false;
    for (const auto& line : lines)
    {
        UnownedStringSlice trimmedLine = line.trim();

        if (!insideSourceString)
        {
            Index equalPos = trimmedLine.indexOf(UnownedStringSlice(" = OpString"));
            if (equalPos != Index(-1) && trimmedLine.startsWith(UnownedStringSlice("%")))
            {
                String currentStringId = String(trimmedLine.head(equalPos));
                if (sourceStringIds.contains(currentStringId))
                {
                    insideSourceString = true;
                    Index quotePos = line.indexOf('\"');
                    if (quotePos != Index(-1))
                    {
                        filteredOutput.append(String(line.head(quotePos + 1)));
                        filteredOutput.append("// slang-test removed the embedded source\n");
                        filteredOutput.append("// Use `");
                        filteredOutput.append(kPreserveEmbeddedSourceOption);
                        filteredOutput.append("` to keep it explicitly\n\"\n");
                    }
                    continue;
                }
            }
        }

        if (insideSourceString)
        {
            if (trimmedLine.endsWith("\"") &&
                (trimmedLine.getLength() < 2 || trimmedLine[trimmedLine.getLength() - 2] != '\\'))
            {
                insideSourceString = false;
            }

            // skip the embedded source lines
            continue;
        }

        // Add this line to the filtered output
        filteredOutput.append(line);
        filteredOutput.append("\n");
    }

    return filteredOutput.produceString();
}

String getOutput(const ExecuteResult& exeRes, bool removeEmbeddedSource = false)
{
    ExecuteResult::ResultCode resultCode = exeRes.resultCode;

    String standardOuptut = exeRes.standardOutput;
    String standardError = exeRes.standardError;
    String debugLayer = exeRes.debugLayer;

    // Apply embedded source removal to standard output if requested
    if (removeEmbeddedSource && standardOuptut.getLength() > 0)
    {
        standardOuptut = removeEmbeddedSourceFromSPIRV(standardOuptut);
    }

    // We construct a single output string that captures the results
    StringBuilder actualOutputBuilder;
    actualOutputBuilder.append("result code = ");
    actualOutputBuilder.append(resultCode);
    actualOutputBuilder.append("\nstandard error = {\n");
    actualOutputBuilder.append(standardError);
    actualOutputBuilder.append("}\nstandard output = {\n");
    actualOutputBuilder.append(standardOuptut);
    actualOutputBuilder.append("}\n");
    if (debugLayer.getLength() > 0)
    {
        actualOutputBuilder.append("debug layer = {\n");
        actualOutputBuilder.append(debugLayer);
        actualOutputBuilder.append("}\n");
    }

    return actualOutputBuilder.produceString();
}

// Finds the specialized or default path for expected data for a test.
// If neither are found, will return an empty string
String findExpectedPath(const TestInput& input, const char* postFix)
{
    StringBuilder specializedBuf;

    // Try the specialized name first
    specializedBuf << input.outputStem;
    if (postFix)
    {
        specializedBuf << postFix;
    }
    if (File::exists(specializedBuf))
    {
        return specializedBuf;
    }


    // Try the default name
    StringBuilder defaultBuf;
    defaultBuf.clear();
    defaultBuf << input.filePath;
    if (postFix)
    {
        defaultBuf << postFix;
    }

    if (File::exists(defaultBuf))
    {
        return defaultBuf;
    }

    // Couldn't find either
    fprintf(
        stderr,
        "referenceOutput '%s' or '%s' not found.\n",
        defaultBuf.getBuffer(),
        specializedBuf.getBuffer());

    return "";
}

static SlangResult _initSlangInterpreter(TestContext* context, CommandLine& ioCmdLine)
{
    ioCmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "slangi"));
    return SLANG_OK;
}

static SlangResult _initSlangDispatcher(TestContext* context, CommandLine& ioCmdLine)
{
    ioCmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "slang"));
    return SLANG_OK;
}

static SlangResult _initSlangCompiler(TestContext* context, CommandLine& ioCmdLine)
{
    ioCmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "slangc"));

    if (context->options.verbosePaths)
    {
        ioCmdLine.addArgIfNotFound("-verbose-paths");
    }

    for (auto& capability : context->options.capabilities)
    {
        ioCmdLine.addArg("-capability");
        ioCmdLine.addArg(capability.getBuffer());
    }

    // Look for definition of a slot

    {
        const auto prefix = toSlice("-DNV_SHADER_EXTN_SLOT=");

        bool usesNVAPI = false;

        for (auto& arg : ioCmdLine.m_args)
        {
            if (arg.startsWith(prefix))
            {
                // Has NVAPI prefix, meaning
                usesNVAPI = true;
                break;
            }
        }

        // This is necessary because the session can be shared, and the prelude overwritten by the
        // renderer.
        if (usesNVAPI)
        {
            // We want to set the path to NVAPI
            String rootPath;
            SLANG_RETURN_ON_FAIL(TestToolUtil::getRootPath(context->exePath.getBuffer(), rootPath));
            String includePath;
            SLANG_RETURN_ON_FAIL(
                TestToolUtil::getIncludePath(rootPath, "external/nvapi/nvHLSLExtns.h", includePath))

            StringBuilder buf;

            // Include the NVAPI header
            buf << "#include ";

            StringEscapeUtil::appendQuoted(
                StringEscapeUtil::getHandler(StringEscapeUtil::Style::Cpp),
                includePath.getUnownedSlice(),
                buf);
            buf << "\n\n";

            context->getSession()->setLanguagePrelude(SLANG_SOURCE_LANGUAGE_HLSL, buf.getBuffer());
        }
    }

    return SLANG_OK;
}

TestResult asTestResult(ToolReturnCode code)
{
    switch (code)
    {
    case ToolReturnCode::Success:
        return TestResult::Pass;
    case ToolReturnCode::Ignored:
        return TestResult::Ignored;
    default:
        return TestResult::Fail;
    }
}

#define TEST_RETURN_ON_DONE(x)              \
    {                                       \
        const ToolReturnCode toolRet_ = x;  \
        if (TestToolUtil::isDone(toolRet_)) \
        {                                   \
            return asTestResult(toolRet_);  \
        }                                   \
    }

static SlangResult _createArtifactFromHexDump(
    const UnownedStringSlice& hexDump,
    const ArtifactDesc& desc,
    ComPtr<IArtifact>& outArtifact)
{
    // We need to extract the binary
    List<uint8_t> data;
    SLANG_RETURN_ON_FAIL(HexDumpUtil::parseWithMarkers(hexDump, data));

    auto blob = ListBlob::moveCreate(data);
    auto artifact = ArtifactUtil::createArtifact(desc);
    artifact->addRepresentationUnknown(blob);

    outArtifact.swap(artifact);
    return SLANG_OK;
}

static SlangResult _executeBinaryFile(const UnownedStringSlice& fileName, ExecuteResult& outExeRes)
{
    CommandLine cmdLine;

#if SLANG_LINUX_FAMILY
    // Consider a //TEST:EXECUTABLE: case in sanitizer CI. slangc first invokes an
    // uninstrumented host compiler to produce the binary, and slang-test then runs it.
    // Applying LD_PRELOAD to slang-test would also inject the sanitizer into the compiler
    // and linker. Keep the requested value inert until this exact execution boundary instead.
    StringBuilder preloadValue;
    if (SLANG_SUCCEEDED(PlatformUtil::getEnvironmentVariable(
            UnownedStringSlice("SLANG_TEST_EXECUTABLE_LD_PRELOAD"),
            preloadValue)) &&
        preloadValue.getLength())
    {
        cmdLine.setExecutableLocation(ExecutableLocation("env"));

        StringBuilder preloadAssignment;
        preloadAssignment << "LD_PRELOAD=" << preloadValue;
        cmdLine.addArg(preloadAssignment.produceString());
        cmdLine.addArg(fileName);

        return ProcessUtil::execute(cmdLine, outExeRes);
    }
#endif

    ExecutableLocation exe;
    exe.setPath(fileName);
    cmdLine.setExecutableLocation(exe);

    return ProcessUtil::execute(cmdLine, outExeRes);
}

static SlangResult _executeBinary(const UnownedStringSlice& hexDump, ExecuteResult& outExeRes)
{
    ComPtr<IArtifact> artifact;
    SLANG_RETURN_ON_FAIL(_createArtifactFromHexDump(
        hexDump,
        ArtifactDesc::make(
            ArtifactKind::Executable,
            ArtifactPayload::HostCPU,
            ArtifactStyle::Unknown),
        artifact));

    ComPtr<IOSFileArtifactRepresentation> fileRep;
    SLANG_RETURN_ON_FAIL(artifact->requireFile(ArtifactKeep::Yes, fileRep.writeRef()));

    const auto fileName = fileRep->getPath();
    return _executeBinaryFile(UnownedStringSlice(fileName), outExeRes);
}

static String _calcModulePath(const TestInput& input)
{
    // Make the module name the same as the source file
    auto filePath = input.filePath;
    String directory = Path::getParentDirectory(input.outputStem);
    String moduleName = Path::getFileNameWithoutExt(filePath);
    return Path::combine(directory, moduleName);
}

TestResult runDocTest(TestContext* context, TestInput& input)
{
    // need to execute the stand-alone Slang compiler on the file, and compare its output to what we
    // expect
    auto outputStem = input.outputStem;

    CommandLine cmdLine;


    cmdLine.addArg(input.filePath);

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    _initSlangCompiler(context, cmdLine);
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    String actualOutput = getOutput(exeRes);

    String expectedOutputPath = outputStem + ".expected";
    String expectedOutput;

    // TODO(JS): Might want to check the result code..
    Slang::File::readAllText(expectedOutputPath, expectedOutput);

    // If no expected output file was found, then we
    // expect everything to be empty
    if (expectedOutput.getLength() == 0)
    {
        expectedOutput = "result code = 0\nstandard error = {\n}\nstandard output = {\n}\n";
    }

    TestResult result = TestResult::Pass;

    // Otherwise we compare to the expected output
    if (expectedOutput != actualOutput)
    {
        context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
        result = TestResult::Fail;
    }

    // If the test failed, then we write the actual output to a file
    // so that we can easily diff it from the command line and
    // diagnose the problem.
    if (result == TestResult::Fail)
    {
        String actualOutputPath = outputStem + ".actual";
        Slang::File::writeAllText(actualOutputPath, actualOutput);

        context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
    }

    return result;
}

TestResult runExecutableTest(TestContext* context, TestInput& input)
{
    IDownstreamCompiler* compiler = context->getDefaultCompiler(SLANG_SOURCE_LANGUAGE_CPP);
    if (!compiler)
    {
        return TestResult::Ignored;
    }

    // If we are just collecting requirements, say it passed
    if (context->isCollectingRequirements())
    {
        std::lock_guard<std::mutex> lock(context->mutex);
        context->getTestRequirements()->addUsedBackEnd(SLANG_PASS_THROUGH_GENERIC_C_CPP);
        return TestResult::Pass;
    }

    auto filePath = input.filePath;
    auto outputStem = input.outputStem;

    String actualOutputPath = outputStem + ".actual";
    File::remove(actualOutputPath);

    // Make the module name the same as the current executable path, so it can discover
    // the slang-rt library if needed.
    String modulePath = Path::combine(
        Path::getParentDirectory(Path::getExecutablePath()),
        Path::getFileNameWithoutExt(filePath));

    // String testRoot
    // for(;;)
    // {
    //     String testRoot = Path::getParentDirectory(filePath);
    //     if (testRoot == "")
    //     {
    //         break;
    //     }
    // }
    // printf("test folder = %s\n", testRoot.begin());

    String moduleExePath;
    {
        StringBuilder buf;
        buf << modulePath;
        buf << Process::getExecutableSuffix();
        moduleExePath = buf;
    }

    // Remove the exe if it exists
    File::remove(moduleExePath);

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    StringEscapeHandler* escapeHandler =
        StringEscapeUtil::getHandler(StringEscapeUtil::Style::Space);

    List<String> args;
    args.add(filePath);
    args.add("-o");
    args.add(moduleExePath);
    args.add("-target");
    args.add("exe");
    args.add("-Xgenericcpp");
    args.add("-I./include");
    args.add("-Xgenericcpp");
    args.add("-I./external/unordered_dense/include");
    // The arguments on the test line are further compiler options, such as
    // `-experimental-feature`.
    for (auto arg : input.testOptions->args)
        args.add(arg);
    for (auto arg : args)
    {
        // If unescaping is needed, do it
        if (StringEscapeUtil::isUnescapeShellLikeNeeded(escapeHandler, arg.getUnownedSlice()))
        {
            StringBuilder buf;
            StringEscapeUtil::unescapeShellLike(escapeHandler, arg.getUnownedSlice(), buf);
            cmdLine.addArg(buf.produceString());
        }
        else
        {
            cmdLine.addArg(arg);
        }
    }
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);
    ExecuteResult exeRes;

    // TODO(Yong) HACK:
    // Just use shared library now, TestServer spawn mode seems to cause slangc to fail to find its
    // own executable path, and thus failed to find the `gfx.slang` file sitting along side
    // `slangc.exe`. We need to figure out what happened to `Path::getExecutablePath()` inside
    // test-server.
    SpawnType slangcSpawnType = input.spawnType;
    if (slangcSpawnType == SpawnType::UseTestServer)
        slangcSpawnType = SpawnType::UseExe;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, slangcSpawnType, cmdLine, exeRes));

    String actualOutput;

    // If the actual compilation failed, then the output will be the summary
    if (exeRes.resultCode != 0)
    {
        actualOutput = getOutput(exeRes);
    }
    else
    {
        // Execute the binary and see what we get
        ExecuteResult exeRes;
        if (SLANG_FAILED(_executeBinaryFile(moduleExePath.getUnownedSlice(), exeRes)))
        {
            return TestResult::Fail;
        }

        actualOutput = getOutput(exeRes);
    }

    // The output is the result code of the program, followed by what the program wrote to the
    // standard error and to the standard output. `_validateOutput` checks it as it checks the
    // output of every other kind of test: with the annotations or the `CHECK` lines that the
    // test line names (`diag=`, `filecheck=`), and against the `.expected` file otherwise.
    return _validateOutput(context, input, actualOutput);
}

// Inspect the raw result kind: deserializing into a zero-field struct via getMessage() accepts `{}`
// but rejects JSON `null`, so it cannot detect a null result.
static bool receivedNullResult(JSONRPCConnection* connection)
{
    JSONResultResponse resultResponse;
    return SLANG_SUCCEEDED(connection->getRPC(&resultResponse)) &&
           resultResponse.result.getKind() == JSONValue::Kind::Null;
}

TestResult runLanguageServerTest(TestContext* context, TestInput& input)
{
    // Each thread has its own language server, so the tests of different threads do not share
    // any state and need no lock.
    auto connection = context->getOrCreateLanguageServerConnection();
    if (!connection)
    {
        return TestResult::Fail;
    }
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }
    LanguageServerProtocol::InitializeParams initParams;
    LanguageServerProtocol::WorkspaceFolder wsFolder;
    wsFolder.name = "test";
    String fullPath;
    Path::getCanonical(input.filePath, fullPath);
    wsFolder.uri = URI::fromLocalFilePath(Path::getParentDirectory(fullPath).getUnownedSlice()).uri;
    if (input.testOptions->commandOptions.containsKey("workspace-search-path-order"))
    {
        // Keep the fixture roots outside the opened document's directory. Opening a document adds
        // that directory as a search path, and putting the roots below it verifies their explicit
        // workspaceFolders order without relying on recursive directory enumeration order.
        auto fixtureDir = Path::getParentDirectory(fullPath);
        wsFolder.name = "first";
        wsFolder.uri =
            URI::fromLocalFilePath(Path::combine(fixtureDir, "first-root").getUnownedSlice()).uri;
        initParams.workspaceFolders.add(wsFolder);
        wsFolder.name = "second";
        wsFolder.uri =
            URI::fromLocalFilePath(Path::combine(fixtureDir, "second-root").getUnownedSlice()).uri;
        initParams.workspaceFolders.add(wsFolder);
    }
    else if (
        input.testOptions->commandOptions.containsKey("additional-search-path-order") ||
        input.testOptions->commandOptions.containsKey("workspace-search-toggle"))
    {
        auto fixtureDir = Path::getParentDirectory(fullPath);
        wsFolder.name = "workspace";
        wsFolder.uri =
            URI::fromLocalFilePath(Path::combine(fixtureDir, "workspace-root").getUnownedSlice())
                .uri;
        initParams.workspaceFolders.add(wsFolder);
    }
    else if (input.testOptions->commandOptions.containsKey("root-uri-only"))
        initParams.rootUri = wsFolder.uri;
    else if (input.testOptions->commandOptions.containsKey("root-path-only"))
        initParams.rootPath = Path::getParentDirectory(fullPath);
    else
    {
        initParams.workspaceFolders.add(wsFolder);
        if (input.testOptions->commandOptions.containsKey("multi-root"))
        {
            // Put an empty root last so the test detects implementations that retain only the
            // final workspace folder's search paths.
            LanguageServerProtocol::WorkspaceFolder emptyFolder;
            emptyFolder.name = "empty";
            emptyFolder.uri =
                URI::fromLocalFilePath(
                    Path::combine(Path::getParentDirectory(fullPath), "__empty_workspace_root__")
                        .getUnownedSlice())
                    .uri;
            initParams.workspaceFolders.add(emptyFolder);
        }
    }
    if (SLANG_FAILED(connection->sendCall(
            LanguageServerProtocol::InitializeParams::methodName,
            &initParams,
            JSONValue::makeInt(0))))
    {
        return TestResult::Fail;
    }
    if (SLANG_FAILED(connection->waitForResult(-1)))
    {
        return TestResult::Fail;
    }

    LanguageServerProtocol::InitializeResult initResult;
    if (SLANG_FAILED(connection->getMessage(&initResult)))
    {
        return TestResult::Fail;
    }

    // Configuration changes ask the client to refresh semantic tokens and inlay hints. Drain
    // those requests before reading the response to a subsequent completion request.
    auto sendConfig = [&](const char* key, JSONValue value) -> SlangResult
    {
        auto container = connection->getContainer();
        JSONValue settingsValue = container->createObject(nullptr, 0);
        container->setKeyValue(settingsValue, container->getKey(UnownedStringSlice(key)), value);

        LanguageServerProtocol::DidChangeConfigurationParams configParams;
        configParams.settings = settingsValue;
        SLANG_RETURN_ON_FAIL(connection->sendCall(
            LanguageServerProtocol::DidChangeConfigurationParams::methodName,
            &configParams));

        for (Index i = 0; i < 2; ++i)
        {
            SLANG_RETURN_ON_FAIL(connection->waitForResult(-1));
            JSONRPCCall refreshCall;
            SLANG_RETURN_ON_FAIL(connection->getRPC(&refreshCall));
        }
        return SLANG_OK;
    };

    String testFileContent;

    if (SLANG_FAILED(File::readAllText(input.filePath, testFileContent)))
    {
        return TestResult::Fail;
    }

    List<UnownedStringSlice> lines;
    StringUtil::calcLines(testFileContent.getUnownedSlice(), lines);

    // A `//CONFIG_REPLY:<section>=<json>` or `//CONFIG:<key>=<json>` directive holds a JSON value.
    // It is parsed into the connection's container right before use, because the container is
    // reset whenever a message is read.
    auto parseConfigValue = [&](UnownedStringSlice text, JSONValue& outValue) -> SlangResult
    {
        return JSONRPCUtil::parseJSON(
            text.trim(),
            connection->getContainer(),
            connection->getSink(),
            outValue);
    };

    auto reportDirectiveError = [&](UnownedStringSlice line, const char* problem)
    {
        StringBuilder lineText;
        lineText << line;
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "Invalid LANG_SERVER directive in '%s': %s: %s",
            input.filePath.getBuffer(),
            problem,
            lineText.getBuffer());
        return TestResult::Fail;
    };

    Dictionary<String, UnownedStringSlice> configReplies;
    for (auto line : lines)
    {
        line = line.trimStart();
        if (!line.startsWith("//"))
            continue;
        line = line.tail(2).trimStart();
        if (!line.startsWith("CONFIG_REPLY:"))
            continue;
        if (!input.testOptions->commandOptions.containsKey("config-pull"))
            return reportDirectiveError(line, "CONFIG_REPLY requires the config-pull option");
        auto reply = line.tail(UnownedStringSlice("CONFIG_REPLY:").getLength());
        Index eqIndex = reply.indexOf('=');
        if (eqIndex < 0)
            return reportDirectiveError(line, "expected <section>=<json>");
        String section = reply.head(eqIndex).trim();
        if (configReplies.containsKey(section))
            return reportDirectiveError(line, "duplicate section");
        configReplies[section] = reply.tail(eqIndex + 1);
    }

    List<LanguageServerProtocol::PublishDiagnosticsParams> diagnostics;
    bool diagnosticsReceived = false;
    // Every LANG_SERVER test shares one language server process, so a call the server sends must
    // be read before the test ends or the next test reads it in place of its own response. A
    // configuration message makes the server send zero or more refresh requests, depending on the
    // setting and whether it changed. We set this flag whenever one is sent, and `waitForResponse`
    // clears it, because the server sends those requests before it answers any later request.
    bool mayHaveUnreadServerCalls = false;
    // Record a `textDocument/publishDiagnostics` notification, or skip any other server-to-client
    // call. The server never blocks on a reply to the calls it sends, so skipping is safe.
    auto handleServerCall = [&](const JSONRPCCall& call) -> SlangResult
    {
        if (call.method != "textDocument/publishDiagnostics")
            return SLANG_OK;
        diagnosticsReceived = true;
        LanguageServerProtocol::PublishDiagnosticsParams arg;
        SLANG_RETURN_ON_FAIL(connection->getMessage(&arg));
        diagnostics.add(arg);
        return SLANG_OK;
    };

    // The harness answers the server's `workspace/configuration` request with one value per
    // requested section, taken from `//CONFIG_REPLY:` lines, and JSON null for every other section.
    // LSP requires null for a setting the client cannot provide, so this is the reply an editor
    // without Slang-specific defaults (such as Zed) sends. Other server calls that arrive first are
    // handled as `handleServerCall` does, and a request among them, such as
    // `client/registerCapability`, is answered with a null result.
    auto answerConfigRequest = [&]() -> SlangResult
    {
        for (;;)
        {
            SLANG_RETURN_ON_FAIL(connection->waitForResult(-1));
            JSONRPCCall call;
            SLANG_RETURN_ON_FAIL(connection->getRPC(&call));
            if (call.method != LanguageServerProtocol::ConfigurationParams::methodName)
            {
                SLANG_RETURN_ON_FAIL(handleServerCall(call));
                if (call.id.isValid())
                    SLANG_RETURN_ON_FAIL(connection->sendNullResult(call.id));
                continue;
            }

            LanguageServerProtocol::ConfigurationParams configParams;
            SLANG_RETURN_ON_FAIL(
                connection->toNativeArgsOrSendError(call.params, &configParams, call.id));
            List<JSONValue> values;
            for (auto& item : configParams.items)
            {
                JSONValue value = JSONValue::makeNull();
                UnownedStringSlice replyText;
                if (configReplies.tryGetValue(item.section, replyText))
                    SLANG_RETURN_ON_FAIL(parseConfigValue(replyText, value));
                values.add(value);
            }
            JSONResultResponse response;
            response.id = call.id;
            response.result =
                connection->getContainer()->createArray(values.getBuffer(), values.getCount());
            mayHaveUnreadServerCalls = true;
            return connection->sendRPC(&response);
        }
    };

    if (input.testOptions->commandOptions.containsKey("config-pull"))
    {
        if (SLANG_FAILED(connection->sendCall(UnownedStringSlice("initialized"))) ||
            SLANG_FAILED(answerConfigRequest()))
            return TestResult::Fail;
    }

    if (input.testOptions->commandOptions.containsKey("additional-search-path-order"))
    {
        // Configured search paths intentionally precede auto-discovered workspace paths. Exercise
        // that contract through the same notification a real editor sends.
        auto container = connection->getContainer();
        auto fixtureDir = Path::getParentDirectory(fullPath);
        auto additionalPath = Path::combine(fixtureDir, "additional-root");
        JSONValue pathValue = container->createString(additionalPath.getUnownedSlice());
        JSONValue pathsValue = container->createArray(&pathValue, 1);
        if (SLANG_FAILED(sendConfig("slang.additionalSearchPaths", pathsValue)))
            return TestResult::Fail;
    }

    // Send open document call.
    LanguageServerProtocol::DidOpenTextDocumentParams openDocParams;
    openDocParams.textDocument.version = 0;
    openDocParams.textDocument.uri = URI::fromLocalFilePath(fullPath.getUnownedSlice()).uri;
    openDocParams.textDocument.text = testFileContent;
    connection->sendCall(
        LanguageServerProtocol::DidOpenTextDocumentParams::methodName,
        &openDocParams,
        JSONValue::makeInt(1));
    auto waitForResponse = [&]() -> SlangResult
    {
        for (;;)
        {
            SLANG_RETURN_ON_FAIL(connection->waitForResult(-1));
            if (connection->getMessageType() != JSONRPCMessageType::Call)
            {
                mayHaveUnreadServerCalls = false;
                return SLANG_OK;
            }
            JSONRPCCall call;
            SLANG_RETURN_ON_FAIL(connection->getRPC(&call));
            SLANG_RETURN_ON_FAIL(handleServerCall(call));
        }
    };

    // Send a `//CONFIG:<key>=<json>` directive as a `workspace/didChangeConfiguration`
    // notification. Any refresh requests it causes are read by the next `waitForResponse`. The
    // server keeps formatting, inlay-hint, commit-character and trace options across `initialize`,
    // so a test that changes one of them sets it back to its default before the test ends.
    auto sendConfigNotification = [&](UnownedStringSlice directive) -> SlangResult
    {
        Index eqIndex = directive.indexOf('=');
        if (eqIndex < 0)
        {
            reportDirectiveError(directive, "expected CONFIG:<key>=<json>");
            return SLANG_FAIL;
        }
        JSONValue value;
        SLANG_RETURN_ON_FAIL(parseConfigValue(directive.tail(eqIndex + 1), value));
        auto container = connection->getContainer();
        JSONValue settingsValue = container->createObject(nullptr, 0);
        container->setKeyValue(
            settingsValue,
            container->getKey(directive.head(eqIndex).trim()),
            value);

        LanguageServerProtocol::DidChangeConfigurationParams configParams;
        configParams.settings = settingsValue;
        mayHaveUnreadServerCalls = true;
        return connection->sendCall(
            LanguageServerProtocol::DidChangeConfigurationParams::methodName,
            &configParams);
    };

    StringBuilder actualOutputSB;
    auto parseLocation = [&](UnownedStringSlice text, Index startPos, Int& linePos, Int& colPos)
    {
        linePos = StringUtil::parseIntAndAdvancePos(text.trimStart(), startPos);
        startPos++;
        colPos = StringUtil::parseIntAndAdvancePos(text.trimStart(), startPos);
        return startPos;
    };
    int callId = 2;
    // Items of the most recent COMPLETE (empty if it returned null or nothing), and the item picked
    // by SAVE_COMPLETION_ITEM, so that a later RESOLVE_SAVED_ITEM can resolve an item that belongs
    // to an earlier completion request. SAVE_COMPLETION_ITEM fails the test if the most recent
    // COMPLETE has no item with that label, and RESOLVE_SAVED_ITEM fails it if no item was saved.
    List<LanguageServerProtocol::CompletionItem> lastCompletionItems;
    LanguageServerProtocol::CompletionItem savedCompletionItem;
    bool hasSavedCompletionItem = false;
    for (auto line : lines)
    {
        line = line.trimStart();
        if (!line.startsWith("//"))
            continue;
        line = line.tail(2).trimStart();
        if (line.startsWith("COMPLETE:"))
        {
            auto arg = line.tail(UnownedStringSlice("COMPLETE:").getLength());
            Int linePos, colPos;
            parseLocation(arg, 0, linePos, colPos);

            LanguageServerProtocol::CompletionParams params;
            params.position.line = int(linePos - 1);
            params.position.character = int(colPos - 1);
            params.textDocument.uri = openDocParams.textDocument.uri;
            lastCompletionItems.clear();
            if (SLANG_FAILED(connection->sendCall(
                    LanguageServerProtocol::CompletionParams::methodName,
                    &params,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\n";
            List<LanguageServerProtocol::CompletionItem> completionItems;
            if (receivedNullResult(connection))
            {
                actualOutputSB << "null\n";
            }
            else if (SLANG_SUCCEEDED(connection->getMessage(&completionItems)))
            {
                lastCompletionItems = completionItems;
                for (auto item : completionItems)
                {
                    actualOutputSB << item.label << ": " << item.kind << " " << item.detail << " ";
                    for (auto ch : item.commitCharacters)
                    {
                        if (ch == " ")
                            actualOutputSB << "<space>";
                        else
                            actualOutputSB << ch;
                    }
                    if (item.sortText.hasValue)
                        actualOutputSB << " sort(" << item.sortText.value << ")";
                    actualOutputSB << "\n";
                }
            }
        }
        else if (line.startsWith("SAVE_COMPLETION_ITEM:"))
        {
            auto label = line.tail(UnownedStringSlice("SAVE_COMPLETION_ITEM:").getLength()).trim();
            bool found = false;
            for (auto item : lastCompletionItems)
            {
                if (item.label.getUnownedSlice() == label)
                {
                    savedCompletionItem = item;
                    hasSavedCompletionItem = true;
                    found = true;
                    break;
                }
            }
            if (!found)
                return TestResult::Fail;
        }
        else if (line.startsWith("RESOLVE_SAVED_ITEM:"))
        {
            // This resolves the item saved by SAVE_COMPLETION_ITEM, which may come from an earlier
            // completion request than the most recent one. The directive is matched with its
            // trailing colon like the other directives, so that it cannot collide with a
            // directive that merely shares a prefix; it takes no argument.
            if (!hasSavedCompletionItem)
                return TestResult::Fail;
            if (SLANG_FAILED(connection->sendCall(
                    UnownedStringSlice("completionItem/resolve"),
                    &savedCompletionItem,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\n";
            LanguageServerProtocol::CompletionItem resolved;
            if (receivedNullResult(connection))
            {
                actualOutputSB << "null\n";
            }
            else if (SLANG_SUCCEEDED(connection->getMessage(&resolved)))
            {
                actualOutputSB << "label: " << resolved.label << "\n";
                actualOutputSB << "detail: " << resolved.detail << "\n";
            }
        }
        else if (line.startsWith("DISABLE_WORKSPACE_SEARCH"))
        {
            if (SLANG_FAILED(sendConfig(
                    "slang.searchInAllWorkspaceDirectories",
                    JSONValue::makeBool(false))))
                return TestResult::Fail;
            actualOutputSB << "--------\nsearchInAllWorkspaceDirectories: false\n";
        }
        else if (line.startsWith("CONFIG:"))
        {
            auto arg = line.tail(UnownedStringSlice("CONFIG:").getLength());
            if (SLANG_FAILED(sendConfigNotification(arg)))
                return TestResult::Fail;
            actualOutputSB << "--------\nconfig: " << arg.trim() << "\n";
        }
        else if (line.trim() == "CONFIG_REPULL")
        {
            if (!input.testOptions->commandOptions.containsKey("config-pull"))
                return reportDirectiveError(line, "CONFIG_REPULL requires the config-pull option");
            // A `settings: null` notification asks the server to pull every setting again.
            LanguageServerProtocol::DidChangeConfigurationParams configParams;
            configParams.settings = JSONValue::makeNull();
            if (SLANG_FAILED(connection->sendCall(
                    LanguageServerProtocol::DidChangeConfigurationParams::methodName,
                    &configParams)) ||
                SLANG_FAILED(answerConfigRequest()))
                return TestResult::Fail;
            mayHaveUnreadServerCalls = true;
            actualOutputSB << "--------\nconfig: re-pulled\n";
        }
        else if (line.startsWith("ON_TYPE_FORMAT:"))
        {
            // Only whether on-type formatting is enabled is reported: a disabled server answers
            // null, and an enabled one answers a list of edits, which is empty when clang-format
            // is unavailable.
            auto arg = line.tail(UnownedStringSlice("ON_TYPE_FORMAT:").getLength());
            Int linePos, colPos;
            parseLocation(arg, 0, linePos, colPos);

            LanguageServerProtocol::DocumentOnTypeFormattingParams params;
            params.textDocument.uri = openDocParams.textDocument.uri;
            params.position.line = int(linePos - 1);
            params.position.character = int(colPos - 1);
            params.ch = "}";
            if (SLANG_FAILED(connection->sendCall(
                    LanguageServerProtocol::DocumentOnTypeFormattingParams::methodName,
                    &params,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\non-type formatting: "
                           << (receivedNullResult(connection) ? "disabled" : "enabled") << "\n";
        }
        else if (line.trim() == "INLAY")
        {
            LanguageServerProtocol::InlayHintParams params;
            params.textDocument.uri = openDocParams.textDocument.uri;
            params.range.start.line = 0;
            params.range.start.character = 0;
            params.range.end.line = int(lines.getCount());
            params.range.end.character = 0;
            if (SLANG_FAILED(connection->sendCall(
                    LanguageServerProtocol::InlayHintParams::methodName,
                    &params,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\ninlay hints:\n";
            List<LanguageServerProtocol::InlayHint> hints;
            if (!receivedNullResult(connection) && SLANG_FAILED(connection->getMessage(&hints)))
                return TestResult::Fail;
            for (auto& hint : hints)
            {
                actualOutputSB << hint.position.line << "," << hint.position.character << " "
                               << hint.label << "\n";
            }
        }
        else if (line.startsWith("SIGNATURE:"))
        {
            auto arg = line.tail(UnownedStringSlice("SIGNATURE:").getLength());
            Int linePos, colPos;
            parseLocation(arg, 0, linePos, colPos);

            LanguageServerProtocol::SignatureHelpParams params;
            params.position.line = int(linePos - 1);
            params.position.character = int(colPos - 1);
            params.textDocument.uri = openDocParams.textDocument.uri;
            if (SLANG_FAILED(connection->sendCall(
                    LanguageServerProtocol::SignatureHelpParams::methodName,
                    &params,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\n";
            LanguageServerProtocol::SignatureHelp sigInfo;
            if (receivedNullResult(connection))
            {
                actualOutputSB << "null\n";
            }
            else if (SLANG_SUCCEEDED(connection->getMessage(&sigInfo)))
            {
                actualOutputSB << "activeParameter: " << sigInfo.activeParameter << "\n";
                actualOutputSB << "activeSignature: " << sigInfo.activeSignature << "\n";
                for (Index i = 0; i < sigInfo.signatures.getCount(); ++i)
                {
                    auto& item = sigInfo.signatures[i];
                    if (i == sigInfo.activeSignature)
                    {
                        actualOutputSB << "(selected) ";
                    }
                    actualOutputSB << item.label << ":";
                    for (auto param : item.parameters)
                    {
                        actualOutputSB << " (" << param.label[0] << "," << param.label[1] << ")";
                    }
                    actualOutputSB << "\n";
                    actualOutputSB << item.documentation.value << "\n";
                }
            }
        }
        else if (line.startsWith("HOVER:"))
        {
            auto arg = line.tail(UnownedStringSlice("HOVER:").getLength());
            Int linePos, colPos;
            parseLocation(arg, 0, linePos, colPos);

            LanguageServerProtocol::HoverParams params;
            params.position.line = int(linePos - 1);
            params.position.character = int(colPos - 1);
            params.textDocument.uri = openDocParams.textDocument.uri;
            if (SLANG_FAILED(connection->sendCall(
                    LanguageServerProtocol::HoverParams::methodName,
                    &params,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\n";
            LanguageServerProtocol::Hover hover;
            if (receivedNullResult(connection))
            {
                actualOutputSB << "null\n";
            }
            else if (SLANG_SUCCEEDED(connection->getMessage(&hover)))
            {
                actualOutputSB << "range: " << hover.range.start.line << ","
                               << hover.range.start.character << " - " << hover.range.end.line
                               << "," << hover.range.end.character;
                actualOutputSB << "\ncontent:\n" << hover.contents.value << "\n";
            }
        }
        else if (line.startsWith("RESOLVE"))
        {
            // Drive completionItem/resolve for an item that carries a textEdit but no `data`
            // (the file/import completion shape). LSP requires resolve to answer with the item,
            // never null, so the server must echo it back with its textEdit preserved.
            LanguageServerProtocol::TextEditCompletionItem item;
            item.label = "resolveItem";
            item.textEdit.newText = "resolveItem";
            item.textEdit.range.start.line = 5;
            item.textEdit.range.start.character = 0;
            item.textEdit.range.end.line = 5;
            item.textEdit.range.end.character = 3;
            if (SLANG_FAILED(connection->sendCall(
                    UnownedStringSlice("completionItem/resolve"),
                    &item,
                    JSONValue::makeInt(callId++))))
            {
                return TestResult::Fail;
            }
            if (SLANG_FAILED(waitForResponse()))
                return TestResult::Fail;
            actualOutputSB << "--------\n";
            LanguageServerProtocol::TextEditCompletionItem resolved;
            if (receivedNullResult(connection))
            {
                actualOutputSB << "null\n";
            }
            else if (SLANG_SUCCEEDED(connection->getMessage(&resolved)))
            {
                actualOutputSB << "label: " << resolved.label << "\n";
                actualOutputSB << "textEdit: " << resolved.textEdit.newText << "\n";
                actualOutputSB << "range: " << resolved.textEdit.range.start.line << ","
                               << resolved.textEdit.range.start.character << " - "
                               << resolved.textEdit.range.end.line << ","
                               << resolved.textEdit.range.end.character << "\n";
            }
        }
        else if (line.startsWith("DIAGNOSTICS"))
        {
            if (!diagnosticsReceived)
            {
                waitForResponse();
            }
            actualOutputSB << "--------\n";
            for (auto item : diagnostics)
            {
                actualOutputSB << item.uri << "\n";
                for (auto msg : item.diagnostics)
                {
                    actualOutputSB << msg.range.start.line << "," << msg.range.start.character
                                   << "-" << msg.range.end.line << "," << msg.range.end.character
                                   << " " << msg.message;
                }
            }
        }
    }
    // A configuration message sent after the last request may have left server calls unread (see
    // `mayHaveUnreadServerCalls`). A document symbol request has no side effects, and the server
    // answers it only after handling every message sent before it.
    if (mayHaveUnreadServerCalls)
    {
        LanguageServerProtocol::DocumentSymbolParams params;
        params.textDocument.uri = openDocParams.textDocument.uri;
        if (SLANG_FAILED(connection->sendCall(
                LanguageServerProtocol::DocumentSymbolParams::methodName,
                &params,
                JSONValue::makeInt(callId++))) ||
            SLANG_FAILED(waitForResponse()))
            return TestResult::Fail;
    }

    LanguageServerProtocol::DidCloseTextDocumentParams closeDocParams;
    closeDocParams.textDocument.uri = URI::fromLocalFilePath(fullPath.getUnownedSlice()).uri;
    connection->sendCall(
        LanguageServerProtocol::DidCloseTextDocumentParams::methodName,
        &closeDocParams,
        JSONValue::makeInt(1));

    auto outputStem = input.outputStem;
    String expectedOutputPath = outputStem + ".expected.txt";
    String expectedOutput;

    Slang::File::readAllText(expectedOutputPath, expectedOutput);
    expectedOutput = expectedOutput.trim();

    TestResult result = TestResult::Pass;

    auto actualOutput = actualOutputSB.produceString();

    // Redact absolute file names from actualOutput
    List<UnownedStringSlice> outputLines;
    StringUtil::calcLines(actualOutput.getUnownedSlice(), outputLines);
    StringBuilder redactedSB;
    for (auto line : outputLines)
    {
        Index extIdx = line.indexOf(UnownedStringSlice(".slang"));
        if (extIdx == -1)
        {
            redactedSB << line << "\n";
            continue;
        }
        redactedSB << "{REDACTED}" << line.tail(extIdx) << "\n";
    }

    actualOutput = redactedSB.produceString().trim();

    String fileCheckPrefix;
    const bool isFileCheckTest = input.testOptions->getFileCheckPrefix(fileCheckPrefix);
    if (isFileCheckTest)
    {
        result = _fileCheckTest(*context, input.filePath, fileCheckPrefix, actualOutput);
    }
    else
    {
        if (expectedOutput != actualOutput)
        {
            if (expectedOutput.startsWith("CONTAINS"))
            {
                List<UnownedStringSlice> words;
                List<UnownedStringSlice> expectedLines;
                StringUtil::calcLines(expectedOutput.getUnownedSlice(), expectedLines);
                if (expectedLines.getCount() >= 1)
                {
                    StringUtil::split(expectedLines[0], ' ', words);
                    if (words.getCount() >= 2)
                    {
                        if (actualOutput.contains(words[1].trim()))
                        {
                            return result;
                        }
                    }
                }
            }
            context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
            result = TestResult::Fail;
        }
    }

    // If the test failed, then we write the actual output to a file
    // so that we can easily diff it from the command line and
    // diagnose the problem.
    if (result == TestResult::Fail)
    {
        String actualOutputPath = outputStem + ".actual";
        Slang::File::writeAllText(actualOutputPath, actualOutput);

        context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
    }
    return result;
}

/// Returns true if the exit code of the tool under test is checked for the test, which is the case
/// for a FileCheck test and for a diagnostic test (`diag=`). See `_checkExpectedExitCode`.
static bool _hasExitCodeCheck(const TestInput& input)
{
    String prefix;
    return input.testOptions->getDiagTestPrefix(prefix) ||
           input.testOptions->getFileCheckPrefix(prefix);
}

/// Gets the exit code that a FileCheck test or a diagnostic test expects: the value of `exit-code`,
/// or the default. The default is 0 (success) for a FileCheck test and 2 (a failed compilation)
/// for a diagnostic test, because a diagnostic test usually checks an error.
///
/// Returns false and sets `outError` if the value of `exit-code` is not valid.
static bool _getExpectedExitCode(const TestInput& input, int& outExpectedExitCode, String& outError)
{
    String diagPrefix;
    outExpectedExitCode = input.testOptions->getDiagTestPrefix(diagPrefix)
                              ? int(ToolReturnCode::CompilationFailed)
                              : int(ToolReturnCode::Success);

    String exitCodeOption;
    if (!input.testOptions->commandOptions.tryGetValue("exit-code", exitCodeOption))
        return true;

    Int parsedExitCode = 0;
    if (SLANG_FAILED(StringUtil::parseInt(exitCodeOption.getUnownedSlice(), parsedExitCode)))
    {
        outError = "the value of `exit-code` must be 0, 1 or 2";
        return false;
    }
    if (parsedExitCode == int(ToolReturnCode::InternalCompilerError))
    {
        outError = "`exit-code=3` is not allowed, because 3 reports an internal compiler error. "
                   "A test must never expect an internal compiler error. Fix the compiler bug "
                   "instead";
        return false;
    }
    if (parsedExitCode < int(ToolReturnCode::Success) ||
        parsedExitCode > int(ToolReturnCode::CompilationFailed))
    {
        outError = "the value of `exit-code` must be 0, 1 or 2";
        return false;
    }
    outExpectedExitCode = int(parsedExitCode);
    return true;
}

/// Checks the exit code of the tool under test for a FileCheck test or a diagnostic test.
///
/// A FileCheck test or a diagnostic test only looks at the text of the output, so it does not
/// notice when the tool fails, or when it does not fail. The expected exit code is 0 for a
/// FileCheck test and 2 (a failed compilation) for a diagnostic test (`diag=`), because a
/// diagnostic test usually checks an error. A test that expects another value says so with
/// `exit-code=N`, for example a diagnostic test that has only warnings uses `exit-code=0`. N must
/// be 0 (success), 1 (the command line was invalid, or the tool failed to run) or 2 (the
/// compilation failed because of errors in the input), as in the exit codes that `slangc -help`
/// lists. The test fails for another value. The exit code 3 is never an expected result, because it
/// reports an internal compiler error, which is a bug in the compiler.
/// Tests that compare with an `.expected` file do not need this check, because the result code is
/// a part of the text they compare.
///
/// Returns false if the test options are invalid. Otherwise sets `outMismatch` to true when the
/// exit code is not the expected one, after it reports the mismatch.
static bool _checkExpectedExitCode(
    TestContext* context,
    const TestInput& input,
    int resultCode,
    bool& outMismatch)
{
    outMismatch = false;

    if (!_hasExitCodeCheck(input))
        return true;

    auto reporter = context->getTestReporter();

    int expectedExitCode = 0;
    String error;
    if (!_getExpectedExitCode(input, expectedExitCode, error))
    {
        reporter->message(TestMessageType::TestFailure, error.getBuffer());
        return false;
    }

    if (resultCode != expectedExitCode)
    {
        StringBuilder message;
        message << "expected exit code " << expectedExitCode << ", but the exit code is "
                << resultCode;
        reporter->message(TestMessageType::TestFailure, message.getBuffer());
        outMismatch = true;
    }
    return true;
}

/// Returns true if `slang-test` may add `-validate-with-downstream-compiler` to the test.
///
/// The option is not added if the `slang-test` option `-validate-with-downstream-compiler false`
/// turns it off for all tests, or if the test opts out with `no-downstream-validation`.
static bool _shouldValidateWithDownstreamCompiler(TestContext* context, const TestInput& input)
{
    if (!context->options.downstreamValidation)
        return false;
    if (input.testOptions->commandOptions.containsKey(kNoDownstreamValidationTestOption))
        return false;
    return true;
}

/// Returns true if `slangc` runs the command line of the test and `slang-test` adds
/// `-validate-with-downstream-compiler` to it: a `SIMPLE`, `SIMPLE_EX`, `COMMAND_LINE_SIMPLE` or
/// `COMPILE` test.
///
/// The target of the test must be a target that gets the option by default, and `slang-test` must
/// have the downstream tool for this target. The test does not need to expect the exit code 0: if
/// the compilation fails, `slangc` stops before the validation, and the option has no effect.
static bool _shouldAddDownstreamValidationOption(
    TestContext* context,
    const TestInput& input,
    SlangCompileTarget target)
{
    const String& command = input.testOptions->command;
    if (command != "SIMPLE" && command != "SIMPLE_EX" && command != "COMMAND_LINE_SIMPLE" &&
        command != "COMPILE")
        return false;

    // We add a target to this list when the tests of the target pass with the option, so that the
    // downstream compiler checks all the code that the tests emit. We add the targets one at a
    // time, because many tests emit code that the downstream compiler rejects. The list is a
    // temporary gate: when every target is supported, we remove it.
    switch (target)
    {
    case SLANG_SPIRV:
    case SLANG_SPIRV_ASM:
    case SLANG_CUDA_SOURCE:
    case SLANG_METAL:
    case SLANG_GLSL:
    case SLANG_WGSL:
    case SLANG_HLSL:
    case SLANG_HOST_LLVM_IR:
    case SLANG_SHADER_LLVM_IR:
        break;
    default:
        return false;
    }
    if (!_shouldValidateWithDownstreamCompiler(context, input))
        return false;

    const PassThroughFlags validationFlags =
        _getValidationPassThroughFlags(input.testOptions->args);
    if ((validationFlags & context->availableBackendFlags) == 0)
        return false;

    return true;
}

TestResult runSimpleTest(TestContext* context, TestInput& input)
{
    // need to execute the stand-alone Slang compiler on the file, and compare its output to what we
    // expect
    auto outputStem = input.outputStem;

    CommandLine cmdLine;

    if (input.testOptions->command != "SIMPLE_EX")
    {
        cmdLine.addArg(input.filePath);
    }

    // Enable machine-readable diagnostics if diag option is specified
    // This must come BEFORE other test options so that diagnostics emitted
    // during option parsing are properly formatted
    String diagPrefix;
    if (input.testOptions->getDiagTestPrefix(diagPrefix))
    {
        cmdLine.addArg("-enable-machine-readable-diagnostics");
    }

    // `slangc` reports an error if `-validate-with-downstream-compiler` is given and the downstream
    // tool for the target is missing. A test cannot know which tools the machine has, so we remove
    // the option here when the tool is missing. Only `SIMPLE` tests do this; the test runners that
    // pass the option to `slangc` otherwise get the error.
    const PassThroughFlags validationFlags =
        _getValidationPassThroughFlags(input.testOptions->args);
    const bool removeValidationOption =
        (validationFlags & context->availableBackendFlags) == 0 && validationFlags != 0;

    // See what kind of target it is
    const SlangCompileTarget target = _findTargetInArgs(input.testOptions->args);

    for (auto arg : input.testOptions->args)
    {
        // Filter out slang-test specific options that shouldn't be passed to slangc
        if (arg == kPreserveEmbeddedSourceOption)
            continue;
        if (removeValidationOption && arg == kValidateWithDownstreamCompilerOption)
            continue;
        cmdLine.addArg(arg);
    }
    if (_shouldAddDownstreamValidationOption(context, input, target))
        cmdLine.addArg(kValidateWithDownstreamCompilerOption);
    // A test with `no-downstream-validation` opts out of every validation with a downstream tool,
    // including the SPIR-V validator that `SLANG_RUN_SPIRV_VALIDATION` turns on.
    if (input.testOptions->commandOptions.containsKey(kNoDownstreamValidationTestOption) &&
        (target == SLANG_SPIRV || target == SLANG_SPIRV_ASM))
        cmdLine.addArg(kSkipSPIRVValidationOption);

    // If we can't set up for simple compilation, it's because some external resource isn't
    // available such as NVAPI headers. In that case we just ignore the test.
    if (SLANG_FAILED(_initSlangCompiler(context, cmdLine)))
    {
        return TestResult::Ignored;
    }
    // Keep compiler-based tests on the default optimization level unless a test opts out.
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // If it's executable we run it and use it's output
    if (target == SLANG_HOST_EXECUTABLE)
    {
        ExecuteResult runExeRes;
        if (SLANG_FAILED(_executeBinary(exeRes.standardOutput.getUnownedSlice(), runExeRes)))
        {
            return TestResult::Fail;
        }
        exeRes = runExeRes;
    }

    bool needToRemoveEmbeddedSource =
        ((target == SLANG_SPIRV || target == SLANG_SPIRV_ASM) &&
         input.testOptions->args.indexOf(kPreserveEmbeddedSourceOption) == Index(-1));

    String actualOutput = getOutput(exeRes, needToRemoveEmbeddedSource);

    bool exitCodeMismatch = false;
    if (!_checkExpectedExitCode(context, input, exeRes.resultCode, exitCodeMismatch))
        return TestResult::Fail;

    return _validateOutput(
        context,
        input,
        actualOutput,
        exitCodeMismatch,
        "result code = 0\nstandard error = {\n}\nstandard output = {\n}\n",
        [](auto e, auto a) { return e == a; });
}

TestResult runSimpleLineTest(TestContext* context, TestInput& input)
{
    // need to execute the stand-alone Slang compiler on the file, and compare its output to what we
    // expect
    auto outputStem = input.outputStem;

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    cmdLine.addArg(input.filePath);

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // Parse all the diagnostics so we can extract line numbers
    auto diagnostics = ArtifactDiagnostics::create();
    if (SLANG_FAILED(ParseDiagnosticUtil::parseDiagnostics(
            exeRes.standardError.getUnownedSlice(),
            diagnostics)) ||
        diagnostics->getCount() <= 0)
    {
        // Write out the diagnostics which couldn't be parsed.

        String actualOutputPath = outputStem + ".actual";
        Slang::File::writeAllText(actualOutputPath, exeRes.standardError);

        return TestResult::Fail;
    }

    StringBuilder actualOutput;

    if (diagnostics->getCount() > 0)
    {
        actualOutput << diagnostics->getAt(0)->location.line << "\n";
    }
    else
    {
        actualOutput << "No output diagnostics\n";
    }

    return _validateOutput(context, input, actualOutput, false);
}

TestResult runInterpreterTest(TestContext* context, TestInput& input)
{
    // need to execute the stand-alone Slang compiler on the file, and compare its output to what we
    // expect
    auto outputStem = input.outputStem;

    CommandLine cmdLine;

    const bool useHGVM = input.testOptions->isHGVMInterpreterTest();
    if (useHGVM)
    {
        cmdLine.addArg("-diagnostic-color");
        cmdLine.addArg("never");

        // The test server runs this slangi invocation in the same process as render-test and
        // the unit tests. D3D12 keeps one debug-layer state per process, so the HGVM device
        // follows the same `-enable-debug-layers` setting as their devices.
        if (context->options.enableDebugLayers)
            cmdLine.addArg("-enable-debug-layers");
    }
    else
    {
        // Plain INTERPRET directives exercise the legacy bytecode interpreter. HGVM tests opt in
        // with INTERPRET(hgvm), while slangi itself defaults to HGVM.
        cmdLine.addArg("-legacy");
    }

    List<String> args;

    for (Index i = 0; i < input.testOptions->args.getCount(); i++)
    {
        auto& arg = input.testOptions->args[i];
        if (arg == "-disasm")
            cmdLine.addArg(arg);
        else if (arg == "-entry")
        {
            cmdLine.addArg(arg);
            i++;
            if (i < input.testOptions->args.getCount())
            {
                cmdLine.addArg(input.testOptions->args[i]);
            }
        }
        else
        {
            args.add(arg);
        }
    }

    if (useHGVM)
    {
        // HGVM interpreter tests commonly need compiler options such as an example's include path.
        // `slangi` parses those options before the source file and does not treat trailing options
        // as compile configuration.
        for (auto arg : args)
            cmdLine.addArg(arg);
        cmdLine.addArg(input.filePath);
    }
    else
    {
        cmdLine.addArg(input.filePath);
        for (auto arg : args)
            cmdLine.addArg(arg);
    }

    if (SLANG_FAILED(_initSlangInterpreter(context, cmdLine)))
    {
        return TestResult::Ignored;
    }

    ExecuteResult exeRes;
    SpawnType spawnType = input.spawnType;
    if (useHGVM)
    {
        SpawnType requestedSpawnType = context->getFinalSpawnType(input.spawnType);
        if (requestedSpawnType != SpawnType::UseTestServer &&
            requestedSpawnType != SpawnType::UseFullyIsolatedTestServer)
        {
            // The shared-library slangi entry point does not provide the native HGVM host. Keep
            // the executable as the default while allowing an explicitly selected test server to
            // use its persistent compiler and native HGVM environment.
            spawnType = SpawnType::UseExe;
        }
    }
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    String actualOutput = getOutput(exeRes);

    bool exitCodeMismatch = false;
    if (!_checkExpectedExitCode(context, input, exeRes.resultCode, exitCodeMismatch))
        return TestResult::Fail;

    return _validateOutput(
        context,
        input,
        actualOutput,
        exitCodeMismatch,
        "result code = 0\nstandard error = {\n}\nstandard output = {\n}\n",
        [](auto e, auto a) { return e == a; });
}

/// Runs a scripted debugger session from SEND comments and checks its output with LLVM FileCheck.
/// The CLI owns stdin, so it runs as a subprocess even when other tests use a persistent server.
TestResult runDebuggerTest(TestContext* context, TestInput& input)
{
    auto& reporter = *context->getTestReporter();
    const auto& options = input.testOptions->commandOptions;
    String mode = "CLI", prefix = "CLI", precompile;
    options.tryGetValue("mode", mode);
    options.tryGetValue("prefix", prefix);
    bool useBytecode = options.tryGetValue("precompile", precompile);
    if ((mode != "CLI" && mode != "DAP") || !prefix.getLength() ||
        (useBytecode &&
         (precompile.getLength() != 1 || precompile[0] < '0' || precompile[0] > '3')))
    {
        reporter.message(
            TestMessageType::RunError,
            "DEBUGGER requires mode=CLI|DAP, a nonempty prefix, and optional precompile=0|1|2|3");
        return TestResult::Fail;
    }
    String source, error;
    List<String> commands;
    const bool hasScript = SLANG_SUCCEEDED(File::readAllText(input.filePath, source)) &&
                           SLANG_SUCCEEDED(collectDebuggerCommands(
                               source,
                               input.filePath,
                               prefix,
                               commands,
                               error,
                               mode == "DAP"));
    if (context->isCollectingRequirements())
    {
        // The session runs the program on HGVM, like an INTERPRET(hgvm) line, so the test needs
        // the device that HGVM creates. A CLI session passes the arguments of the test line to
        // `slangi`, so `-api <name>` among them selects the API. A DAP session starts the adapter
        // without them, and the launch request of the script selects the API.
        const String apiName = mode == "DAP" ? findDebuggerDAPLaunchApi(commands)
                                             : _getSlangiApiName(input.testOptions->args);
        _addHGVMDeviceRequirement(apiName.getUnownedSlice(), context->getTestRequirements());
        return TestResult::Pass;
    }
    if (!hasScript)
    {
        reporter.messageFormat(
            TestMessageType::RunError,
            "Failed to read debugger script '%s': %s",
            input.filePath.getBuffer(),
            error.getBuffer());
        return TestResult::Fail;
    }

    TestOptions checkOptions = *input.testOptions;
    checkOptions.commandOptions.set("filecheck", prefix + "-CHECK");
    TestInput checkInput = input;
    checkInput.testOptions = &checkOptions;
    String programPath = input.filePath;
    if (useBytecode)
    {
        programPath = input.outputStem + ".debugger.hgbc";
        CommandLine compiler;
        _initSlangCompiler(context, compiler);
        compiler.addArg(input.filePath);
        compiler.addArg("-target");
        compiler.addArg("hgbc");
        compiler.addArg("-g" + precompile);
        compiler.addArg("-o");
        compiler.addArg(programPath);
        // Entry selection and import paths apply to both source and precompiled sessions.
        String entry = "main";
        for (Index i = 0; i < input.testOptions->args.getCount(); ++i)
        {
            const auto& arg = input.testOptions->args[i];
            if (arg == "-entry" && i + 1 < input.testOptions->args.getCount())
                entry = input.testOptions->args[++i];
            else if (arg == "-I" && i + 1 < input.testOptions->args.getCount())
            {
                compiler.addArg(arg);
                compiler.addArg(input.testOptions->args[++i]);
            }
            else if (arg.startsWith("-I"))
                compiler.addArg(arg);
        }
        compiler.addArg("-entry");
        compiler.addArg(entry);
        ExecuteResult compiled;
        compiled.init();
        auto code = spawnAndWait(context, input.outputStem, input.spawnType, compiler, compiled);
        if (code != ToolReturnCode::Success)
        {
            File::remove(programPath);
            reporter.message(TestMessageType::RunError, "Failed to compile debugger input");
            return _validateOutput(context, checkInput, getOutput(compiled), true);
        }
    }

    CommandLine debugger;
    _initSlangInterpreter(context, debugger);
    debugger.addArg(mode == "DAP" ? "-dap" : "-debug");
    if (mode == "CLI")
    {
        debugger.addArg("-diagnostic-color");
        debugger.addArg("never");
        for (const auto& arg : input.testOptions->args)
            debugger.addArg(arg);
        debugger.addArg(programPath);
    }
    if (context->options.verbosity == VerbosityLevel::Verbose)
        reporter.message(TestMessageType::Info, debugger.toString().getBuffer());
    ExecuteResult result;
    SlangResult status =
        mode == "DAP"
            ? runDebuggerDAP(
                  debugger,
                  commands,
                  programPath,
                  context->connectionTimeOutInMs,
                  result,
                  error)
            : runDebuggerCLI(debugger, commands, context->connectionTimeOutInMs, result, error);
    if (useBytecode)
        File::remove(programPath);
    if (SLANG_FAILED(status))
        reporter.message(TestMessageType::RunError, error.getBuffer());
    bool failed = SLANG_FAILED(status) || result.resultCode != 0;
    return _validateOutput(context, checkInput, getOutput(result), failed);
}

TestResult runDispatcherTest(TestContext* context, TestInput& input)
{
    auto outputStem = input.outputStem;

    CommandLine cmdLine;

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    if (SLANG_FAILED(_initSlangDispatcher(context, cmdLine)))
    {
        return TestResult::Ignored;
    }

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, SpawnType::UseExe, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    String actualOutput = getOutput(exeRes);

    return _validateOutput(
        context,
        input,
        actualOutput,
        false,
        "result code = 0\nstandard error = {\n}\nstandard output = {\n}\n",
        [](auto e, auto a) { return e == a; });
}

/// Runs a suite-owned command and reports its exit status, with optional FileCheck assertions.
/// For example, EXTERNAL(tool=python) lets an external suite test its asset exporter alongside
/// its Slang programs. Executables are configured by -test-tool, found in -bindir, or on PATH.
TestResult runExternalTest(TestContext* context, TestInput& input)
{
    String tool;
    if (!input.testOptions->commandOptions.tryGetValue("tool", tool) || !tool.getLength())
    {
        context->getTestReporter()->message(
            TestMessageType::RunError,
            "EXTERNAL requires a nonempty tool option");
        return TestResult::Fail;
    }
    if (context->isCollectingRequirements())
        return TestResult::Pass;

    String executable;
    if (!context->options.testTools.tryGetValue(tool, executable))
    {
        executable = Path::combine(context->options.binDir, tool + Process::getExecutableSuffix());
        if (!File::exists(executable))
            executable = tool;
    }
    CommandLine cmdLine;
    cmdLine.setExecutableLocation(ExecutableLocation(executable));
    auto escapeHandler = StringEscapeUtil::getHandler(StringEscapeUtil::Style::Space);
    for (const auto& arg : input.testOptions->args)
    {
        // Test directives retain shell quoting; the process API expects individual raw arguments.
        StringBuilder unescaped;
        if (SLANG_FAILED(StringEscapeUtil::unescapeShellLike(
                escapeHandler,
                arg.getUnownedSlice(),
                unescaped)))
            return TestResult::Fail;
        cmdLine.addArg(unescaped.produceString());
    }
    ExecuteResult result;
    if (SLANG_FAILED(spawnAndWaitExe(context, input.outputStem, cmdLine, result)))
        return TestResult::Fail;
    if (result.resultCode != 0)
    {
        context->getTestReporter()->message(TestMessageType::TestFailure, getOutput(result));
        return TestResult::Fail;
    }
    String prefix;
    if (input.testOptions->getFileCheckPrefix(prefix))
        return _fileCheckTest(*context, input.filePath, prefix, getOutput(result));
    return TestResult::Pass;
}

TestResult runCompile(TestContext* context, TestInput& input)
{
    auto outputStem = input.outputStem;

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    StringEscapeHandler* escapeHandler =
        StringEscapeUtil::getHandler(StringEscapeUtil::Style::Space);

    for (auto arg : input.testOptions->args)
    {
        // If unescaping is needed, do it
        if (StringEscapeUtil::isUnescapeShellLikeNeeded(escapeHandler, arg.getUnownedSlice()))
        {
            StringBuilder buf;
            StringEscapeUtil::unescapeShellLike(escapeHandler, arg.getUnownedSlice(), buf);
            cmdLine.addArg(buf.produceString());
        }
        else
        {
            cmdLine.addArg(arg);
        }
    }
    const SlangCompileTarget compileTarget = _findTargetInArgs(input.testOptions->args);
    if (_shouldAddDownstreamValidationOption(context, input, compileTarget))
        cmdLine.addArg(kValidateWithDownstreamCompilerOption);
    if (input.testOptions->commandOptions.containsKey(kNoDownstreamValidationTestOption) &&
        (compileTarget == SLANG_SPIRV || compileTarget == SLANG_SPIRV_ASM))
        cmdLine.addArg(kSkipSPIRVValidationOption);
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    if (exeRes.resultCode != 0)
    {
        auto reporter = context->getTestReporter();
        if (reporter)
        {
            auto output = getOutput(exeRes);
            reporter->message(TestMessageType::TestFailure, output);
        }

        return TestResult::Fail;
    }

    return TestResult::Pass;
}

TestResult runCompileTarget(TestContext* context, TestInput& input)
{
    auto outputStem = input.outputStem;

    CommandLine cmdLine;
    cmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "render-test"));
    cmdLine.addArg(input.filePath);
    _addRenderTestOptions(context->options, cmdLine, input.testOptions->allowsDeviceCache());

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    cmdLine.addArg("-compile-only");
    SlangTest::addDefaultRenderTestSlangOptimization(
        cmdLine,
        context->options.defaultOptimizationLevel);
    SlangTest::addExtraRenderTestSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    if (exeRes.resultCode != 0)
    {
        auto reporter = context->getTestReporter();
        if (reporter)
        {
            auto output = getOutput(exeRes);
            reporter->message(TestMessageType::TestFailure, output);
        }

        return TestResult::Fail;
    }

    return TestResult::Pass;
}

TestResult runSimpleCompareCommandLineTest(TestContext* context, TestInput& input)
{
    TestInput workInput(input);
    // Use the original files input to compare with
    workInput.outputStem = input.filePath;
    // Force to using exes
    workInput.spawnType = SpawnType::UseExe;

    return runSimpleTest(context, workInput);
}

static SlangResult _parseJSON(
    const UnownedStringSlice& slice,
    DiagnosticSink* sink,
    JSONContainer* container,
    JSONValue& outValue)
{
    SourceManager* sourceManager = sink->getSourceManager();

    SourceFile* sourceFile =
        sourceManager->createSourceFileWithString(PathInfo::makeUnknown(), slice);
    SourceView* sourceView = sourceManager->createSourceView(sourceFile, nullptr, SourceLoc());

    JSONLexer lexer;
    lexer.init(sourceView, sink);

    JSONBuilder builder(container);

    JSONParser parser;
    SLANG_RETURN_ON_FAIL(parser.parse(&lexer, sourceView, &builder, sink));

    outValue = builder.getRootValue();
    return SLANG_OK;
}

TestResult runReflectionTest(TestContext* context, TestInput& input)
{
    const auto& options = context->options;
    const auto& filePath = input.filePath;
    auto& outputStem = input.outputStem;

    bool isCPUTest = input.testOptions->command.startsWith("CPU_");

    CommandLine cmdLine;

    cmdLine.setExecutableLocation(ExecutableLocation(options.binDir, "slang-reflection-test"));
    cmdLine.addArg(filePath);

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    String actualOutput = getOutput(exeRes);

    if (isCPUTest)
    {
#if SLANG_PTR_IS_32
        outputStem.append(".32");
#else
        outputStem.append(".64");
#endif
    }

    // Extrac the stand
    ParseDiagnosticUtil::OutputInfo outputInfo;
    if (SLANG_SUCCEEDED(
            ParseDiagnosticUtil::parseOutputInfo(actualOutput.getUnownedSlice(), outputInfo)))
    {
        const auto toolReturnCode = ToolReturnCode(outputInfo.resultCode);

        // The output should be JSON.
        // Parse it to check that it is valid json
        if (toolReturnCode == ToolReturnCode::Success)
        {
            SourceManager sourceManager;
            sourceManager.initialize(nullptr, nullptr);

            JSONContainer container(&sourceManager);

            DiagnosticSink sink;
            sink.init(&sourceManager, nullptr);

            JSONValue value;
            if (SLANG_FAILED(
                    _parseJSON(outputInfo.stdOut.getUnownedSlice(), &sink, &container, value)))
            {
                // Unable to parse as JSON

                context->getTestReporter()->messageFormat(
                    TestMessageType::RunError,
                    "Unable to parse reflection JSON '%s'\n",
                    input.outputStem.getBuffer());

                String actualOutputPath = input.outputStem + ".actual";
                Slang::File::writeAllText(actualOutputPath, actualOutput);
                return TestResult::Fail;
            }
        }
    }

    bool exitCodeMismatch = false;
    if (!_checkExpectedExitCode(context, input, exeRes.resultCode, exitCodeMismatch))
        return TestResult::Fail;

    return _validateOutput(context, input, actualOutput, exitCodeMismatch);
}

static String _calcSummary(IArtifactDiagnostics* inDiagnostics)
{
    auto diagnostics = cloneInterface(inDiagnostics);

    // We only want to analyze errors for now
    diagnostics->removeBySeverity(ArtifactDiagnostic::Severity::Info);
    diagnostics->removeBySeverity(ArtifactDiagnostic::Severity::Warning);

    ComPtr<ISlangBlob> summary;
    diagnostics->calcSimplifiedSummary(summary.writeRef());

    return StringUtil::getString(summary);
}

static TestResult runCPPCompilerCompile(TestContext* context, TestInput& input)
{
    IDownstreamCompiler* compiler = context->getDefaultCompiler(SLANG_SOURCE_LANGUAGE_CPP);
    if (!compiler)
    {
        return TestResult::Ignored;
    }

    // need to execute the stand-alone Slang compiler on the file, and compare its output to what we
    // expect

    auto outputStem = input.outputStem;

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    cmdLine.addArg(input.filePath);
    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // Dump out what happened
    {
        String actualOutputPath = outputStem + ".actual";
        Slang::File::writeAllText(actualOutputPath, getOutput(exeRes));
    }

    if (exeRes.resultCode != 0)
    {
        return TestResult::Fail;
    }

    return TestResult::Pass;
}

static TestResult runCPPCompilerSharedLibrary(TestContext* context, TestInput& input)
{
    IDownstreamCompiler* compiler = context->getDefaultCompiler(SLANG_SOURCE_LANGUAGE_CPP);
    if (!compiler)
    {
        std::lock_guard<std::mutex> lock(context->mutex);
        return TestResult::Ignored;
    }

    // If we are just collecting requirements, say it passed
    if (context->isCollectingRequirements())
    {
        context->getTestRequirements()->addUsedBackEnd(SLANG_PASS_THROUGH_GENERIC_C_CPP);
        return TestResult::Pass;
    }

    auto outputStem = input.outputStem;
    auto filePath = input.filePath;

    String actualOutputPath = outputStem + ".actual";
    File::remove(actualOutputPath);

    // Make the module name the same as the source file
    String modulePath = _calcModulePath(input);
    String ext = Path::getPathExt(filePath);

    // Remove the binary..
    String sharedLibraryPath = SharedLibrary::calcPlatformPath(modulePath.getUnownedSlice());
    File::remove(sharedLibraryPath);

    // Set up the compilation options
    DownstreamCompileOptions options;

    options.sourceLanguage = (ext == "c") ? SLANG_SOURCE_LANGUAGE_C : SLANG_SOURCE_LANGUAGE_CPP;

    // Build a shared library
    options.targetType = SLANG_SHADER_SHARED_LIBRARY;

    auto helper = DefaultArtifactHelper::getSingleton();

    // Compile this source
    ComPtr<IArtifact> sourceArtifact;

    // If set, we store the artifact in memory without a name.
    bool checkMemory = false;
    if (checkMemory)
    {
        helper->createArtifact(
            ArtifactDescUtil::makeDescForSourceLanguage(options.sourceLanguage),
            "",
            sourceArtifact.writeRef());

        ComPtr<IOSFileArtifactRepresentation> fileRep;
        // Let's just add a blob with the contents
        helper->createOSFileArtifactRepresentation(
            IOSFileArtifactRepresentation::Kind::Reference,
            asCharSlice(filePath.getUnownedSlice()),
            nullptr,
            fileRep.writeRef());

        ComPtr<ICastable> castable;
        fileRep->createRepresentation(ISlangBlob::getTypeGuid(), castable.writeRef());

        sourceArtifact->addRepresentation(castable);
    }
    else
    {
        helper->createOSFileArtifact(
            ArtifactDescUtil::makeDescForSourceLanguage(options.sourceLanguage),
            asCharSlice(filePath.getUnownedSlice()),
            sourceArtifact.writeRef());
    }

    TerminatedCharSlice includePaths[] = {TerminatedCharSlice(".")};

    options.sourceArtifacts = makeSlice(sourceArtifact.readRef(), 1);
    options.includePaths = makeSlice(includePaths, SLANG_COUNT_OF(includePaths));
    options.modulePath = SliceUtil::asTerminatedCharSlice(modulePath);

    ComPtr<IArtifact> artifact;
    const SlangResult compileRes = compiler->compile(options, artifact.writeRef());

    auto diagnostics =
        artifact ? findAssociatedRepresentation<IArtifactDiagnostics>(artifact) : nullptr;

    if (SLANG_FAILED(compileRes) || (diagnostics && SLANG_FAILED(diagnostics->getResult())))
    {
        // Compilation failed
        String actualOutput = diagnostics ? _calcSummary(diagnostics) : String("Compile: Error\n");

        // Write the output
        Slang::File::writeAllText(actualOutputPath, actualOutput);

        // Check that they are the same
        {
            // Read the expected
            String expectedOutput;

            String expectedOutputPath = outputStem + ".expected";
            Slang::File::readAllText(expectedOutputPath, expectedOutput);

            // Compare if they are the same
            if (!StringUtil::areLinesEqual(
                    actualOutput.getUnownedSlice(),
                    expectedOutput.getUnownedSlice()))
            {
                context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
                return TestResult::Fail;
            }
        }
    }
    else
    {
        SharedLibrary::Handle handle;
        if (SLANG_FAILED(
                SharedLibrary::loadWithPlatformPath(sharedLibraryPath.getBuffer(), handle)))
        {
            return TestResult::Fail;
        }

        const int inValue = 10;
        const char inBuffer[] = "Hello World!";

        char buffer[128] = "";
        int value = 0;

        typedef int (*TestFunc)(int intValue, const char* textValue, char* outTextValue);

        // We could capture output if we passed in a ISlangWriter - but for that to work we'd need a
        TestFunc testFunc = (TestFunc)SharedLibrary::findSymbolAddressByName(handle, "test");
        if (testFunc)
        {
            value = testFunc(inValue, inBuffer, buffer);
        }
        else
        {
            printf("Unable to access 'test' function\n");
        }

        SharedLibrary::unload(handle);

        if (!(inValue == value && strcmp(inBuffer, buffer) == 0))
        {
            return TestResult::Fail;
        }
    }

    return TestResult::Pass;
}

static TestResult runCPPCompilerExecute(TestContext* context, TestInput& input)
{
    IDownstreamCompiler* compiler = context->getDefaultCompiler(SLANG_SOURCE_LANGUAGE_CPP);
    if (!compiler)
    {
        return TestResult::Ignored;
    }

    // If we are just collecting requirements, say it passed
    if (context->isCollectingRequirements())
    {
        std::lock_guard<std::mutex> lock(context->mutex);
        context->getTestRequirements()->addUsedBackEnd(SLANG_PASS_THROUGH_GENERIC_C_CPP);
        return TestResult::Pass;
    }

    auto filePath = input.filePath;
    auto outputStem = input.outputStem;

    String actualOutputPath = outputStem + ".actual";
    File::remove(actualOutputPath);

    // Make the module name the same as the source file
    String ext = Path::getPathExt(filePath);
    String modulePath = _calcModulePath(input);

    // Remove the binary..
    String moduleExePath;
    {
        StringBuilder buf;
        buf << modulePath;
        buf << Process::getExecutableSuffix();
        moduleExePath = buf;
    }

    // Remove the exe if it exists
    File::remove(moduleExePath);

    // Set up the compilation options
    DownstreamCompileOptions options;

    options.sourceLanguage = (ext == "c") ? SLANG_SOURCE_LANGUAGE_C : SLANG_SOURCE_LANGUAGE_CPP;

    TerminatedCharSlice filePaths[] = {SliceUtil::asTerminatedCharSlice(filePath)};

    auto helper = DefaultArtifactHelper::getSingleton();

    ComPtr<IArtifact> sourceArtifact;
    helper->createOSFileArtifact(
        ArtifactDescUtil::makeDescForSourceLanguage(options.sourceLanguage),
        asCharSlice(filePath.getUnownedSlice()),
        sourceArtifact.writeRef());

    // Compile this source
    options.sourceArtifacts = makeSlice(sourceArtifact.readRef(), 1);
    options.modulePath = SliceUtil::asTerminatedCharSlice(modulePath);

    ComPtr<IArtifact> artifact;
    SlangResult compileResult = compiler->compile(options, artifact.writeRef());

    String actualOutput;

    // Check if artifact is valid before trying to find diagnostics
    auto diagnostics =
        artifact ? findAssociatedRepresentation<IArtifactDiagnostics>(artifact) : nullptr;

    // If the actual compilation failed, then the output will be the summary
    if (SLANG_FAILED(compileResult) || (diagnostics && SLANG_FAILED(diagnostics->getResult())))
    {
        // Generate summary from diagnostics if available
        if (diagnostics)
        {
            actualOutput = _calcSummary(diagnostics);
        }
        else
        {
            // No diagnostics available, but compile failed
            actualOutput = "Compile: Error\n";
        }
    }
    else
    {
        // Execute the binary and see what we get
        CommandLine cmdLine;

        ExecutableLocation exe;
        exe.setPath(moduleExePath);

        cmdLine.setExecutableLocation(exe);

        ExecuteResult exeRes;
        if (SLANG_FAILED(ProcessUtil::execute(cmdLine, exeRes)))
        {
            return TestResult::Fail;
        }

        // Write the output, and compare to expected
        actualOutput = getOutput(exeRes);
    }

    // Write the output
    Slang::File::writeAllText(actualOutputPath, actualOutput);

    // Check that they are the same
    {
        // Read the expected
        String expectedOutput;

        String expectedOutputPath = outputStem + ".expected";
        Slang::File::readAllText(expectedOutputPath, expectedOutput);

        // Compare if they are the same
        if (!StringUtil::areLinesEqual(
                actualOutput.getUnownedSlice(),
                expectedOutput.getUnownedSlice()))
        {
            context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
            return TestResult::Fail;
        }
    }

    return TestResult::Pass;
}

// Returns TestResult::Ignored if we don't have the capability to run the passthrough compiler
// Returns TestResult::Fail if we can't write the expected output debug file
// Otherwise return TestResult::Pass and if we are not just collecting
// requirements, writes the output into the `expectedOutput` parameter
static TestResult generateExpectedOutput(
    TestContext* const context,
    const TestInput& input,
    String& expectedOutput)
{
    auto filePath = input.filePath;
    auto outputStem = input.outputStem;

    CommandLine expectedCmdLine;

    _initSlangCompiler(context, expectedCmdLine);

    const auto& args = input.testOptions->args;

    const Index targetIndex = args.indexOf("-target");
    if (targetIndex != Index(-1) && targetIndex + 1 < args.getCount())
    {
        const SlangCompileTarget target =
            TypeTextUtil::findCompileTargetFromName(args[targetIndex + 1].getUnownedSlice());

        // Check the session supports it. If not we ignore it
        if (SLANG_FAILED(context->getSession()->checkCompileTargetSupport(target)))
        {
            return TestResult::Ignored;
        }

        switch (target)
        {
        case SLANG_DXIL:
        case SLANG_DXIL_ASM:
            {
                expectedCmdLine.addArg(filePath + ".hlsl");
                expectedCmdLine.addArg("-pass-through");
                expectedCmdLine.addArg("dxc");
                break;
            }
        case SLANG_DXBC:
        case SLANG_DXBC_ASM:
            {
                expectedCmdLine.addArg(filePath + ".hlsl");
                expectedCmdLine.addArg("-pass-through");
                expectedCmdLine.addArg("fxc");
                break;
            }
        default:
            {
                expectedCmdLine.addArg(filePath + ".glsl");
                expectedCmdLine.addArg("-emit-spirv-via-glsl");
                expectedCmdLine.addArg("-pass-through");
                expectedCmdLine.addArg("glslang");
                break;
            }
        }
    }

    for (auto arg : args)
    {
        expectedCmdLine.addArg(arg);
    }
    SlangTest::addDefaultSlangOptimization(
        expectedCmdLine,
        context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(expectedCmdLine, context->options.extraSlangArgs);

    ExecuteResult expectedExeRes;
    TEST_RETURN_ON_DONE(
        spawnAndWait(context, outputStem, input.spawnType, expectedCmdLine, expectedExeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    expectedOutput = getOutput(expectedExeRes);
    String expectedOutputPath = outputStem + ".expected";

    if (SLANG_FAILED(Slang::File::writeAllText(expectedOutputPath, expectedOutput)))
    {
        context->getTestReporter()->messageFormat(
            TestMessageType::TestFailure,
            "Failed to write test expected output to %s",
            expectedOutputPath.getBuffer());
        return TestResult::Fail;
    }

    return TestResult::Pass;
}

// Returns TestResult::Fail if compilation fails
// Otherwise return TestResult::Pass and if we are not just collecting
// requirements, writes the output into the `expectedOutput` parameter
TestResult generateActualOutput(
    TestContext* const context,
    const TestInput& input,
    String& actualOutput)
{
    auto filePath = input.filePath;

    CommandLine actualCmdLine;
    _initSlangCompiler(context, actualCmdLine);
    actualCmdLine.addArg(filePath);
    actualCmdLine.addArg("-emit-spirv-via-glsl");

    const auto& args = input.testOptions->args;

    for (auto arg : input.testOptions->args)
    {
        actualCmdLine.addArg(arg);
    }
    SlangTest::addDefaultSlangOptimization(
        actualCmdLine,
        context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(actualCmdLine, context->options.extraSlangArgs);

    ExecuteResult actualExeRes;
    TEST_RETURN_ON_DONE(
        spawnAndWait(context, input.outputStem, input.spawnType, actualCmdLine, actualExeRes));

    // Early out if we're just collecting requirements
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    actualOutput = getOutput(actualExeRes);

    // Always fail if the compilation produced a failure, just
    // to catch situations where, e.g., command-line options parsing
    // caused the same error in both the Slang and glslang cases.
    //
    if (actualExeRes.resultCode != 0)
    {
        return TestResult::Fail;
    }

    return TestResult::Pass;
}

TestResult runCrossCompilerTest(TestContext* context, TestInput& input)
{
    // Need to execute the stand-alone Slang compiler on the file
    // then on the same file + `.glsl` and compare output
    //
    // Or, in the case of a filecheck test, instead of comparing against the
    // +".glsl" version, we run some filecheck rules on it

    String fileCheckPrefix;
    const bool isFileCheckTest = input.testOptions->getFileCheckPrefix(fileCheckPrefix);

    String actualOutput;
    if (TestResult r = generateActualOutput(context, input, actualOutput); r != TestResult::Pass)
    {
        return r;
    }

    // Only generate the expected output if this is a comparison against some
    // known-good glsl/hlsl input
    String expectedOutput;
    if (!isFileCheckTest)
    {
        if (TestResult r = generateExpectedOutput(context, input, expectedOutput);
            r != TestResult::Pass)
        {
            return r;
        }
    }

    // Early out if we're just collecting requirements
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    TestResult result = TestResult::Pass;

    if (isFileCheckTest)
    {
        result = _fileCheckTest(*context, input.filePath, fileCheckPrefix, actualOutput);
        // TODO: It might be a good idea to sanity check any expected output
        // source files against the filecheck rules if they're applicable.
        //
        // Something like:
        // fileCheckTest(context, prefix="HLSL", input, filePath + ".hlsl");
    }
    else
    {
        if (!StringUtil::areLinesEqual(
                actualOutput.getUnownedSlice(),
                expectedOutput.getUnownedSlice()))
        {
            result = TestResult::Fail;
            context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);
        }
    }

    // If the test failed, then we write the actual output to a file
    // so that we can easily inspect it from the command line and
    // diagnose the problem.
    if (result == TestResult::Fail)
    {
        String actualOutputPath = input.outputStem + ".actual";
        Slang::File::writeAllText(actualOutputPath, actualOutput);
    }

    return result;
}

TestResult generateHLSLBaseline(
    TestContext* context,
    TestInput& input,
    char const* targetFormat,
    char const* passThroughName)
{
    auto filePath999 = input.filePath;
    auto outputStem = input.outputStem;

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    cmdLine.addArg(filePath999);

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    cmdLine.addArg("-target");
    cmdLine.addArg(targetFormat);
    cmdLine.addArg("-pass-through");
    cmdLine.addArg(passThroughName);
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    String expectedOutput = getOutput(exeRes);
    String expectedOutputPath = outputStem + ".expected";

    if (SLANG_FAILED(Slang::File::writeAllText(expectedOutputPath, expectedOutput)))
    {
        return TestResult::Fail;
    }

    return TestResult::Pass;
}

TestResult generateHLSLBaseline(TestContext* context, TestInput& input)
{
    return generateHLSLBaseline(context, input, "dxbc-assembly", "fxc");
}

static TestResult _runHLSLComparisonTest(
    TestContext* context,
    TestInput& input,
    char const* targetFormat,
    char const* passThroughName)
{
    auto filePath999 = input.filePath;
    auto outputStem = input.outputStem;

    // We will use the Microsoft compiler to generate out expected output here
    String expectedOutputPath = outputStem + ".expected";

    // Generate the expected output using standard HLSL compiler
    generateHLSLBaseline(context, input, targetFormat, passThroughName);

    // need to execute the stand-alone Slang compiler on the file, and compare its output to what we
    // expect

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    cmdLine.addArg(filePath999);

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    // TODO: The compiler should probably define this automatically...
    cmdLine.addArg("-D");
    cmdLine.addArg("__SLANG__");

    cmdLine.addArg("-target");
    cmdLine.addArg(targetFormat);
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // We ignore output to stdout, and only worry about what the compiler
    // wrote to stderr.

    ExecuteResult::ResultCode resultCode = exeRes.resultCode;

    String standardOutput = exeRes.standardOutput;
    String standardError = exeRes.standardError;
    String debugLayer = exeRes.debugLayer;

    // We construct a single output string that captures the results
    StringBuilder actualOutputBuilder;
    actualOutputBuilder.append("result code = ");
    actualOutputBuilder.append(resultCode);
    actualOutputBuilder.append("\nstandard error = {\n");
    actualOutputBuilder.append(standardError);
    actualOutputBuilder.append("}\nstandard output = {\n");
    actualOutputBuilder.append(standardOutput);
    actualOutputBuilder.append("}\n");
    if (debugLayer.getLength() > 0)
    {
        actualOutputBuilder.append("debug layer = {\n");
        actualOutputBuilder.append(debugLayer);
        actualOutputBuilder.append("}\n");
    }

    String actualOutput = actualOutputBuilder.produceString();

    // Always fail if the compilation produced a failure, just
    // to catch situations where, e.g., command-line options parsing
    // caused the same error in both the Slang and fxc cases.
    return _validateOutput(context, input, actualOutput, resultCode != 0);
}

static TestResult runDXBCComparisonTest(TestContext* context, TestInput& input)
{
    return _runHLSLComparisonTest(context, input, "dxbc-assembly", "fxc");
}

static TestResult runDXILComparisonTest(TestContext* context, TestInput& input)
{
    return _runHLSLComparisonTest(context, input, "dxil-assembly", "dxc");
}

TestResult doGLSLComparisonTestRun(
    TestContext* context,
    TestInput& input,
    char const* langDefine,
    char const* passThrough,
    char const* outputKind,
    String* outOutput)
{
    auto filePath999 = input.filePath;
    auto outputStem = input.outputStem;

    CommandLine cmdLine;
    _initSlangCompiler(context, cmdLine);

    cmdLine.addArg(filePath999);

    if (langDefine)
    {
        cmdLine.addArg("-D");
        cmdLine.addArg(langDefine);
    }

    if (passThrough)
    {
        cmdLine.addArg("-pass-through");
        cmdLine.addArg(passThrough);
    }

    cmdLine.addArg("-target");
    cmdLine.addArg("spirv-assembly");

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }
    SlangTest::addDefaultSlangOptimization(cmdLine, context->options.defaultOptimizationLevel);
    SlangTest::addExtraSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    ExecuteResult::ResultCode resultCode = exeRes.resultCode;

    String standardOuptut = exeRes.standardOutput;
    String standardError = exeRes.standardError;
    String debugLayer = exeRes.debugLayer;

    // We construct a single output string that captures the results
    StringBuilder outputBuilder;
    outputBuilder.append("result code = ");
    outputBuilder.append(resultCode);
    outputBuilder.append("\nstandard error = {\n");
    outputBuilder.append(standardError);
    outputBuilder.append("}\nstandard output = {\n");
    outputBuilder.append(standardOuptut);
    outputBuilder.append("}\n");
    if (debugLayer.getLength() > 0)
    {
        outputBuilder.append("debug layer = {\n");
        outputBuilder.append(debugLayer);
        outputBuilder.append("}\n");
    }

    String outputPath = outputStem + outputKind;
    String output = outputBuilder.produceString();

    *outOutput = output;

    return TestResult::Pass;
}

TestResult runGLSLComparisonTest(TestContext* context, TestInput& input)
{
    auto filePath999 = input.filePath;
    auto outputStem = input.outputStem;

    String expectedOutput;
    String actualOutput;

    TestResult hlslResult = doGLSLComparisonTestRun(
        context,
        input,
        "__GLSL__",
        "glslang",
        ".expected",
        &expectedOutput);
    TestResult slangResult =
        doGLSLComparisonTestRun(context, input, "__SLANG__", nullptr, ".actual", &actualOutput);

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // If either is ignored, the whole test is
    if (hlslResult == TestResult::Ignored || slangResult == TestResult::Ignored)
    {
        return TestResult::Ignored;
    }

    Slang::File::writeAllText(outputStem + ".expected", expectedOutput);
    Slang::File::writeAllText(outputStem + ".actual", actualOutput);

    if (hlslResult == TestResult::Fail)
        return TestResult::Fail;
    if (slangResult == TestResult::Fail)
        return TestResult::Fail;

    if (!StringUtil::areLinesEqual(
            actualOutput.getUnownedSlice(),
            expectedOutput.getUnownedSlice()))
    {
        context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);

        return TestResult::Fail;
    }

    return TestResult::Pass;
}

static void _addRenderTestOptions(
    const Options& options,
    CommandLine& ioCmdLine,
    bool allowCacheRHI)
{
    if (!options.emitSPIRVDirectly)
    {
        ioCmdLine.addArg("-emit-spirv-via-glsl");
    }

    for (auto capability : options.capabilities)
    {
        ioCmdLine.addArg("-capability");
        ioCmdLine.addArg(capability);
    }

    if (options.enableDebugLayers)
    {
        ioCmdLine.addArg("-enable-debug-layers");
    }

    if (allowCacheRHI && options.cacheRhiDevice)
    {
        ioCmdLine.addArg("-cache-rhi-device");
    }
}

static SlangResult _extractProfileTime(const UnownedStringSlice& text, double& timeOut)
{
    // Need to find the profile figure..
    LineParser parser(text);

    const auto lineStart = UnownedStringSlice::fromLiteral("profile-time=");
    for (auto line : parser)
    {
        if (line.startsWith(lineStart))
        {
            UnownedStringSlice remaining(line.begin() + lineStart.getLength(), line.end());
            remaining.trim();

            timeOut = stringToDouble(String(remaining));
            return SLANG_OK;
        }
    }

    return SLANG_FAIL;
}

TestResult runPerformanceProfile(TestContext* context, TestInput& input)
{
    auto outputStem = input.outputStem;

    CommandLine cmdLine;

    cmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "render-test"));

    cmdLine.addArg(input.filePath);
    cmdLine.addArg("-performance-profile");

    _addRenderTestOptions(context->options, cmdLine, input.testOptions->allowsDeviceCache());

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }
    SlangTest::addDefaultRenderTestSlangOptimization(
        cmdLine,
        context->options.defaultOptimizationLevel);
    SlangTest::addExtraRenderTestSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));
    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    auto actualOutput = getOutput(exeRes);

    double time;
    if (SLANG_FAILED(_extractProfileTime(actualOutput.getUnownedSlice(), time)))
    {
        return TestResult::Fail;
    }

    context->getTestReporter()->addExecutionTime(time);

    return TestResult::Pass;
}


static double _textToDouble(const UnownedStringSlice& slice)
{
    Index size = Index(slice.getLength());
    // We have to zero terminate to be able to use atof
    const Index maxSize = 80;
    char buffer[maxSize + 1];

    size = (size > maxSize) ? maxSize : size;

    memcpy(buffer, slice.begin(), size);
    buffer[size] = 0;

    return atof(buffer);
}

static void _calcLines(const UnownedStringSlice& slice, List<UnownedStringSlice>& outLines)
{
    StringUtil::calcLines(slice, outLines);

    // Remove any trailing empty lines
    while (outLines.getCount())
    {
        if (outLines.getLast().trim() == UnownedStringSlice())
        {
            outLines.removeLast();
        }
        else
        {
            break;
        }
    }
}

static SlangResult _compareWithType(
    const UnownedStringSlice& actual,
    const UnownedStringSlice& ref,
    double differenceThreshold = 0.0001)
{
    typedef slang::TypeReflection::ScalarType ScalarType;

    ScalarType scalarType = ScalarType::None;

    // We just do straight comparison if there is no type

    List<UnownedStringSlice> linesActual, linesRef;

    _calcLines(actual, linesActual);
    _calcLines(ref, linesRef);

    // If there are more lines in actual, we just ignore them, to keep same behavior as before
    if (linesRef.getCount() < linesActual.getCount())
    {
        linesActual.setCount(linesRef.getCount());
    }

    if (linesActual.getCount() != linesRef.getCount())
    {
        return SLANG_FAIL;
    }

    for (Index i = 0; i < linesActual.getCount(); ++i)
    {
        const UnownedStringSlice lineActual = linesActual[i];
        const UnownedStringSlice lineRef = linesRef[i];

        if (lineActual.startsWith(UnownedStringSlice::fromLiteral("type:")))
        {
            if (lineActual != lineRef)
            {
                return SLANG_FAIL;
            }
            // Get the type
            List<UnownedStringSlice> split;
            StringUtil::split(lineActual, ':', split);

            if (split.getCount() != 2)
            {
                return SLANG_FAIL;
            }

            scalarType = TypeTextUtil::findScalarType(split[1].trim());
            continue;
        }

        switch (scalarType)
        {
        default:
            {
                if (lineActual.trim() != lineRef.trim())
                {
                    return SLANG_FAIL;
                }
                break;
            }
        case ScalarType::Float16:
        case ScalarType::Float32:
        case ScalarType::Float64:
        case ScalarType::BFloat16:
        case ScalarType::FloatE4M3:
        case ScalarType::FloatE5M2:
            {

                // Compare as double
                double valueA = _textToDouble(lineActual);
                double valueB = _textToDouble(lineRef);

                if (!Math::AreNearlyEqual(valueA, valueB, differenceThreshold))
                {
                    return SLANG_FAIL;
                }
                break;
            }
        }
    }

    return SLANG_OK;
}

TestResult runComputeComparisonImpl(
    TestContext* context,
    TestInput& input,
    const char* const* langOpts,
    size_t numLangOpts)
{
    // TODO: delete any existing files at the output path(s) to avoid stale outputs leading to a
    // false pass
    auto filePath999 = input.filePath;
    auto outputStem = input.outputStem;

    CommandLine cmdLine;

    cmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "render-test"));
    cmdLine.addArg(filePath999);

    _addRenderTestOptions(context->options, cmdLine, input.testOptions->allowsDeviceCache());

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    // A test that runs on Vulkan compiles its shader to SPIR-V, and the SPIR-V validator checks the
    // module before the test runs it. The other render APIs get their binary from a downstream
    // compiler already, or have no downstream tool, and `slangc` reports an error for such a
    // target. So `slang-test` adds the options to the tests of the Vulkan API only. `render-test`
    // passes the argument of `-Xslang` to the Slang compiler.
    if (_getRenderApiFromArgs(input.testOptions->args) == RenderApiType::Vulkan)
    {
        if (input.testOptions->commandOptions.containsKey(kNoDownstreamValidationTestOption))
        {
            cmdLine.addArg("-Xslang");
            cmdLine.addArg(kSkipSPIRVValidationOption);
        }
        else if (
            _shouldValidateWithDownstreamCompiler(context, input) &&
            (context->availableBackendFlags & PassThroughFlag::Glslang) != 0)
        {
            cmdLine.addArg("-Xslang");
            cmdLine.addArg(kValidateWithDownstreamCompilerOption);
        }
    }

    // The test of a target defines `TARGETS_<TARGET>`, so that the shader can pick the code for
    // one target.
    if (input.testOptions->target)
    {
        cmdLine.addArg("-Xslang");
        cmdLine.addArg(getTestTargetDefinition(getTestTarget(input.testOptions->target)));
    }

    for (int i = 0; i < int(numLangOpts); ++i)
    {
        cmdLine.addArg(langOpts[i]);
    }
    cmdLine.addArg("-o");
    auto actualOutputFile = outputStem + ".actual.txt";
    cmdLine.addArg(actualOutputFile);
    SlangTest::addDefaultRenderTestSlangOptimization(
        cmdLine,
        context->options.defaultOptimizationLevel);
    SlangTest::addExtraRenderTestSlangArgs(cmdLine, context->options.extraSlangArgs);

    if (context->isExecuting())
    {
        // clear the stale actual output file first. This will allow us to detect error if
        // render-test fails and outputs nothing.
        File::writeAllText(actualOutputFile, "");
    }

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // Check the stdout/stderr from the compiler process
    auto actualOutput = getOutput(exeRes);
    auto compileResult = _validateOutput(
        context,
        input,
        actualOutput,
        false,
        "result code = 0\nstandard error = {\n}\nstandard output = {\n}\n");

    // check against reference output
    String actualOutputContent;
    if (SLANG_FAILED(File::readAllText(actualOutputFile, actualOutputContent)))
    {
        context->getTestReporter()->messageFormat(
            TestMessageType::RunError,
            "Unable to read render-test output: %s\n",
            actualOutput.getBuffer());
        return TestResult::Fail;
    }

    String fileCheckPrefix;
    auto bufferResult =
        input.testOptions->getFileCheckBufferPrefix(fileCheckPrefix)
            ? _fileCheckTest(*context, input.filePath, fileCheckPrefix, actualOutputContent)
            : _fileComparisonTest(
                  *context,
                  input,
                  nullptr,
                  ".expected.txt",
                  actualOutputContent,
                  [](const auto& a, const auto& e) {
                      return SLANG_SUCCEEDED(
                          _compareWithType(a.getUnownedSlice(), e.getUnownedSlice()));
                  });
    return TestReporter::combine(compileResult, bufferResult);
}

// Returns true if the test file is a Slang file. The option `-slang` of `render-test` sets the
// input language, and the default is Slang, so only a test file of another kind, for example a
// `.hlsl` file, needs `-slang`. The last language option of the command line wins, so the runner
// still adds `-slang` after another language option, such as `-hlsl`, which would make the file
// native.
static bool _isSlangSourceFile(const String& filePath)
{
    return Path::getPathExt(filePath) == "slang";
}

TestResult runSlangComputeComparisonTest(TestContext* context, TestInput& input)
{
    const char* langOpts[] = {"-slang", "-compute"};
    if (_isSlangSourceFile(input.filePath) &&
        !_hasImplicitDeviceLanguageArg(input.testOptions->args))
        return runComputeComparisonImpl(context, input, langOpts + 1, SLANG_COUNT_OF(langOpts) - 1);
    return runComputeComparisonImpl(context, input, langOpts, SLANG_COUNT_OF(langOpts));
}

TestResult runSlangComputeComparisonTestEx(TestContext* context, TestInput& input)
{
    return runComputeComparisonImpl(context, input, nullptr, 0);
}

TestResult runHLSLComputeTest(TestContext* context, TestInput& input)
{
    const char* langOpts[] = {"--hlsl-rewrite", "-compute"};
    return runComputeComparisonImpl(context, input, langOpts, SLANG_COUNT_OF(langOpts));
}

TestResult runSlangRenderComputeComparisonTest(TestContext* context, TestInput& input)
{
    const char* langOpts[] = {"-slang", "-gcompute"};
    if (_isSlangSourceFile(input.filePath) &&
        !_hasImplicitDeviceLanguageArg(input.testOptions->args))
        return runComputeComparisonImpl(context, input, langOpts + 1, SLANG_COUNT_OF(langOpts) - 1);
    return runComputeComparisonImpl(context, input, langOpts, SLANG_COUNT_OF(langOpts));
}

TestResult doRenderComparisonTestRun(
    TestContext* context,
    TestInput& input,
    char const* langOption,
    char const* outputKind,
    String* outOutput)
{
    // TODO: delete any existing files at the output path(s) to avoid stale outputs leading to a
    // false pass

    auto filePath = input.filePath;
    auto outputStem = input.outputStem;

    CommandLine cmdLine;

    cmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "render-test"));
    cmdLine.addArg(filePath);

    _addRenderTestOptions(context->options, cmdLine, input.testOptions->allowsDeviceCache());

    for (auto arg : input.testOptions->args)
    {
        cmdLine.addArg(arg);
    }

    cmdLine.addArg(langOption);
    cmdLine.addArg("-o");
    cmdLine.addArg(outputStem + outputKind + ".png");
    SlangTest::addDefaultRenderTestSlangOptimization(
        cmdLine,
        context->options.defaultOptimizationLevel);
    SlangTest::addExtraRenderTestSlangArgs(cmdLine, context->options.extraSlangArgs);

    ExecuteResult exeRes;
    TEST_RETURN_ON_DONE(spawnAndWait(context, outputStem, input.spawnType, cmdLine, exeRes));

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    ExecuteResult::ResultCode resultCode = exeRes.resultCode;

    String standardOutput = exeRes.standardOutput;
    String standardError = exeRes.standardError;
    String debugLayer = exeRes.debugLayer;

    // We construct a single output string that captures the results
    StringBuilder outputBuilder;
    outputBuilder.append("result code = ");
    outputBuilder.append(resultCode);
    outputBuilder.append("\nstandard error = {\n");
    outputBuilder.append(standardError);
    outputBuilder.append("}\nstandard output = {\n");
    outputBuilder.append(standardOutput);
    outputBuilder.append("}\n");
    if (debugLayer.getLength() > 0)
    {
        outputBuilder.append("debug layer = {\n");
        outputBuilder.append(debugLayer);
        outputBuilder.append("}\n");
    }

    String outputPath = outputStem + outputKind;
    String output = outputBuilder.produceString();

    *outOutput = output;

    // Always fail if the compilation produced a failure.
    if (exeRes.resultCode != 0)
    {
        return TestResult::Fail;
    }
    return TestResult::Pass;
}

class STBImage
{
public:
    typedef STBImage ThisType;

    /// Reset back to default initialized state (frees any image set)
    void reset();
    /// True if rhs has same size and amount of channels
    bool isComparable(const ThisType& rhs) const;

    /// The width in pixels
    int getWidth() const { return m_width; }
    /// The height in pixels
    int getHeight() const { return m_height; }
    /// The number of channels (typically held as bytes in order)
    int getNumChannels() const { return m_numChannels; }

    /// Get the contained pixels, nullptr if nothing loaded
    const unsigned char* getPixels() const { return m_pixels; }
    unsigned char* getPixels() { return m_pixels; }

    /// Read an image with filename. SLANG_OK on success
    SlangResult read(const char* filename);

    ~STBImage() { reset(); }

    int m_width = 0;
    int m_height = 0;
    int m_numChannels = 0;
    unsigned char* m_pixels = nullptr;
};

void STBImage::reset()
{
    if (m_pixels)
    {
        stbi_image_free(m_pixels);
        m_pixels = nullptr;
    }
    m_width = 0;
    m_height = 0;
    m_numChannels = 0;
}

SlangResult STBImage::read(const char* filename)
{
    reset();

    m_pixels = stbi_load(filename, &m_width, &m_height, &m_numChannels, 0);
    if (!m_pixels)
    {
        return SLANG_FAIL;
    }
    return SLANG_OK;
}

bool STBImage::isComparable(const ThisType& rhs) const
{
    return (this == &rhs) || (m_width == rhs.m_width && m_height == rhs.m_height &&
                              m_numChannels == rhs.m_numChannels);
}


TestResult doImageComparison(TestContext* context, String const& filePath)
{
    auto reporter = context->getTestReporter();

    // Allow a difference in the low bits of the 8-bit result, just to play it safe
    static const int kAbsoluteDiffCutoff = 2;

    // Allow a relative 1% difference
    static const float kRelativeDiffCutoff = 0.01f;

    String expectedPath = filePath + ".expected.png";
    String actualPath = filePath + ".actual.png";

    STBImage expectedImage;
    if (SLANG_FAILED(expectedImage.read(expectedPath.getBuffer())))
    {
        reporter->messageFormat(
            TestMessageType::RunError,
            "Unable to load image ;%s'",
            expectedPath.getBuffer());
        return TestResult::Fail;
    }

    STBImage actualImage;
    if (SLANG_FAILED(actualImage.read(actualPath.getBuffer())))
    {
        reporter->messageFormat(
            TestMessageType::RunError,
            "Unable to load image ;%s'",
            actualPath.getBuffer());
        return TestResult::Fail;
    }

    if (!expectedImage.isComparable(actualImage))
    {
        reporter->messageFormat(
            TestMessageType::TestFailure,
            "Images are different sizes '%s' '%s'",
            actualPath.getBuffer(),
            expectedPath.getBuffer());
        return TestResult::Fail;
    }

    {
        const unsigned char* expectedPixels = expectedImage.getPixels();
        const unsigned char* actualPixels = actualImage.getPixels();

        const int height = actualImage.getHeight();
        const int width = actualImage.getWidth();
        const int numChannels = actualImage.getNumChannels();
        const int rowSize = width * numChannels;

        for (int y = 0; y < height; ++y)
        {
            for (int i = 0; i < rowSize; ++i)
            {
                int expectedVal = expectedPixels[i];
                int actualVal = actualPixels[i];

                int absoluteDiff = actualVal - expectedVal;
                if (absoluteDiff < 0)
                    absoluteDiff = -absoluteDiff;

                if (absoluteDiff < kAbsoluteDiffCutoff)
                {
                    // There might be a difference, but we'll consider it to be inside tolerance
                    continue;
                }

                float relativeDiff = 0.0f;
                if (expectedVal != 0)
                {
                    relativeDiff =
                        fabsf(float(actualVal) - float(expectedVal)) / float(expectedVal);

                    if (relativeDiff < kRelativeDiffCutoff)
                    {
                        // relative difference was small enough
                        continue;
                    }
                }

                // TODO: may need to do some local search sorts of things, to deal with
                // cases where vertex shader results lead to rendering that is off
                // by one pixel...

                const int x = i / numChannels;
                const int channelIndex = i % numChannels;

                reporter->messageFormat(
                    TestMessageType::TestFailure,
                    "image compare failure at (%d,%d) channel %d. expected %d got %d (absolute "
                    "error: %d, relative error: %f)\n",
                    x,
                    y,
                    channelIndex,
                    expectedVal,
                    actualVal,
                    absoluteDiff,
                    relativeDiff);

                // There was a difference we couldn't excuse!
                return TestResult::Fail;
            }

            expectedPixels += rowSize;
            actualPixels += rowSize;
        }
    }

    return TestResult::Pass;
}

TestResult runHLSLRenderComparisonTestImpl(
    TestContext* context,
    TestInput& input,
    char const* expectedArg,
    char const* actualArg)
{
    String _fileCheckPrefix;
    if (input.testOptions->getFileCheckPrefix(_fileCheckPrefix))
    {
        context->getTestReporter()->message(
            TestMessageType::RunError,
            "FileCheck testing isn't supported for HLSL render tests");
        return TestResult::Fail;
    }

    auto filePath = input.filePath;
    auto outputStem = input.outputStem;

    String expectedOutput;
    String actualOutput;

    // Run the expected test case only if we're not skipping reference image generation
    TestResult hlslResult = TestResult::Pass;
    if (!context->options.skipReferenceImageGeneration)
    {
        hlslResult =
            doRenderComparisonTestRun(context, input, expectedArg, ".expected", &expectedOutput);
        if (hlslResult != TestResult::Pass)
        {
            return hlslResult;
        }
    }

    // Always run the actual test case
    TestResult slangResult =
        doRenderComparisonTestRun(context, input, actualArg, ".actual", &actualOutput);
    if (slangResult != TestResult::Pass)
    {
        return slangResult;
    }

    if (context->isCollectingRequirements())
    {
        return TestResult::Pass;
    }

    // Save the expected output if we generated it
    if (!context->options.skipReferenceImageGeneration)
    {
        Slang::File::writeAllText(outputStem + ".expected", expectedOutput);
    }

    Slang::File::writeAllText(outputStem + ".actual", actualOutput);

    if (hlslResult == TestResult::Fail)
        return TestResult::Fail;
    if (slangResult == TestResult::Fail)
        return TestResult::Fail;

    // Compare text output only if we generated the expected output
    if (!context->options.skipReferenceImageGeneration && !StringUtil::areLinesEqual(
                                                              actualOutput.getUnownedSlice(),
                                                              expectedOutput.getUnownedSlice()))
    {
        context->getTestReporter()->dumpOutputDifference(expectedOutput, actualOutput);

        return TestResult::Fail;
    }

    // Next do an image comparison on the expected output images!

    TestResult imageCompareResult = doImageComparison(context, outputStem);
    if (imageCompareResult != TestResult::Pass)
        return imageCompareResult;

    return TestResult::Pass;
}

TestResult runHLSLRenderComparisonTest(TestContext* context, TestInput& input)
{
    return runHLSLRenderComparisonTestImpl(context, input, "-hlsl", "-slang");
}

TestResult runHLSLCrossCompileRenderComparisonTest(TestContext* context, TestInput& input)
{
    return runHLSLRenderComparisonTestImpl(context, input, "-slang", "-glsl-cross");
}

TestResult runHLSLAndGLSLRenderComparisonTest(TestContext* context, TestInput& input)
{
    return runHLSLRenderComparisonTestImpl(context, input, "-hlsl-rewrite", "-glsl-rewrite");
}

TestResult skipTest(TestContext* /* context */, TestInput& /*input*/)
{
    return TestResult::Ignored;
}

// ---------------------------------------------------------------------------
// SPVDB_DEBUGGER: compile a .slang file to SPIR-V, then execute debugger
// commands embedded in the source file as "// SPVDB-CMD: ..." comments
// in-process via libspvdb, and validate the output with FileCheck.
//
// Test directive syntax:
//   //TEST:SPVDB_DEBUGGER(filecheck=SPVDB): -entry main -stage compute
//
// The args are forwarded to slangc (after -target spirv -g2 -o <stem>.spv).
// libspvdb is vendored at tools/spvdb and is always linked in when slang-test
// is built (see the SLANG_ENABLE_SPVDB block in tools/CMakeLists.txt).
// ---------------------------------------------------------------------------

#ifdef SLANG_ENABLE_SPVDB
#include "api/spvdb.h"
#include "api/spvdb_session.h"

#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>

// Format a spvdb Value as a human-readable string.
static std::string spvdb_value_str(const spvdb::Value& v)
{
    using Kind = spvdb::Value::Kind;
    switch (v.kind)
    {
    case Kind::Bool:
        return v.scalar.b ? "true" : "false";
    case Kind::Int32:
        return std::to_string(v.scalar.i32);
    case Kind::UInt32:
        return std::to_string(v.scalar.u32);
    case Kind::Int64:
        return std::to_string(v.scalar.i64);
    case Kind::UInt64:
        return std::to_string(v.scalar.u64);
    case Kind::Float32:
        {
            std::ostringstream os;
            os << v.scalar.f32;
            return os.str();
        }
    case Kind::Float64:
        {
            std::ostringstream os;
            os << v.scalar.f64;
            return os.str();
        }
    case Kind::Composite:
        {
            bool named = !v.member_names.empty() && v.member_names.size() == v.elements.size();
            std::string s = named ? "{" : "(";
            for (size_t i = 0; i < v.elements.size(); ++i)
            {
                if (i)
                    s += ", ";
                if (named && !v.member_names[i].empty())
                    s += v.member_names[i] + "=";
                s += spvdb_value_str(v.elements[i]);
            }
            return s + (named ? "}" : ")");
        }
    default:
        return "<complex>";
    }
}

static std::string spvdb_stop_reason_str(spvdb::StopReason r)
{
    using SR = spvdb::StopReason;
    switch (r)
    {
    case SR::Breakpoint:
        return "Breakpoint";
    case SR::Step:
        return "Step";
    case SR::EntryReached:
        return "EntryReached";
    case SR::EntryFinished:
        return "EntryFinished";
    case SR::Panic:
        return "Panic";
    }
    return "Unknown";
}

// Split a line into whitespace-separated tokens.
static std::vector<std::string> spvdb_tokenize(const std::string& line)
{
    std::vector<std::string> tokens;
    std::istringstream ss(line);
    std::string tok;
    while (ss >> tok)
        tokens.push_back(tok);
    return tokens;
}

// Scan a source file for "// SPVDB-CMD: <command>" directives.
static std::vector<std::string> spvdb_extract_commands(const std::string& path)
{
    std::vector<std::string> cmds;
    std::ifstream f(path);
    if (!f.is_open())
        return cmds;
    std::string line;
    while (std::getline(f, line))
    {
        // Strip leading whitespace.
        size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos)
            continue;
        std::string trimmed = line.substr(start);

        const std::string prefix = "// SPVDB-CMD:";
        if (trimmed.size() < prefix.size())
            continue;
        if (trimmed.compare(0, prefix.size(), prefix) != 0)
            continue;

        std::string cmd = trimmed.substr(prefix.size());
        // Strip leading whitespace from the command itself.
        size_t cs = cmd.find_first_not_of(" \t");
        if (cs != std::string::npos)
            cmds.push_back(cmd.substr(cs));
    }
    return cmds;
}

// Parse `str` as an unsigned 32-bit integer, returning false instead of throwing on
// invalid input (empty string, non-numeric text, or a value that overflows). Directive
// tokens come from `// SPVDB-CMD:` lines in user-authored .slang test files, so a typo
// there must fail that one test gracefully rather than let std::stoul's
// std::invalid_argument/std::out_of_range propagate uncaught and abort the whole
// slang-test process.
static bool spvdb_parse_uint32(const std::string& str, uint32_t* out)
{
    try
    {
        size_t pos = 0;
        unsigned long val = std::stoul(str, &pos);
        if (pos != str.size())
            return false;
        *out = static_cast<uint32_t>(val);
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

// Parse `str` as a float, returning false instead of throwing on invalid input. See
// spvdb_parse_uint32 for why this must not throw.
static bool spvdb_parse_float(const std::string& str, float* out)
{
    try
    {
        size_t pos = 0;
        float val = std::stof(str, &pos);
        if (pos != str.size())
            return false;
        *out = val;
        return true;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

// Execute a list of SPVDB-CMD directives against a loaded SPIR-V module.
// Returns the collected output as a string suitable for FileCheck validation.
// On error, sets *error_out and returns "".
static std::string spvdb_run_commands(
    const std::string& spv_path,
    const std::vector<std::string>& commands,
    std::string* error_out)
{
    auto mod_result = spvdb::load_module_from_file(spv_path);
    if (!mod_result)
    {
        *error_out = std::string("spvdb: failed to load SPIR-V: ") + spv_path;
        return "";
    }
    auto mod = *mod_result;

    std::string entry_name = "main";
    std::unique_ptr<spvdb::Session> sess;
    std::ostringstream out;

    auto ensure_session = [&]() -> bool
    {
        if (!sess)
        {
            auto r = spvdb::create_session(mod, entry_name);
            if (!r)
            {
                *error_out = std::string("spvdb: create_session failed: ") + r.error().message;
                return false;
            }
            sess = std::move(*r);
        }
        return true;
    };

    for (const auto& cmd_line : commands)
    {
        auto tokens = spvdb_tokenize(cmd_line);
        if (tokens.empty())
            continue;
        const std::string& cmd = tokens[0];

        if (cmd == "entry")
        {
            if (tokens.size() < 2)
            {
                *error_out = "spvdb: entry requires <name>";
                return "";
            }
            entry_name = tokens[1];
            sess.reset();
        }
        else if (cmd == "descriptor")
        {
            if (tokens.size() < 4)
            {
                *error_out = "spvdb: descriptor requires <set> <binding> <json>";
                return "";
            }
            if (!ensure_session())
                return "";
            uint32_t set = 0, binding = 0;
            if (!spvdb_parse_uint32(tokens[1], &set) || !spvdb_parse_uint32(tokens[2], &binding))
            {
                *error_out =
                    "spvdb: descriptor: invalid <set>/<binding>: " + tokens[1] + " " + tokens[2];
                return "";
            }
            std::string json;
            for (size_t i = 3; i < tokens.size(); ++i)
            {
                if (i > 3)
                    json += " ";
                json += tokens[i];
            }
            auto r = spvdb::set_descriptor_json(*sess, set, binding, json);
            if (!r)
            {
                *error_out = std::string("spvdb: set_descriptor_json failed: ") + r.error().message;
                return "";
            }
        }
        else if (cmd == "inputloc")
        {
            // inputloc <location> <json>  — bind a vertex/fragment Input variable by Location.
            if (tokens.size() < 3)
            {
                *error_out = "spvdb: inputloc requires <location> <json>";
                return "";
            }
            if (!ensure_session())
                return "";
            uint32_t loc = 0;
            if (!spvdb_parse_uint32(tokens[1], &loc))
            {
                *error_out = "spvdb: inputloc: invalid <location>: " + tokens[1];
                return "";
            }
            std::string json;
            for (size_t i = 2; i < tokens.size(); ++i)
            {
                if (i > 2)
                    json += " ";
                json += tokens[i];
            }
            auto r = spvdb::set_input_location_json(*sess, loc, json);
            if (!r)
            {
                *error_out =
                    std::string("spvdb: set_input_location_json failed: ") + r.error().message;
                return "";
            }
        }
        else if (cmd == "outputs")
        {
            if (!ensure_session())
                return "";
            auto vars = spvdb::output_variables(*sess);
            for (const auto& lv : vars)
                out << "output: " << lv.name << " = " << spvdb_value_str(lv.value) << "\n";
            if (vars.empty())
                out << "outputs: (none)\n";
        }
        else if (cmd == "break")
        {
            if (tokens.size() < 3)
            {
                *error_out = "spvdb: break requires <file_suffix> <line>";
                return "";
            }
            if (!ensure_session())
                return "";
            std::string file = tokens[1];
            uint32_t line = 0;
            if (!spvdb_parse_uint32(tokens[2], &line))
            {
                *error_out = "spvdb: break: invalid <line>: " + tokens[2];
                return "";
            }
            auto r = spvdb::set_breakpoint(*sess, file, line);
            if (!r)
            {
                *error_out = std::string("spvdb: set_breakpoint failed: ") + r.error().message;
                return "";
            }
        }
        else if (cmd == "run" || cmd == "continue")
        {
            if (!ensure_session())
                return "";
            spvdb::StopReason reason = spvdb::run(*sess);
            out << "stopped: " << spvdb_stop_reason_str(reason);
            if (reason == spvdb::StopReason::Panic)
                out << ": " << spvdb::panic_message(*sess);
            out << "\n";
        }
        else if (cmd == "step")
        {
            if (!ensure_session())
                return "";
            spvdb::StopReason reason = spvdb::step(*sess);
            out << "stopped: " << spvdb_stop_reason_str(reason);
            if (reason == spvdb::StopReason::Panic)
                out << ": " << spvdb::panic_message(*sess);
            out << "\n";
        }
        else if (cmd == "stepi")
        {
            if (!ensure_session())
                return "";
            spvdb::StopReason reason = spvdb::step_instruction(*sess);
            out << "stopped: " << spvdb_stop_reason_str(reason);
            if (reason == spvdb::StopReason::Panic)
                out << ": " << spvdb::panic_message(*sess);
            out << "\n";
        }
        else if (cmd == "next")
        {
            if (!ensure_session())
                return "";
            spvdb::StopReason reason = spvdb::step_over(*sess);
            out << "stopped: " << spvdb_stop_reason_str(reason);
            if (reason == spvdb::StopReason::Panic)
                out << ": " << spvdb::panic_message(*sess);
            out << "\n";
        }
        else if (cmd == "finish")
        {
            if (!ensure_session())
                return "";
            spvdb::StopReason reason = spvdb::step_out(*sess);
            out << "stopped: " << spvdb_stop_reason_str(reason);
            if (reason == spvdb::StopReason::Panic)
                out << ": " << spvdb::panic_message(*sess);
            out << "\n";
        }
        else if (cmd == "print")
        {
            if (tokens.size() < 2)
            {
                *error_out = "spvdb: print requires <name>";
                return "";
            }
            if (!ensure_session())
                return "";
            auto r = spvdb::evaluate_variable(*sess, tokens[1]);
            if (!r)
            {
                *error_out = std::string("spvdb: evaluate_variable failed: ") + r.error().message;
                return "";
            }
            out << "print: " << r->name << " = " << spvdb_value_str(r->value) << "\n";
        }
        else if (cmd == "builtin")
        {
            // builtin <name> <val0> [val1] [val2] [val3]
            if (tokens.size() < 3)
            {
                *error_out = "spvdb: builtin requires <name> <val...>";
                return "";
            }
            if (!ensure_session())
                return "";

            // Map common builtin names to SpvBuiltIn enum values.
            static const struct
            {
                const char* name;
                uint32_t id;
            } kBuiltins[] = {
                {"GlobalInvocationID", SpvBuiltInGlobalInvocationId},
                {"LocalInvocationID", SpvBuiltInLocalInvocationId},
                {"WorkgroupID", SpvBuiltInWorkgroupId},
                {"LocalInvocationIndex", SpvBuiltInLocalInvocationIndex},
                {"VertexIndex", SpvBuiltInVertexIndex},
                {"InstanceIndex", SpvBuiltInInstanceIndex},
                {"Position", SpvBuiltInPosition},
                {"PointSize", SpvBuiltInPointSize},
                {"FragCoord", SpvBuiltInFragCoord},
                {"FrontFacing", SpvBuiltInFrontFacing},
                {"FragDepth", SpvBuiltInFragDepth},
                {"NumWorkgroups", SpvBuiltInNumWorkgroups},
                {"SubgroupSize", SpvBuiltInSubgroupSize},
            };
            uint32_t bi = 0;
            bool found = false;
            for (const auto& kb : kBuiltins)
            {
                if (tokens[1] == kb.name)
                {
                    bi = kb.id;
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                *error_out = std::string("spvdb: unknown builtin: ") + tokens[1];
                return "";
            }

            spvdb::Value bval;
            size_t nvals = tokens.size() - 2; // number of value tokens
            bool parseOk = true;
            if (nvals >= 2)
            {
                // Two, three, or four components — build a composite. (A genuinely
                // scalar builtin only ever supplies one value token; anything with
                // 2+ must be kept as a composite so no component is silently
                // dropped.)
                std::vector<spvdb::Value> elems;
                bool as_float = false;
                for (size_t i = 2; i < tokens.size(); ++i)
                {
                    if (tokens[i].find('.') != std::string::npos)
                    {
                        as_float = true;
                        break;
                    }
                }
                for (size_t i = 2; i < tokens.size() && parseOk; ++i)
                {
                    if (as_float)
                    {
                        float fv = 0.0f;
                        parseOk = spvdb_parse_float(tokens[i], &fv);
                        if (parseOk)
                            elems.push_back(spvdb::Value::make_f32(fv));
                    }
                    else
                    {
                        uint32_t uv = 0;
                        parseOk = spvdb_parse_uint32(tokens[i], &uv);
                        if (parseOk)
                            elems.push_back(spvdb::Value::make_u32(uv));
                    }
                }
                if (parseOk)
                    bval = spvdb::Value::make_composite(std::move(elems));
            }
            else
            {
                // Single scalar — try uint first, then float.
                const std::string& sv = tokens[2];
                if (sv.find('.') != std::string::npos)
                {
                    float fv = 0.0f;
                    parseOk = spvdb_parse_float(sv, &fv);
                    if (parseOk)
                        bval = spvdb::Value::make_f32(fv);
                }
                else
                {
                    uint32_t uv = 0;
                    parseOk = spvdb_parse_uint32(sv, &uv);
                    if (parseOk)
                        bval = spvdb::Value::make_u32(uv);
                }
            }
            if (!parseOk)
            {
                *error_out = "spvdb: builtin: invalid numeric value in: " + cmd_line;
                return "";
            }

            auto r = spvdb::set_builtin(*sess, bi, bval);
            if (!r)
            {
                *error_out = std::string("spvdb: set_builtin failed: ") + r.error().message;
                return "";
            }
        }
        else if (cmd == "location")
        {
            if (!ensure_session())
                return "";
            auto loc = spvdb::current_location(*sess);
            out << "location: " << loc.file << ":" << loc.line << "\n";
        }
        else if (cmd == "locals")
        {
            if (!ensure_session())
                return "";
            auto vars = spvdb::local_variables(*sess);
            for (const auto& lv : vars)
                out << "local: " << lv.name << " = " << spvdb_value_str(lv.value) << "\n";
            if (vars.empty())
                out << "locals: (none)\n";
        }
        else if (cmd == "backtrace")
        {
            if (!ensure_session())
                return "";
            auto bt = spvdb::backtrace(*sess);
            for (size_t i = 0; i < bt.size(); ++i)
            {
                out << "frame[" << i << "]: " << bt[i].function_name << " at " << bt[i].loc.file
                    << ":" << bt[i].loc.line << "\n";
            }
            if (bt.empty())
                out << "backtrace: (empty)\n";
        }
        else if (cmd == "read")
        {
            if (tokens.size() < 3)
            {
                *error_out = "spvdb: read requires <set> <binding>";
                return "";
            }
            if (!ensure_session())
                return "";
            uint32_t set = 0, binding = 0;
            if (!spvdb_parse_uint32(tokens[1], &set) || !spvdb_parse_uint32(tokens[2], &binding))
            {
                *error_out = "spvdb: read: invalid <set>/<binding>: " + tokens[1] + " " + tokens[2];
                return "";
            }
            auto r = spvdb::read_descriptor(*sess, set, binding);
            if (!r)
            {
                *error_out = std::string("spvdb: read_descriptor failed: ") + r.error().message;
                return "";
            }
            const auto& bytes = *r;
            size_t n_u32 = bytes.size() / sizeof(uint32_t);
            out << "read[" << set << "][" << binding << "]: [";
            for (size_t i = 0; i < n_u32; ++i)
            {
                if (i)
                    out << ", ";
                uint32_t val;
                std::memcpy(&val, bytes.data() + i * sizeof(uint32_t), sizeof(uint32_t));
                out << val;
            }
            out << "]\n";
        }
        else
        {
            *error_out = std::string("spvdb: unknown command: ") + cmd;
            return "";
        }
    }

    return out.str();
}
#endif // SLANG_ENABLE_SPVDB

TestResult runSpvdbDebuggerTest(TestContext* context, TestInput& input)
{
    if (context->isCollectingRequirements())
        return TestResult::Pass;

#ifndef SLANG_ENABLE_SPVDB
    // libspvdb not linked in this build of slang-test (see the
    // SLANG_ENABLE_SPVDB block in tools/CMakeLists.txt).
    auto reporter = context->getTestReporter();
    if (reporter)
        reporter->message(
            TestMessageType::Info,
            "SPVDB_DEBUGGER test skipped: spvdb not available in this slang-test build");
    return TestResult::Ignored;
#else
    auto outputStem = input.outputStem;
    String spvPath = outputStem + ".spvdb.spv";

    // --- Step 1: compile the source file to SPIR-V with debug info ---
    {
        CommandLine slangcCmdLine;
        slangcCmdLine.setExecutableLocation(ExecutableLocation(context->options.binDir, "slangc"));
        slangcCmdLine.addArg(input.filePath);
        slangcCmdLine.addArg("-target");
        slangcCmdLine.addArg("spirv");
        slangcCmdLine.addArg("-g2");
        slangcCmdLine.addArg("-o");
        slangcCmdLine.addArg(spvPath);

        for (auto arg : input.testOptions->args)
            slangcCmdLine.addArg(arg);

        SlangTest::addDefaultSlangOptimization(
            slangcCmdLine,
            context->options.defaultOptimizationLevel);
        SlangTest::addExtraSlangArgs(slangcCmdLine, context->options.extraSlangArgs);

        ExecuteResult slangcRes;
        TEST_RETURN_ON_DONE(
            spawnAndWait(context, outputStem, SpawnType::UseExe, slangcCmdLine, slangcRes));

        if (slangcRes.resultCode != 0)
        {
            auto reporter = context->getTestReporter();
            if (reporter)
                reporter->message(
                    TestMessageType::TestFailure,
                    String("slangc failed:\n") + getOutput(slangcRes));
            return TestResult::Fail;
        }
    }

    // --- Step 2: run SPVDB-CMD directives in-process via libspvdb ---
    String actualOutput;
    {
        std::string sourcePath(input.filePath.getBuffer());
        std::string spvPathStd(spvPath.getBuffer());

        auto commands = spvdb_extract_commands(sourcePath);
        if (commands.empty())
        {
            auto reporter = context->getTestReporter();
            if (reporter)
                reporter->message(
                    TestMessageType::TestFailure,
                    String("spvdb: no SPVDB-CMD directives found in: ") + input.filePath);
            return TestResult::Fail;
        }

        std::string error;
        std::string output = spvdb_run_commands(spvPathStd, commands, &error);
        if (!error.empty())
        {
            auto reporter = context->getTestReporter();
            if (reporter)
                reporter->message(TestMessageType::TestFailure, error.c_str());
            return TestResult::Fail;
        }
        actualOutput = output.c_str();
    }

    // --- Step 3: validate output via FileCheck / comparison ---
    return _validateOutput(context, input, actualOutput);
#endif // SLANG_ENABLE_SPVDB
}

// based on command name, dispatch to an appropriate callback
struct TestCommandInfo
{
    char const* name;
    TestCallback callback;
    RenderApiFlags requiredRenderApiFlags; ///< An RenderApi types that are needed to run the tests
};

static const TestCommandInfo s_testCommandInfos[] = {
    {"SIMPLE", &runSimpleTest, 0},
    {"SIMPLE_EX", &runSimpleTest, 0},
    {"SIMPLE_LINE", &runSimpleLineTest, 0},
    {"INTERPRET", &runInterpreterTest, 0},
    {"EXTERNAL", &runExternalTest, 0},
    {"DEBUGGER", &runDebuggerTest, 0},
    {"DISPATCHER", &runDispatcherTest, 0},
    {"REFLECTION", &runReflectionTest, 0},
    {"CPU_REFLECTION", &runReflectionTest, 0},
    {"COMMAND_LINE_SIMPLE", &runSimpleCompareCommandLineTest, 0},
    {"COMPARE_HLSL", &runDXBCComparisonTest, 0},
    {"COMPARE_DXIL", &runDXILComparisonTest, 0},
    {"COMPARE_HLSL_RENDER", &runHLSLRenderComparisonTest, 0},
    {"COMPARE_HLSL_CROSS_COMPILE_RENDER", &runHLSLCrossCompileRenderComparisonTest, 0},
    {"COMPARE_HLSL_GLSL_RENDER", &runHLSLAndGLSLRenderComparisonTest, 0},
    {"COMPARE_COMPUTE", &runSlangComputeComparisonTest, 0},
    {"COMPARE_COMPUTE_EX", &runSlangComputeComparisonTestEx, 0},
    {"HLSL_COMPUTE", &runHLSLComputeTest, 0},
    {"COMPARE_RENDER_COMPUTE", &runSlangRenderComputeComparisonTest, 0},
    {"COMPARE_GLSL", &runGLSLComparisonTest, 0},
    {"CROSS_COMPILE", &runCrossCompilerTest, 0},
    {"CPP_COMPILER_EXECUTE", &runCPPCompilerExecute, RenderApiFlag::CPU},
    {"CPP_COMPILER_SHARED_LIBRARY", &runCPPCompilerSharedLibrary, RenderApiFlag::CPU},
    {"CPP_COMPILER_COMPILE", &runCPPCompilerCompile, RenderApiFlag::CPU},
    {"PERFORMANCE_PROFILE", &runPerformanceProfile, 0},
    {"COMPILE", &runCompile, 0},
    {"COMPILE_TARGET", &runCompileTarget, 0},
    {"DOC", &runDocTest, 0},
    {"LANG_SERVER", &runLanguageServerTest, 0},
    {"EXECUTABLE", &runExecutableTest, RenderApiFlag::CPU},
    {"SPVDB_DEBUGGER", &runSpvdbDebuggerTest, 0}};

const TestCommandInfo* _findTestCommandInfoByCommand(const UnownedStringSlice& name)
{
    for (const auto& command : s_testCommandInfos)
    {
        if (name == command.name)
        {
            return &command;
        }
    }
    return nullptr;
}

static RenderApiFlags _getRequiredRenderApisByCommand(const UnownedStringSlice& name)
{
    auto info = _findTestCommandInfoByCommand(name);
    return info ? info->requiredRenderApiFlags : 0;
}

TestResult runTest(
    TestContext* context,
    String const& filePath,
    String const& outputStem,
    String const& testName,
    TestOptions const& testOptions)
{
    auto testInfo = _findTestCommandInfoByCommand(testOptions.command.getUnownedSlice());

    if (testInfo)
    {
        TestInput testInput;
        testInput.filePath = filePath;
        testInput.outputStem = outputStem;
        testInput.testOptions = &testOptions;
        testInput.spawnType = context->options.defaultSpawnType;

        return testInfo->callback(context, testInput);
    }

    // No actual test runner found!
    return TestResult::Fail;
}

/// Returns true for the commands that run a program with `slangi`, which are INTERPRET and
/// DEBUGGER. `slangi` selects the API of its device with `-api <name>` or with a debug adapter
/// launch request, and it creates the device outside render-test's device cache, so these
/// commands use neither render-test's `-<api>` flags nor its `-device-group`.
static bool _isSlangiCommand(const String& command)
{
    return command == "INTERPRET" || command == "DEBUGGER";
}

static void _calcSynthesizedTests(
    TestContext* context,
    RenderApiType synthRenderApiType,
    const List<TestDetails>& srcTests,
    List<TestDetails>& ioSynthTests)
{
    // Add the explicit parameter
    for (const auto& srcTest : srcTests)
    {
        // A line with targets does not run. `_calcTargetTests` makes the test of each target.
        if (_isMultiTargetLine(srcTest.options))
            continue;

        const auto& requirements = srcTest.requirements;

        // A synthesized test retargets a render-test command line by appending render-test's
        // `-<api>` flag (and dropping `-cpu` for CUDA). A test that runs `slangi` selects its API
        // in another way, which that rewrite cannot retarget.
        if (_isSlangiCommand(srcTest.options.command))
        {
            continue;
        }

        // Render tests use renderApis...
        // If it's an explicit test, we don't synth from it now

        // In the case of CUDA, we can only synth from a CPU source
        if (synthRenderApiType == RenderApiType::CUDA)
        {
            if (requirements.explicitRenderApi != RenderApiType::CPU)
            {
                continue;
            }

            // If the source language is defined, and it's

            const Index index = srcTest.options.args.indexOf("-source-language");
            if (index >= 0)
            {
                //
                const auto& language = srcTest.options.args[index + 1];
                SlangSourceLanguage sourceLanguage =
                    TypeTextUtil::findSourceLanguage(language.getUnownedSlice());

                bool isCrossCompile = true;

                switch (sourceLanguage)
                {
                case SLANG_SOURCE_LANGUAGE_GLSL:
                case SLANG_SOURCE_LANGUAGE_C:
                case SLANG_SOURCE_LANGUAGE_CPP:
                    {
                        isCrossCompile = false;
                    }
                default:
                    break;
                }

                if (!isCrossCompile)
                {
                    continue;
                }
            }
        }
        else
        {
            // TODO(JS): Arguably we should synthesize from explicit tests. In principal we can
            // remove the explicit api apply another although that may not always work. If it
            // doesn't use any render API or only uses CPU, we don't synthesize
            if (requirements.usedRenderApiFlags == 0 ||
                requirements.usedRenderApiFlags == RenderApiFlag::CPU ||
                requirements.explicitRenderApi != RenderApiType::Unknown)
            {
                continue;
            }
        }

        TestDetails synthTestDetails(srcTest.options);
        TestOptions& synthOptions = synthTestDetails.options;

        // Mark as synthesized
        synthOptions.isSynthesized = true;


        StringBuilder builder;
        builder << "-";
        builder << RenderApiUtil::getApiName(synthRenderApiType);

        synthOptions.args.add(builder);

        // If the target is vulkan remove the -hlsl option
        if (synthRenderApiType == RenderApiType::Vulkan)
        {
            const Index index = synthOptions.args.indexOf("-hlsl");
            if (index >= 0)
            {
                synthOptions.args.removeAt(index);
            }
        }
        else if (synthRenderApiType == RenderApiType::CUDA)
        {
            const Index index = synthOptions.args.indexOf("-cpu");
            if (index >= 0)
            {
                synthOptions.args.removeAt(index);
            }
        }

        // Work out the info about this tests
        context->setTestRequirements(&synthTestDetails.requirements);
        runTest(context, "", "", "", synthOptions);
        context->setTestRequirements(nullptr);

        // It does set the explicit render target
        SLANG_ASSERT(synthTestDetails.requirements.explicitRenderApi == synthRenderApiType);
        // Add to the tests
        ioSynthTests.add(synthTestDetails);
    }
}

// Adds the test of each target of each line with targets to `ioTests`, like a loop over the targets
// of the line.
//
// Consider this line:
//
//     //TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK): -output-using-type
//
// The line has no `targets=`, so it means `targets=all`. The function adds a copy of the line for
// each target of `all`: `... -vk`, `... -dx11`, and so on. A line with `targets=all-vk-cuda` gets
// the targets of that list, and a line with `targets=vk+cpu` gets exactly these two.
//
// A line makes the tests of all its targets. Another line of the file does not change that, even if
// the line tests the same target. Consider these two lines:
//
//     //TEST:COMPARE_COMPUTE(targets=all): -option-a
//     //TEST:COMPARE_COMPUTE(targets=cuda): -option-b
//
// The first line makes a `cuda` test with `-option-a`, and the second line makes a `cuda` test with
// `-option-b`. They are two different tests. The option `-synthesizedTestApi` of `slang-test`, and
// the APIs that the machine has, limit every line. The function sets `outTargetApis` to the APIs
// that it made tests for.
static void _calcTargetTests(
    TestContext* context,
    const List<TestDetails>& srcTests,
    List<TestDetails>& ioTests,
    RenderApiFlags& outTargetApis)
{
    struct TargetLine
    {
        const TestDetails* test;
        Index index;
        TestTargetFlags targets;
    };
    List<TargetLine> lines;

    for (Index srcIndex = 0; srcIndex < srcTests.getCount(); ++srcIndex)
    {
        const TestDetails& srcTest = srcTests[srcIndex];

        // A line that `DISABLE_TEST` disables does not run, and it makes no test.
        if (!_isMultiTargetLine(srcTest.options) || !srcTest.options.isEnabled)
            continue;

        TargetLine line;
        line.test = &srcTest;
        line.index = srcIndex;

        // The gather step checked the value, so the expansion cannot fail.
        String value = "all";
        srcTest.options.commandOptions.tryGetValue("targets", value);
        String error;
        SLANG_RETURN_VOID_ON_FAIL(parseTestTargets(value.getUnownedSlice(), line.targets, error));
        lines.add(line);
    }

    // The tests of the highest API come first, as the tests of the other commands do.
    for (int apiIndex = int(RenderApiType::CountOf) - 1; apiIndex >= 0; --apiIndex)
    {
        const RenderApiFlags apiBit = RenderApiFlags(1) << apiIndex;
        if (!(context->options.synthesizedTestApis & apiBit))
            continue;

        const RenderApiType api = RenderApiType(apiIndex);
        for (const auto& line : lines)
        {
            for (Index targetIndex = 0; targetIndex < getTestTargetCount(); ++targetIndex)
            {
                const TestTarget& target = getTestTargetAt(targetIndex);
                if (!(line.targets & target.flag) || target.api != api)
                    continue;

                TestDetails targetTest(line.test->options);
                TestOptions& targetOptions = targetTest.options;
                targetOptions.commandOptions.remove("targets");
                targetOptions.target = target.flag;
                targetOptions.sourceIndex = line.index;
                appendTestTargetArgs(target, targetOptions.args);

                // Work out the info about this test
                context->setTestRequirements(&targetTest.requirements);
                runTest(context, "", "", "", targetOptions);
                context->setTestRequirements(nullptr);

                SLANG_ASSERT(targetTest.requirements.explicitRenderApi == api);
                ioTests.add(targetTest);
                outTargetApis |= apiBit;
            }
        }
    }
}

static bool _isGpuComputeCommand(const String& command)
{
    return command == "COMPARE_COMPUTE" || command == "COMPARE_COMPUTE_EX" ||
           command == "COMPARE_RENDER_COMPUTE" || command == "HLSL_COMPUTE";
}

static RenderApiType _getRenderApiFromArgs(const List<String>& args)
{
    for (const auto& arg : args)
    {
        if (arg.getLength() > 1 && arg[0] == '-')
        {
            UnownedStringSlice name(arg.getUnownedSlice().begin() + 1, arg.getUnownedSlice().end());
            RenderApiType apiType = RenderApiUtil::findApiTypeByName(name);
            if (apiType != RenderApiType::Unknown)
                return apiType;
        }
    }
    return RenderApiType::Unknown;
}

static void _calcSynthesizedCompileTargetTests(
    TestContext* context,
    const String& filePath,
    const List<TestDetails>& srcTests,
    List<TestDetails>& ioSynthTests)
{
    SLANG_UNUSED(filePath);

    HashSet<String> synthesizedKeys;

    for (const auto& srcTest : srcTests)
    {
        // The test of one target of a line has an explicit API and a target, so it is a source of a
        // compile-only test. The tests that the old synthesis made are copies, and they are not.
        if (!srcTest.options.isEnabled || srcTest.options.isSynthesized ||
            !_isGpuComputeCommand(srcTest.options.command))
            continue;

        RenderApiType renderApi = _getRenderApiFromArgs(srcTest.options.args);
        if (renderApi == RenderApiType::Unknown)
            continue;

        StringBuilder keyBuilder;
        keyBuilder << RenderApiUtil::getApiName(renderApi) << "|" << srcTest.options.command;
        String synthKey = keyBuilder.produceString();
        if (synthesizedKeys.contains(synthKey))
            continue;

        TestDetails synthDetails;
        TestOptions& synthOptions = synthDetails.options;
        synthOptions.command = "COMPILE_TARGET";
        synthOptions.isSynthesized = true;

        synthOptions.args = srcTest.options.args;

        // Add the implicit args that each command handler normally appends.
        // COMPARE_COMPUTE_EX adds no implicit args (passes nullptr, 0 to
        // runComputeComparisonImpl), so no branch is needed for it.
        if (srcTest.options.command == "COMPARE_COMPUTE")
        {
            synthOptions.args.add("-slang");
            synthOptions.args.add("-compute");
        }
        else if (srcTest.options.command == "COMPARE_RENDER_COMPUTE")
        {
            synthOptions.args.add("-slang");
            synthOptions.args.add("-gcompute");
        }
        else if (srcTest.options.command == "HLSL_COMPUTE")
        {
            synthOptions.args.add("--hlsl-rewrite");
            synthOptions.args.add("-compute");
        }

        context->setTestRequirements(&synthDetails.requirements);
        runTest(context, "", "", "", synthOptions);
        context->setTestRequirements(nullptr);

        ioSynthTests.add(synthDetails);
        synthesizedKeys.add(synthKey);
    }
}

// The backends that only a machine with a GPU has. The CUDA toolkit, which has NVRTC, is installed
// on the GPU hosts only, so a test line that uses NVRTC cannot run in the job that has no GPU, even
// when the line needs no GPU API. For example, `-target ptx` compiles with NVRTC and does not
// run the result.
static const PassThroughFlags kGpuHostOnlyBackends = PassThroughFlag::NVRTC;

// Returns true if the test `details` can be ignored in this run.
//
// `fileHasRunnableApiTest` tells whether the file of the test has a test line that uses a render
// API and can run (see _hasRunnableApiTest). It matters only with `-compile-test false`, which
// skips the compile tests, which are the test lines that use no API. A COMPILE line is not a
// compile test in that case when the file has such a line, because the COMPILE line can prepare
// the input of it. A line that uses a backend that only the GPU hosts have is not one either
// (kGpuHostOnlyBackends).
static bool _canIgnore(
    TestContext* context,
    const TestDetails& details,
    bool fileHasRunnableApiTest)
{
    if (details.options.isEnabled == false)
    {
        return true;
    }

    const auto& requirements = details.requirements;

    // Check if it's possible in principal to run this test with the render api flags used by this
    // test
    const bool isCompileStep = details.options.command == "COMPILE";
    const bool isNeededByGpuTests = (isCompileStep && fileHasRunnableApiTest) ||
                                    (requirements.usedBackendFlags & kGpuHostOnlyBackends) != 0;
    if (!context->canRunTestWithRenderApiFlags(requirements.usedRenderApiFlags, isNeededByGpuTests))
    {
        return true;
    }

    // Are all the required backends available?
    if (((requirements.usedBackendFlags & context->availableBackendFlags) !=
         requirements.usedBackendFlags))
    {
        return true;
    }

    // If there are no render API requirements, then we don't need to ignore.
    if (requirements.usedRenderApiFlags == 0)
    {
        return false;
    }

    // Work out what render api flags are actually available, lazily
    const RenderApiFlags availableRenderApiFlags =
        requirements.usedRenderApiFlags ? _getAvailableRenderApiFlags(context) : 0;

    // Are all the required rendering apis available?
    if ((requirements.usedRenderApiFlags & availableRenderApiFlags) !=
        requirements.usedRenderApiFlags)
    {
        return true;
    }

    return false;
}

// Returns true if a test line in `tests` uses a render API and can run in this run.
//
// The `-compile-test false` option exists to keep the compile tests, which need no GPU, out of the
// jobs that have a GPU, because the CPU job runs them. A test file can still use a COMPILE line to
// prepare the input for a line that uses an API. Consider this example:
//
//     //TEST:COMPILE: tests/library/library.slang -o tests/library/library.slang-module
//     //TEST:COMPARE_COMPUTE(targets=cuda): -r tests/library/library.slang-module
//
// The COMPILE line needs no API, but the COMPARE_COMPUTE line loads its output. If
// `-compile-test false` skipped the COMPILE line, the COMPARE_COMPUTE line would fail. So when a
// file has a line that uses an API and can run, the COMPILE lines of the file run too. The other
// lines of the file that need no API, such as a SIMPLE line, are compile tests, and they do not
// run.
//
// A COMPILE line that this keeps can run in the CPU job too, if the file also has a line for the
// CPU. We do not look at which line reads the output of which, because the lines pass the files by
// their names in the arguments, and the names do not tell us the producer.
static bool _hasRunnableApiTest(TestContext* context, const List<TestDetails>& tests)
{
    for (const auto& details : tests)
    {
        // A line with targets does not run. The test of each target is in the list too.
        if (_isMultiTargetLine(details.options))
            continue;

        if (details.requirements.usedRenderApiFlags == 0)
            continue;

        if (!_canIgnore(context, details, false))
            return true;
    }
    return false;
}

// Returns true when `_validateOutput` would compare the output of a test line with a `.expected`
// file. A line with `filecheck=` or `diag=` checks its output with FileCheck or with the
// diagnostic annotations, and a disabled line does not run, so none of them reads the file.
static bool _readsExpectedFile(const TestOptions& options)
{
    String prefix;
    return options.isEnabled && !options.getFileCheckPrefix(prefix) &&
           !options.getDiagTestPrefix(prefix);
}

// Returns true when a test line has both `filecheck=` and `diag=`.
//
// `_validateOutput` runs only the `diag=` check for such a line, so the `CHECK` lines of
// `filecheck=` are never run. Consider a preprocessor test:
//
//     //TEST:SIMPLE(filecheck=CHECK,diag=diag):-E
//
// The `diag=` check looks only at the diagnostics in the standard error. The text that `-E` writes
// to the standard output is never checked, and a wrong `CHECK` line stays unnoticed. We report the
// line as an error. A test that needs both checks uses one test line for each of them.
static bool _hasBothFileCheckAndDiag(const TestOptions& options)
{
    String prefix;
    return options.getFileCheckPrefix(prefix) && options.getDiagTestPrefix(prefix);
}

// Returns the path of the `.expected` file that belongs to the test line `subTestIndex` of
// `filePath`, when that line has `filecheck=` or `diag=` and so never reads the file.
// Returns an empty string when there is no such file.
//
// Consider a file with two test lines:
//
//     //TEST:SIMPLE(filecheck=CHECK): -target spirv
//     //TEST:SIMPLE(diag=CHECK): -target hlsl
//
// Output of line 1 is checked with the annotations, and `foo.slang.1.expected` is never read. The
// file is dead, and it can show an old output format that misleads people.
//
// For line 0 the stem is `filePath` itself, so `foo.slang.expected` is also the shared file that
// `_readTestFile` falls back to for any other line that has no file of its own. We do not report
// the file when such a line exists, because the file is in use.
static String _findUnusedExpectedFile(
    const String& filePath,
    Index subTestIndex,
    const FileTestList& testList)
{
    // A disabled line may be enabled again later, and then it reads the file.
    const TestOptions& options = testList.tests[subTestIndex].options;
    if (!options.isEnabled || _readsExpectedFile(options))
        return String();

    StringBuilder stem;
    stem << filePath;
    if (subTestIndex != 0)
        stem << "." << subTestIndex;
    String expectedPath = stem.produceString() + ".expected";
    if (!File::exists(expectedPath))
        return String();

    if (subTestIndex == 0)
    {
        for (Index i = 1; i < testList.tests.getCount(); i++)
        {
            if (_readsExpectedFile(testList.tests[i].options) &&
                !File::exists(filePath + "." + String(i) + ".expected"))
                return String();
        }
    }
    return expectedPath;
}

// Insert a subtest index into a test name, after the file path but before any suffix.
// e.g., "foo.slang (vk)" with index 0 -> "foo.slang.0 (vk)"
static String insertSubtestIndex(const String& testName, int index)
{
    Index spacePos = testName.indexOf(' ');
    StringBuilder result;
    if (spacePos >= 0)
    {
        result << testName.subString(0, spacePos) << "." << index
               << testName.subString(spacePos, testName.getLength() - spacePos);
    }
    else
    {
        result << testName << "." << index;
    }
    return result.produceString();
}

// Check if a prefix specifies a subtest index (e.g., "foo.slang.1" or "foo.slang.0")
// Returns the subtest index if found, or -1 if not a subtest prefix.
// Returns true if an entry of `entries` is the whole name of the test, for example
// `tests/compute/parameter-block.slang (llvm)`. An entry that is a path or a path with an index
// (`foo.slang.1`) selects the tests of a file or of a line, and an entry with the target selects
// the one copy of a line for that target.
static bool _isTestNameInList(const List<String>& entries, const UnownedStringSlice& testName)
{
    for (const auto& entry : entries)
    {
        if (entry.getUnownedSlice() == testName)
            return true;
    }
    return false;
}

// The index that names a test in the test list, and in the command line entries that select it.
//
// The test of one target of a line has the index of that line, so that the name
// `foo.slang.1 (vk)` says "the line 1 for the target vk", and it does not depend on the APIs that
// the machine has. The target tells the tests of one line apart. Any other test has its position in
// the list.
static Index _getTestNameIndex(const TestOptions& options, Index positionInList)
{
    return options.sourceIndex >= 0 ? options.sourceIndex : positionInList;
}

// Returns the path that the file output of a test has as its prefix, for example `foo.slang.1`. The
// test of one target of a line adds the target (`foo.slang.1.vk`), because the tests of one line
// have the same name index, and they must not write the same files.
static String _getTestOutputStem(
    const String& filePath,
    const TestOptions& options,
    Index positionInList)
{
    StringBuilder stem;
    stem << filePath;
    const Index nameIndex = _getTestNameIndex(options, positionInList);
    if (nameIndex != 0)
        stem << "." << nameIndex;
    if (options.sourceIndex >= 0 && options.target)
        stem << "." << getTestTarget(options.target).label;
    return stem.produceString();
}

// A test that the scheduler orders by its device key: a subtest of a test file, or a unit test.
// The scheduler collects all the tests, sorts them by the key, and runs them in this order.
struct ScheduledTest
{
    /// True for a test that has `id=`. These tests are before all the other tests, so a test with
    /// `wait=` starts after all the tests that it can wait for. See TestIdState.
    bool hasId = false;

    /// The tests with the same key use the same device. The key is empty when the test needs no
    /// GPU device. See _getDeviceOrderKey.
    String deviceKey;

    /// The position of the file of the test in the list of files that slang-test runs. It is
    /// the shuffled order with `-shuffle-tests`, the order of the test prefixes with
    /// `-explicit-test-order`, and the alphabetical order otherwise. It orders the tests that have
    /// the same device key. A unit test has the position -1, so it runs before the tests of the
    /// files that have the same key. The slowest tests are unit tests, and they need to start
    /// early.
    Index fileOrder = 0;

    /// The position of the test in the run order of its file or of its unit test module, to keep
    /// the order of the tests of one file.
    Index subTestIndex = 0;

    /// Runs the test and records the result. Many threads can call it at the same time.
    std::function<void()> run;
};

/// The tests that `_runTestsOnFile` collects, and the unit tests. Many threads add to it.
struct ScheduledTestList
{
    std::mutex mutex;
    List<ScheduledTest> tests;
};

// Returns the key of the device that a test uses, or an empty string if the test does not need a
// GPU device, or if `-order-by-device` is off. A test uses the render APIs `usedApis`, and the
// options `args` of its test line. A unit test has no options. The tests with the same key can
// share one device, so running them one after the other makes a test process create each device
// once.
//
// The key has the render API and the options of the test line that change the device (see
// `DeviceCache::makeKey` in render-test). The key only orders the tests. A wrong key makes the
// order worse, but it never changes what a test does.
//
// Consider the test line `//TEST:COMPARE_COMPUTE:-dx12 -dx12-experimental`. The key is the
// number of Direct3D 12, then `x`, which marks the experimental features.
static String _getDeviceOrderKey(
    TestContext* context,
    RenderApiFlags usedApis,
    const List<String>& args)
{
    if (!context->options.orderByDevice)
        return String();

    // These APIs use a device from the cache of render-test. CPU devices are cheap, so they are
    // not cached.
    const RenderApiFlags kDeviceApis = RenderApiFlag::Vulkan | RenderApiFlag::D3D12 |
                                       RenderApiFlag::D3D11 | RenderApiFlag::Metal |
                                       RenderApiFlag::WebGPU | RenderApiFlag::CUDA;

    const RenderApiFlags apis = usedApis & kDeviceApis;
    if (!apis)
        return String();

    // A test that uses several APIs has the first one in the key.
    const int apiIndex = ByteEncodeUtil::calcMsb8(apis);

    bool hasExperimentalFeatures = false;
    bool hasValidation = false;
    String nvapiSlot;
    for (Index i = 0; i < args.getCount(); i++)
    {
        if (args[i] == "-dx12-experimental")
            hasExperimentalFeatures = true;
        else if (args[i] == "-enable-debug-layers")
            hasValidation = true;
        else if (args[i] == "-nvapi-slot" && i + 1 < args.getCount())
            nvapiSlot = args[i + 1];
    }

    StringBuilder key;
    key << char('0' + apiIndex / 10) << char('0' + apiIndex % 10)
        << (hasExperimentalFeatures ? 'x' : '-') << (hasValidation ? 'v' : '-') << nvapiSlot;
    return key.produceString();
}

// Returns the device key of a test of a file. A test that runs `slangi` does not take
// render-test's `-device-group`. Its API is a used API only so that the test is ignored when that
// API is unavailable, so the test has no cached device to order by.
static String _getDeviceOrderKey(TestContext* context, const TestDetails& test)
{
    if (_isSlangiCommand(test.options.command))
        return String();
    return _getDeviceOrderKey(context, test.requirements.usedRenderApiFlags, test.options.args);
}

// Runs one test and records the result. A failed test goes to the list of the tests that we run
// again, and the counters of the consecutive passes and failures change. The caller has started
// the scope of the test in the reporter.
static void _runTestAndRecordResult(
    TestContext* context,
    const String& filePath,
    const String& outputStem,
    const String& testName,
    const TestOptions& options)
{
    TestResult testResult = runTest(context, filePath, outputStem, testName, options);
    if (testResult == TestResult::Fail && !context->options.disableRetries &&
        !context->getTestReporter()->isExpectedFailure(testName))
    {
        RefPtr<FileTestInfoImpl> fileTestInfo = new FileTestInfoImpl();
        fileTestInfo->filePath = filePath;
        fileTestInfo->testName = testName;
        fileTestInfo->outputStem = outputStem;
        fileTestInfo->options = options;

        std::lock_guard lock(context->mutexFailedTests);
        context->failedFileTests.add(fileTestInfo);

        // Mark test as pending retry - it won't be counted in statistics yet
        context->getTestReporter()->addResult(TestResult::PendingRetry);
    }
    else
    {
        context->getTestReporter()->addResult(testResult);
    }

    // Track consecutive failures for early abort on systemic issues
    if (testResult == TestResult::Fail || testResult == TestResult::PendingRetry)
        context->reportTestFailure();
    else if (testResult == TestResult::Pass)
        context->reportTestPass();
}

// Tells when the tests that have one `id=` in a file have finished, so that the tests that name
// the id with `wait=` can start. For example, a test can read a module that an earlier test of the
// same file writes:
//
//     //TEST:COMPILE(id=module): a.slang -o a.slang-module
//     //TEST:COMPARE_COMPUTE(targets=all, wait=module): -xslang -r -xslang a.slang-module
//
// A line with `targets=` gives one test for each target, so an id can name many tests, and a
// waiting test starts after all of them. `_runTestsOnFile` counts the tests of an id when it
// gathers them, and the threads that run the tests only wait and signal.
class TestIdState
{
public:
    /// Counts one more test with this id.
    void addTest() { m_pendingCount++; }

    /// Tells that one test with this id has finished.
    void finishTest()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (--m_pendingCount == 0)
            m_condition.notify_all();
    }

    /// Blocks until all the tests with this id have finished.
    void waitUntilFinished()
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_condition.wait(lock, [&] { return m_pendingCount == 0; });
    }

private:
    std::mutex m_mutex;
    std::condition_variable m_condition;
    int m_pendingCount = 0;
};

typedef Dictionary<String, std::shared_ptr<TestIdState>> TestIdStateMap;

// Returns the reason why the `wait=` of a test is wrong, or an empty string if it is right.
//
// The scheduler puts the tests that have `id=` before all the other tests, and the threads take the
// tests in this order. So a test that waits cannot wait for ever: the tests that it waits for are
// before it in the order, and they do not wait themselves. The check of the device key below is
// not needed for this order. `maxDeviceKeyOfId` has the highest device key of the tests of each
// id of the file.
static String _getWaitError(
    const TestOptions& options,
    const String& deviceKey,
    const Dictionary<String, String>& maxDeviceKeyOfId)
{
    const List<String> waitIds = options.getWaitIds();
    if (waitIds.getCount() && options.getId().getLength())
        return "A test line cannot have both 'id=' and 'wait='.";
    for (const auto& id : waitIds)
    {
        String maxDeviceKey;
        if (!maxDeviceKeyOfId.tryGetValue(id, maxDeviceKey))
            return String("'wait=") + id + "' names an id that no test line of this file has.";
        if (deviceKey < maxDeviceKey)
            return String("'wait=") + id +
                   "' names a test that needs a device that runs after the device of this test.";
    }
    return String();
}

// Gathers the tests of a file and adds the tests that run to `scheduledTests`. The tests that do
// not run, and the tests with an error in the test line, report their result here. `fileOrder` is
// the position of the file in the list of files.
static SlangResult _runTestsOnFile(
    TestContext* context,
    String filePath,
    Index fileOrder,
    ScheduledTestList& scheduledTests)
{
    // Gather a list of tests to run
    FileTestList testList;

    SLANG_RETURN_ON_FAIL(_gatherTestsForFile(filePath, &testList, context));

    if (testList.tests.getCount() == 0)
    {
        // Test was explicitly ignored
        return SLANG_OK;
    }

    // Note cases where a test file exists, but we found nothing to run
    if (testList.tests.getCount() == 0)
    {
        context->getTestReporter()->addTest(filePath, TestResult::Ignored);
        return SLANG_OK;
    }

    RenderApiFlags apiUsedFlags = 0;
    RenderApiFlags explictUsedApiFlags = 0;

    {
        // We can get the test info for each of them
        for (auto& testDetails : testList.tests)
        {
            // A line with targets does not run. The test of each target has its own requirements.
            if (_isMultiTargetLine(testDetails.options))
                continue;

            auto& requirements = testDetails.requirements;

            // Collect what the test needs (by setting restRequirements the test isn't actually run)
            context->setTestRequirements(&requirements);
            runTest(context, filePath, filePath, filePath, testDetails.options);


            apiUsedFlags |= requirements.usedRenderApiFlags;
            explictUsedApiFlags |= (requirements.explicitRenderApi != RenderApiType::Unknown)
                                       ? (RenderApiFlags(1) << int(requirements.explicitRenderApi))
                                       : 0;
        }
        context->setTestRequirements(nullptr);
    }

    SLANG_ASSERT((apiUsedFlags & explictUsedApiFlags) == explictUsedApiFlags);

    // If synthesized tests are wanted look into adding them
    // We synthesize for all configured APIs, not just available ones - _canIgnore will
    // report unavailable ones as "Ignored" so users see why a test didn't run.
    if (context->options.synthesizedTestApis)
    {
        List<TestDetails> synthesizedTests;

        // The lines with targets (the lines of the COMPARE_COMPUTE commands) make their tests
        // first.
        RenderApiFlags targetApis = 0;
        _calcTargetTests(context, testList.tests, synthesizedTests, targetApis);

        // What render options do we want to synthesize
        RenderApiFlags missingApis =
            (~(apiUsedFlags | targetApis)) & context->options.synthesizedTestApis;

        // const Index numInitialTests = testList.tests.getCount();

        while (missingApis)
        {
            const int index = ByteEncodeUtil::calcMsb8(missingApis);
            SLANG_ASSERT(index >= 0 && index <= int(RenderApiType::CountOf));

            const RenderApiType synthRenderApiType = RenderApiType(index);

            _calcSynthesizedTests(context, synthRenderApiType, testList.tests, synthesizedTests);

            // Disable the bit
            missingApis &= ~(RenderApiFlags(1) << index);
        }

        // Add all the synthesized tests
        testList.tests.addRange(synthesizedTests);
    }

    if (context->options.synthesizeCompileTargets)
    {
        List<TestDetails> compileTargetTests;
        _calcSynthesizedCompileTargetTests(context, filePath, testList.tests, compileTargetTests);
        testList.tests.addRange(compileTargetTests);
    }

    // If explicit test order is requested, reorder subtests by prefix order
    List<Index> testOrder;
    for (Index i = 0; i < testList.tests.getCount(); i++)
        testOrder.add(i);

    if (context->options.explicitTestOrder && context->options.testPrefixes.getCount() > 0)
    {
        auto& prefixes = context->options.testPrefixes;
        auto getTestPrefixIndex = [&](Index testIdx) -> Index
        {
            // Build the name of this test, as the loop below does
            const TestOptions& testOptions = testList.tests[testIdx].options;
            const Index nameIndex = _getTestNameIndex(testOptions, testIdx);
            StringBuilder stem;
            stem << filePath;
            if (nameIndex != 0)
                stem << "." << nameIndex;
            String outputStem = stem.produceString();

            for (Index i = 0; i < prefixes.getCount(); i++)
            {
                // Check if prefix matches this specific subtest
                if (TestToolUtil::entryMatchesSubtest(prefixes[i], filePath, outputStem, nameIndex))
                    return i;
            }
            return prefixes.getCount();
        };

        std::stable_sort(
            testOrder.begin(),
            testOrder.end(),
            [&](Index a, Index b) { return getTestPrefixIndex(a) < getTestPrefixIndex(b); });
    }

    // With `-compile-test false`, a COMPILE line runs only to prepare the input of a line that
    // needs an API, so we need to know whether this file has such a line (see
    // _hasRunnableApiTest).
    const bool fileHasRunnableApiTest =
        !context->options.compileTest && _hasRunnableApiTest(context, testList.tests);

    // The highest device key of the tests of each id. The ids are only in this file. See
    // _getWaitError.
    Dictionary<String, String> maxDeviceKeyOfId;
    for (const auto& test : testList.tests)
    {
        const String id = test.options.getId();
        if (_isMultiTargetLine(test.options) || id.getLength() == 0)
            continue;
        const String key = _getDeviceOrderKey(context, test);
        String& maxKey = maxDeviceKeyOfId.getOrAddValue(id, String());
        if (maxKey < key)
            maxKey = key;
    }

    // The state of each id. See TestIdState.
    TestIdStateMap idStates;
    auto getIdState = [&](const String& id)
    {
        std::shared_ptr<TestIdState> state;
        if (!idStates.tryGetValue(id, state))
        {
            state = std::make_shared<TestIdState>();
            idStates.add(id, state);
        }
        return state;
    };

    // We have found a test to run!
    for (Index orderIdx = 0; orderIdx < testOrder.getCount(); orderIdx++)
    {
        // Stop scheduling new tests if too many consecutive failures suggest a systemic issue.
        if (context->stopSchedulingTests.load())
            return SLANG_OK;

        Index subTestIndex = testOrder[orderIdx];
        auto& testDetails = testList.tests[subTestIndex];

        // A line with targets does not run. The test of each target is in the list after the lines.
        if (_isMultiTargetLine(testDetails.options))
        {
            continue;
        }

        // When -only-synthesized is set, only run synthesized compile-target tests
        if (context->options.onlySynthesized &&
            !(testDetails.options.isSynthesized && testDetails.options.command == "COMPILE_TARGET"))
        {
            continue;
        }

        // Work out the test stem

        const Index nameIndex = _getTestNameIndex(testDetails.options, subTestIndex);
        StringBuilder nameStem;
        nameStem << filePath;
        if (nameIndex != 0)
        {
            nameStem << "." << nameIndex;
        }
        const String outputStem = _getTestOutputStem(filePath, testDetails.options, subTestIndex);

        // Work out the test name - taking into account render api / if synthesized
        StringBuilder testName(nameStem);

        const auto& requirements = testDetails.requirements;

        // For synthesized compile-target tests, show the render API name
        if (testDetails.options.isSynthesized && testDetails.options.command == "COMPILE_TARGET")
        {
            RenderApiType renderApi = _getRenderApiFromArgs(testDetails.options.args);
            if (renderApi != RenderApiType::Unknown)
            {
                testName << " (" << RenderApiUtil::getApiName(renderApi) << ")";
            }
        }

        // A test line with `targets=` shows its target. The label tells `vk` from `glsl`,
        // which use the same render API.
        if (testDetails.options.target)
        {
            testName << " (" << getTestTarget(testDetails.options.target).label << ")";
        }
        // Display list of used apis on render test
        else if (requirements.usedRenderApiFlags)
        {
            RenderApiFlags usedFlags = requirements.usedRenderApiFlags;
            testName << " (";
            bool isPrev = false;
            while (usedFlags)
            {
                const int index = ByteEncodeUtil::calcMsb8(usedFlags);
                const RenderApiType renderApiType = RenderApiType(index);
                if (isPrev)
                {
                    testName << ",";
                }
                testName << RenderApiUtil::getApiName(renderApiType);

                // Disable bit
                usedFlags &= ~(RenderApiFlags(1) << index);
                isPrev = true;
            }
            testName << ")";
        }

        // Per-subtest exclusion, and it has to happen HERE rather than in
        // shouldRunTest(): that runs before subtests are expanded, so it can
        // only see the source path. A synthesized variant such as
        // `tests/compute/parameter-block.slang (llvm)` can crash the
        // worker outright, which also rules out -expected-failure-list —
        // that reclassifies a result only after the test returns, and this
        // one never does. The skip must be pre-dispatch, so it is.
        if (_isTestNameInList(context->options.excludePrefixes, testName.getUnownedSlice()) ||
            _isTestNameInList(context->options.skipList, testName.getUnownedSlice()) ||
            TestToolUtil::isSubtestExcluded(
                context->options.excludePrefixes,
                context->options.skipList,
                filePath,
                nameStem,
                nameIndex))
        {
            if (context->options.verbosity >= VerbosityLevel::Info)
            {
                StringBuilder msg;
                msg << "skipping excluded subtest: " << testName;
                context->getTestReporter()->message(TestMessageType::Info, msg.produceString());
            }
            continue;
        }

        // Check if any prefix is more specific than the file path (has subtest index).
        // If so, filter to only run tests whose outputStem matches the prefix.
        if (context->options.testPrefixes.getCount() > 0)
        {
            bool matchesSpecificPrefix = false;
            bool hasSpecificPrefix = false;

            for (auto& p : context->options.testPrefixes)
            {
                // Two separate questions, and only the second is the shared
                // matching rule: whether the entry NAMES a subtest at all
                // (which arms the filter), and whether it matches THIS one.
                if (TestToolUtil::getSubtestIndex(p, filePath) >= 0)
                {
                    hasSpecificPrefix = true;
                }
                if (TestToolUtil::entryMatchesSubtest(p, filePath, nameStem, nameIndex))
                {
                    matchesSpecificPrefix = true;
                    break;
                }
            }

            if (hasSpecificPrefix && !matchesSpecificPrefix)
            {
                continue;
            }
        }

        // In dry-run mode, just print the test name without running
        if (context->options.dryRun)
        {
            // For the first test, show .0 suffix only if there are multiple tests
            // so users know what to type to select just this test
            if (nameIndex == 0 && testList.tests.getCount() > 1)
            {
                printf("%s\n", insertSubtestIndex(testName, 0).getBuffer());
            }
            else
            {
                printf("%s\n", testName.getBuffer());
            }
            continue;
        }

        // A `.expected` file that the test line never reads is an error, so that
        // such files do not stay in the repository.
        const String unusedExpectedFile =
            (testDetails.options.isSynthesized || testDetails.options.target)
                ? String()
                : _findUnusedExpectedFile(filePath, subTestIndex, testList);
        const bool canIgnore = _canIgnore(context, testDetails, fileHasRunnableApiTest);
        const bool hasBothFileCheckAndDiag = _hasBothFileCheckAndDiag(testDetails.options);
        const String deviceKey = _getDeviceOrderKey(context, testDetails);
        const String waitError = _getWaitError(testDetails.options, deviceKey, maxDeviceKeyOfId);

        // A test that runs waits in the list of the scheduler. The tests that do not run, and the
        // tests with an error in the test line, report their result here.
        if (!canIgnore && !hasBothFileCheckAndDiag && unusedExpectedFile.getLength() == 0 &&
            waitError.getLength() == 0)
        {
            TestOptions options = testDetails.options;
            if (deviceKey.getLength())
            {
                // The group tells the test process that the tests of this device key run now, so
                // that it can release the devices of the earlier keys. See
                // DeviceCache::enterGroup.
                options.args.add("-device-group");
                options.args.add(deviceKey);
            }
            const String testNameString = testName.produceString();

            // The tests of an id add to its count while we gather, and no test runs before we
            // have gathered all the tests. A test that waits for an id that has no test that runs
            // finds a count of zero, and it does not wait.
            List<std::shared_ptr<TestIdState>> waitStates;
            for (const auto& id : testDetails.options.getWaitIds())
                waitStates.add(getIdState(id));
            std::shared_ptr<TestIdState> ownState;
            const String id = testDetails.options.getId();
            if (id.getLength())
            {
                ownState = getIdState(id);
                ownState->addTest();
            }

            ScheduledTest scheduledTest;
            scheduledTest.hasId = id.getLength() != 0;
            scheduledTest.deviceKey = deviceKey;
            scheduledTest.fileOrder = fileOrder;
            scheduledTest.subTestIndex = orderIdx;
            scheduledTest.run = [=]()
            {
                for (const auto& state : waitStates)
                    state->waitUntilFinished();

                TestReporter::TestScope scope(context->getTestReporter(), testNameString);
                _runTestAndRecordResult(context, filePath, outputStem, testNameString, options);

                if (ownState)
                    ownState->finishTest();
            };

            std::lock_guard<std::mutex> lock(scheduledTests.mutex);
            scheduledTests.tests.add(scheduledTest);
            continue;
        }

        // Report the test and run/ignore
        {
            TestReporter::TestScope scope(context->getTestReporter(), testName);

            TestResult testResult = TestResult::Fail;

            // If this test can be ignored
            if (canIgnore)
            {
                testResult = TestResult::Ignored;
                context->getTestReporter()->addResult(testResult);
            }
            else if (hasBothFileCheckAndDiag)
            {
                context->getTestReporter()->message(
                    TestMessageType::TestFailure,
                    "'filecheck=' and 'diag=' cannot be used on the same test line, because only "
                    "the 'diag=' check runs. Use one test line for each of them.\n");
                context->getTestReporter()->addResult(TestResult::Fail);
                context->reportTestFailure();
            }
            else if (waitError.getLength())
            {
                context->getTestReporter()->messageFormat(
                    TestMessageType::TestFailure,
                    "%s\n",
                    waitError.getBuffer());
                context->getTestReporter()->addResult(TestResult::Fail);
                context->reportTestFailure();
            }
            else
            {
                SLANG_ASSERT(unusedExpectedFile.getLength() != 0);
                context->getTestReporter()->messageFormat(
                    TestMessageType::TestFailure,
                    "'%s' is never read, because this test line uses 'filecheck=' or 'diag='. "
                    "Remove the file, or remove 'filecheck=' or 'diag=' from the test line.\n",
                    unusedExpectedFile.getBuffer());
                context->getTestReporter()->addResult(TestResult::Fail);
                context->reportTestFailure();
            }
        }
    }

    return SLANG_OK;
}


static bool endsWithAllowedExtension(TestContext* /*context*/, String filePath)
{
    char const* allowedExtensions[] = {
        ".slang.md", ".slang", ".hlsl", ".fx",   ".glsl",     ".vert", ".frag",
        ".geom",     ".tesc",  ".tese", ".comp", ".internal", ".ahit", ".chit",
        ".miss",     ".rgen",  ".c",    ".cpp",  ".cu",
    };

    for (auto allowedExtension : allowedExtensions)
    {
        if (filePath.endsWith(allowedExtension))
            return true;
    }

    return false;
}

static bool shouldRunTest(TestContext* context, String filePath)
{
    if (!endsWithAllowedExtension(context, filePath))
        return false;

    // Check exclude prefixes first - if any match, skip the test
    for (auto& excludePrefix : context->options.excludePrefixes)
    {
        if (filePath.startsWith(excludePrefix))
        {
            if (context->options.verbosity == VerbosityLevel::Verbose)
            {
                context->getTestReporter()->messageFormat(
                    TestMessageType::Info,
                    "%s file is excluded from the test because it is found from the exclusion "
                    "list\n",
                    filePath.getBuffer());
            }
            return false;
        }
    }

    // Check skip list - if any entry matches, skip the test
    for (auto& skipEntry : context->options.skipList)
    {
        if (filePath.startsWith(skipEntry))
        {
            if (context->options.verbosity == VerbosityLevel::Verbose)
            {
                context->getTestReporter()->messageFormat(
                    TestMessageType::Info,
                    "%s file is skipped because it is found in the skip list\n",
                    filePath.getBuffer());
            }
            return false;
        }
    }

    if (!context->options.testPrefixes.getCount())
    {
        return true;
    }

    // If we have prefixes, it has to match one of them
    for (auto& p : context->options.testPrefixes)
    {
        if (filePath.startsWith(p))
        {
            return true;
        }
        // Also match if the prefix specifies a subtest index
        // (e.g., prefix "foo.slang.1" should include file "foo.slang")
        if (TestToolUtil::getSubtestIndex(p, filePath) >= 0)
        {
            return true;
        }
    }
    return false;
}

void getFilesInDirectory(String directoryPath, List<String>& files)
{
    {
        List<String> localFiles;
        DirectoryUtil::findFiles(directoryPath, localFiles);
        files.addRange(localFiles);
    }
    {
        List<String> subDirs;
        DirectoryUtil::findDirectories(directoryPath, subDirs);
        for (auto subDir : subDirs)
        {
            getFilesInDirectory(subDir, files);
        }
    }
}

template<typename F>
void runTestsInParallel(TestContext* context, int count, const F& f)
{
    auto originalReporter = context->getTestReporter();

    // Pre-create test-server processes sequentially to avoid concurrent fork() issues.
    // This eliminates the thundering herd problem when all threads start simultaneously.
    if (context->options.defaultSpawnType == SpawnType::UseTestServer ||
        context->options.defaultSpawnType == SpawnType::UseFullyIsolatedTestServer)
    {
        for (int threadId = 0; threadId < context->options.serverCount; threadId++)
        {
            context->setThreadIndex(threadId);
            context->getOrCreateJSONRPCConnection();
        }
    }

    std::atomic<int> consumePtr;
    consumePtr = 0;
    auto threadFunc = [&](int threadId)
    {
        TestReporter reporter;
        reporter.init(context->options, true);
        TestReporter::SuiteScope suiteScope(&reporter, "tests");
        context->setThreadIndex(threadId);
        context->setTestReporter(&reporter);
        do
        {
            if (context->stopSchedulingTests.load())
                break;
            int index = consumePtr.fetch_add(1);
            if (index >= count)
                break;
            f(index);
        } while (true);
        {
            std::lock_guard<std::mutex> lock(context->mutex);
            originalReporter->consolidateWith(&reporter);
        }
        context->setTestReporter(nullptr);
    };
    List<std::thread> threads;
    for (int threadId = 0; threadId < context->options.serverCount; threadId++)
    {
        threads.add(std::thread(threadFunc, threadId));
    }
    for (auto& t : threads)
        t.join();
    context->setTestReporter(originalReporter);
}

// Runs the tests in the order of their device key. The tests that need no GPU device have the
// empty key, so they run first.
//
// The threads take the tests one after the other from the same sorted list. So at one time, all
// test processes work on the same device or on the next one. A process creates each device once,
// and does not switch between devices. In the order of the files, each process uses every API,
// and the device cache creates and destroys devices again and again.
static void runTestsInDeviceOrder(
    TestContext* context,
    List<ScheduledTest>& scheduledTests,
    bool useMultiThread)
{
    // The threads add the tests in a random order. The tests that have `id=` come first, then we
    // sort by the device key, then by the position of the file, and then by the position in the
    // file. A test with `wait=` has no `id=`, so it is after all the tests that it waits for. The
    // tests of one device key follow the order of the files, so `-shuffle-tests` shuffles them
    // inside the group of the key, and the order is the same in each run.
    scheduledTests.sort(
        [](const ScheduledTest& a, const ScheduledTest& b)
        {
            if (a.hasId != b.hasId)
                return a.hasId;
            if (a.deviceKey != b.deviceKey)
                return a.deviceKey < b.deviceKey;
            if (a.fileOrder != b.fileOrder)
                return a.fileOrder < b.fileOrder;
            return a.subTestIndex < b.subTestIndex;
        });

    if (useMultiThread)
    {
        runTestsInParallel(
            context,
            (int)scheduledTests.getCount(),
            [&](int index) { scheduledTests[index].run(); });
    }
    else
    {
        for (auto& test : scheduledTests)
        {
            if (context->stopSchedulingTests.load())
                break;
            test.run();
        }
    }
}

// Returns true when `runTestsInDirectory` runs the tests on several threads, with one test server
// for each thread.
static bool _runsTestsInParallel(TestContext* context)
{
    switch (context->options.defaultSpawnType)
    {
    case SpawnType::UseFullyIsolatedTestServer:
    case SpawnType::UseTestServer:
        return context->options.serverCount > 1;
    default:
        return false;
    }
}

// Runs the test files and the unit tests `unitTests`. A caller can only give unit tests when
// `_runsTestsInParallel` is true.
//
// The first pass gathers the tests of all the files, and adds them to the unit tests in one list.
// The second pass sorts the list by the device key and runs it. A unit test and a test of a file
// are the same kind of item for the scheduler: the key comes from the render APIs of the test.
void runTestsInDirectory(TestContext* context, List<ScheduledTest> unitTests)
{
    List<String> files;
    getFilesInDirectory(context->options.testDir, files);

    // Also add any test prefixes that point to actual files outside the test directory
    for (const auto& testPrefix : context->options.testPrefixes)
    {
        if (File::exists(testPrefix))
        {
            // Avoid duplicates - only add if not already in the list
            if (files.indexOf(testPrefix) == Index(-1))
            {
                files.add(testPrefix);
            }
        }
    }

    // NTFS on Windows stores files in sorted order but not on Linux/Macos.
    // Because of that, the testing on Linux/Macos were randomly failing, which
    // is a good thing because it reveals problems. But it is useless
    // if we cannot reproduce the failures deterministically.
    // https://github.com/shader-slang/slang/issues/7388

    files.sort();

    // If asked, shuffle the list using seed for deterministic behavior.
    if (context->options.shuffleTests)
    {
        std::mt19937 mt(context->options.shuffleSeed);
        std::shuffle(files.begin(), files.end(), mt);
    }

    // If explicit test order is requested, reorder tests by the order of their matching prefixes.
    // Tests matching the same prefix maintain alphabetical order (from the sort above).
    // Tests not matching any prefix appear at the end in alphabetical order.
    if (context->options.explicitTestOrder && context->options.testPrefixes.getCount() > 0)
    {
        auto& prefixes = context->options.testPrefixes;
        auto getPrefixIndex = [&](const String& filePath) -> Index
        {
            for (Index i = 0; i < prefixes.getCount(); i++)
            {
                if (filePath.startsWith(prefixes[i]))
                {
                    return i;
                }
                // Also match subtest prefixes (e.g., "foo.slang.1" matches file "foo.slang")
                if (TestToolUtil::getSubtestIndex(prefixes[i], filePath) >= 0)
                {
                    return i;
                }
            }
            return prefixes.getCount(); // No match - put at end
        };

        // Use stable sort to preserve alphabetical order within same prefix
        std::stable_sort(
            files.begin(),
            files.end(),
            [&](const String& a, const String& b)
            { return getPrefixIndex(a) < getPrefixIndex(b); });
    }

    ScheduledTestList scheduledTestList;
    for (auto& unitTest : unitTests)
    {
        unitTest.fileOrder = -1;
        scheduledTestList.tests.add(unitTest);
    }

    auto processFile = [&](Index fileOrder)
    {
        const String file = files[fileOrder];
        if (shouldRunTest(context, file))
        {
            SlangResult result = _runTestsOnFile(context, file, fileOrder, scheduledTestList);
            if (SLANG_FAILED(result))
            {
                {
                    TestReporter::TestScope scope(context->getTestReporter(), file);
                    context->getTestReporter()->messageFormat(
                        TestMessageType::RunError,
                        "slang-test: unable to parse test (error code: 0x%08X)",
                        (unsigned int)result);

                    context->getTestReporter()->addResult(TestResult::Fail);
                }

                // Output there was some kind of error trying to run the tests on this file
                // fprintf(stderr, "slang-test: unable to parse test '%s'\n", file.getBuffer());
            }
        }
    };
    const bool useMultiThread = _runsTestsInParallel(context);
    SLANG_ASSERT(useMultiThread || unitTests.getCount() == 0);
    if (!useMultiThread)
    {
        for (Index fileOrder = 0; fileOrder < files.getCount(); fileOrder++)
        {
            processFile(fileOrder);
        }
    }
    else
    {
        runTestsInParallel(context, (int)files.getCount(), [&](int index) { processFile(index); });
    }

    runTestsInDeviceOrder(context, scheduledTestList.tests, useMultiThread);
}

static void _disableCPPBackends(TestContext* context)
{
    const SlangPassThrough cppPassThrus[] = {
        SLANG_PASS_THROUGH_GENERIC_C_CPP,
        SLANG_PASS_THROUGH_VISUAL_STUDIO,
        SLANG_PASS_THROUGH_CLANG,
        SLANG_PASS_THROUGH_GCC,
    };

    for (auto passThru : cppPassThrus)
    {
        context->availableBackendFlags &= ~(PassThroughFlags(1) << int(passThru));
        context->availableRenderApiFlags &= ~(RenderApiFlag::CPU);
        context->options.enabledApis &= ~(RenderApiFlag::CPU);
    }
}

static void _disableD3D12Backend(TestContext* context)
{
    context->options.enabledApis &= ~(RenderApiFlag::D3D12);
}

static TestResult _asTestResult(ToolReturnCode retCode)
{
    switch (retCode)
    {
    default:
        return TestResult::Fail;
    case ToolReturnCode::Success:
        return TestResult::Pass;
    case ToolReturnCode::Ignored:
        return TestResult::Ignored;
    }
}

/// The unit tests of one module, discovered and ready to run.
class UnitTestModuleRun
{
public:
    /// Loads `moduleName`, and collects the tests that `shouldRunTest` accepts.
    SlangResult load(TestContext* context, SpawnType spawnType, const char* moduleName)
    {
        m_context = context;
        m_spawnType = spawnType;
        m_moduleName = moduleName;

        ISlangSharedLibraryLoader* loader = DefaultSharedLibraryLoader::getSingleton();
        SLANG_RETURN_ON_FAIL(loader->loadSharedLibrary(
            Path::combine(context->dllDirectoryPath, moduleName).getBuffer(),
            m_moduleLibrary.writeRef()));

        UnitTestGetModuleFunc getModuleFunc =
            (UnitTestGetModuleFunc)m_moduleLibrary->findFuncByName("slangUnitTestGetModule");
        if (!getModuleFunc)
            return SLANG_FAIL;

        m_testModule = getModuleFunc();
        if (!m_testModule)
            return SLANG_FAIL;

        m_unitTestContext.slangGlobalSession = context->getSession();
        m_unitTestContext.workDirectory = "";
        // Intersect with probed available APIs so unit tests skip instead of fail
        // when the required device type is not present on the current machine.
        m_unitTestContext.enabledApis =
            context->options.enabledApis & _getAvailableRenderApiFlags(context);
        m_unitTestContext.enableDebugLayers = context->options.enableDebugLayers;
        m_unitTestContext.executableDirectory = context->exeDirectoryPath.getBuffer();
        m_unitTestContext.debugCallback = nullptr;

        // Discover all tests first.
        const auto testCount = m_testModule->getTestCount();
        for (SlangInt i = 0; i < testCount; i++)
        {
            auto testFunc = m_testModule->getTestFunc(i);
            auto testName = m_testModule->getTestName(i);
            const RenderApiFlags usedApis = m_testModule->getTestUsedApis(i);
            auto command =
                makeUnitTestKey(UnownedStringSlice(moduleName), UnownedStringSlice(testName));
            if (shouldRunTest(context, command))
                m_tests.add(TestItem{testFunc, testName, command, usedApis});
        }
        return SLANG_OK;
    }

    /// Returns the tests of the module in the form that `runTestsInDirectory` orders. The device
    /// key of a unit test comes from the render APIs that it declares, as for a test of a file.
    List<ScheduledTest> getScheduledTests()
    {
        List<ScheduledTest> scheduledTests;
        for (Index i = 0; i < m_tests.getCount(); i++)
        {
            ScheduledTest scheduledTest;
            scheduledTest.deviceKey =
                _getDeviceOrderKey(m_context, m_tests[i].usedApis, List<String>());
            scheduledTest.subTestIndex = i;
            scheduledTest.run = [this, i]() { runTest(i); };
            scheduledTests.add(scheduledTest);
        }
        return scheduledTests;
    }

    /// Runs the test with the given index. When the tests go through a test server, many threads
    /// can call this function at the same time.
    void runTest(Index index)
    {
        const TestItem& test = m_tests[index];
        if (m_context->options.dryRun)
        {
            printf("%s\n", test.command.getBuffer());
            return;
        }

        auto reporter = m_context->getTestReporter();
        TestOptions options;
        options.command = test.command;

        // A unit test that uses no API that `-api` has enabled, or that uses no API when
        // `-compile-test false` is set, belongs to another kind of job, so we do not spawn it.
        if (!m_context->canRunUnitTestUsingRenderApis(test.usedApis))
        {
            TestReporter::TestScope scopeTest(reporter, options.command);
            reporter->addResult(TestResult::Ignored);
            return;
        }

        if (m_spawnType == SpawnType::UseTestServer ||
            m_spawnType == SpawnType::UseFullyIsolatedTestServer)
        {
            TestServerProtocol::ExecuteUnitTestArgs args;
            args.enabledApis =
                m_context->options.enabledApis & _getAvailableRenderApiFlags(m_context);
            args.enableDebugLayers = m_context->options.enableDebugLayers;
            args.moduleName = m_moduleName;
            args.testName = test.testName;

            {
                TestReporter::TestScope scopeTest(reporter, options.command);
                ExecuteResult exeRes;
                // Initialize the ExecuteResult, otherwise we can get bogus
                // error results.
                exeRes.init();

                SlangResult rpcRes = _executeRPC(
                    m_context,
                    m_spawnType,
                    TestServerProtocol::ExecuteUnitTestArgs::g_methodName,
                    &args,
                    exeRes);
                auto testResult = _asTestResult(ToolReturnCode(exeRes.resultCode));

                bool isFailed = (SLANG_FAILED(rpcRes) || testResult == TestResult::Fail);

                // If the rpc failed, output an error message
                if (SLANG_FAILED(rpcRes))
                {
                    // The call never reached the test, so this is not a verdict about it. Tell the
                    // reporter, which needs to know a retry that skips the test is a real answer
                    // here rather than a skipped failure.
                    testResult = TestResult::Fail;
                    reporter->message(TestMessageType::RunError, "rpc failed");
                    reporter->noteDispatchFailure(options.command);
                }

                // Check for VVL errors in unit tests
                if (exeRes.debugLayer.getLength() > 0)
                {
                    testResult = TestResult::Fail;
                    reporter->message(TestMessageType::TestFailure, exeRes.debugLayer);
                }

                // If the test fails, output any output - which might give information about
                // individual tests that have failed.
                if (testResult == TestResult::Fail)
                {
                    String output = getOutput(exeRes);
                    reporter->message(TestMessageType::TestFailure, output.getBuffer());
                }

                // If the test failed and it is not an expected failure, add it to the list of
                // failed unit tests so that we can retry.
                // The expected-failure list is keyed by the reporter key, not the bare test
                // name, so the key is built by makeUnitTestKey() rather than chosen here. That
                // matters because choosing wrong has no visible symptom -- the lookup just never
                // matches, and the only cost is the pointless retry this gate exists to avoid.
                if (isFailed && !m_context->isRetry && !m_context->options.disableRetries &&
                    !m_context->getTestReporter()->isExpectedFailure(makeUnitTestKey(
                        UnownedStringSlice(m_moduleName),
                        test.testName.getUnownedSlice())))
                {
                    std::lock_guard lock(m_context->mutexFailedTests);
                    m_context->failedUnitTests.add(test.command);

                    // Mark test as pending retry - it won't be counted in statistics yet
                    reporter->addResult(TestResult::PendingRetry);
                }
                else
                {
                    reporter->addResult(testResult);
                }
            }
        }
        else
        {
            TestReporter::TestScope scopeTest(reporter, options.command);

            // TODO(JS): Problem here could be exception not handled properly across
            // shared library boundary.
            m_testModule->setTestReporter(reporter);

            // Clear any previous debug messages
            m_coreDebugCallback.clear();
            auto rhiDebugBridge = renderer_test::createRetainedCoreToRHIDebugBridge();
            m_unitTestContext.debugCallback = rhiDebugBridge.Ptr();
            renderer_test::ScopedCoreDebugCallback scopedDebugCallback(
                *rhiDebugBridge,
                &m_coreDebugCallback);

            try
            {
                slang_replayMarker(test.testName.getBuffer());
                test.testFunc(&m_unitTestContext);

                // Check for VVL errors after test completion
                String debugMessages = m_coreDebugCallback.getString();
                if (debugMessages.getLength() > 0)
                {
                    reporter->message(TestMessageType::TestFailure, debugMessages);
                    reporter->addResult(TestResult::Fail);
                }
            }
            catch (...)
            {
                reporter->message(
                    TestMessageType::TestFailure,
                    "Exception was thrown during execution");
                reporter->addResult(TestResult::Fail);
            }
        }
    }

    /// Runs all tests, on all the threads of `context` when the tests go through a test server.
    void runAll()
    {
        bool useMultiThread = false;
        if (m_spawnType == SpawnType::UseTestServer ||
            m_spawnType == SpawnType::UseFullyIsolatedTestServer)
        {
            if (m_context->options.serverCount > 1)
            {
                useMultiThread = true;
            }
        }

        if (useMultiThread)
        {
            runTestsInParallel(
                m_context,
                (int)m_tests.getCount(),
                [&](int index) { runTest(index); });
        }
        else
        {
            auto reporter = TestReporter::get();

            m_testModule->setTestReporter(reporter);

            for (Index i = 0; i < m_tests.getCount(); i++)
                runTest(i);
        }

        // Note `testModule->destroy()` is deliberately not called here. The registry it would empty
        // has process lifetime and is filled in once, by the module's load-time static
        // constructors, so this function must leave it intact for the retry pass to enumerate. (The
        // test server, which holds the same kind of module, releases its own copy from its
        // destructor at shutdown.)
        //
        // No unit test guards this: the cross-pass dlopen / static-constructor path it turns on
        // cannot be driven from an in-process SLANG_UNIT_TEST, so a real two-pass run under CI is
        // the only positive check. What does exist is a backstop -- reinstating the call would
        // leave every unit-test deferral unredeemed, and `TestReporter::reconcilePendingRetries()`
        // would then count them as failures. So the regression surfaces as red CI rather than as
        // the silent green it used to be, but only because that safety net is there. Do not "tidy
        // up" the missing destroy() on the assumption the unit tests cover it.
    }

private:
    struct TestItem
    {
        UnitTestFunc testFunc;
        String testName;
        String command;
        RenderApiFlags usedApis; ///< The render APIs that the test declares, or 0 for none
    };

    TestContext* m_context = nullptr;
    SpawnType m_spawnType = SpawnType::Default;
    const char* m_moduleName = nullptr;
    ComPtr<ISlangSharedLibrary> m_moduleLibrary;
    IUnitTestModule* m_testModule = nullptr;
    renderer_test::CoreDebugCallback m_coreDebugCallback;
    UnitTestContext m_unitTestContext;
    List<TestItem> m_tests;
};

/// Loads a DLL containing unit test functions and run them one by one.
///
/// A test declares the render APIs that it uses (SLANG_UNIT_TEST), and a test that declares
/// `NoRenderApi` is a compile test, so `-compile-test false` skips it.
static SlangResult runUnitTestModule(
    TestContext* context,
    SpawnType spawnType,
    const char* moduleName)
{
    UnitTestModuleRun run;
    SLANG_RETURN_ON_FAIL(run.load(context, spawnType, moduleName));
    run.runAll();
    return SLANG_OK;
}

static void cleanupRenderTestDeviceCache(TestContext& context)
{
    auto cleanFunc = context.getCleanDeviceCacheFunc("render-test");
    if (cleanFunc)
    {
        cleanFunc();
    }
}

SlangResult innerMain(int argc, char** argv)
{
    auto stdWriters = StdWriters::initDefaultSingleton();

    // The context holds useful things used during testing
    TestContext context;
    SLANG_RETURN_ON_FAIL(context.init(argv[0]))

    // Work out what backends/pass-thrus are available. The "Supported backends:" line is
    // informational and gated on verbosity, which is only known after Options::parse below, so we
    // accumulate it here and print it once options are parsed.
    StringBuilder supportedBackends;
    {
        SlangSession* session = context.getSession();

        for (int i = 0; i < SLANG_PASS_THROUGH_COUNT_OF; ++i)
        {
            const SlangPassThrough passThru = SlangPassThrough(i);
            if (passThru == SLANG_PASS_THROUGH_NONE)
            {
                continue;
            }

            if (SLANG_SUCCEEDED(session->checkPassThroughSupport(passThru)))
            {
                context.availableBackendFlags |= PassThroughFlags(1) << int(i);

                StringBuilder buf;

                auto name = TypeTextUtil::getPassThroughName(passThru);

                buf << " " << name;

                // Each token keeps its leading space, so the joined line reads "Supported
                // backends: a b". CI greps the literal "Supported backends: " (with the trailing
                // space), so this is load-bearing.
                supportedBackends << buf;
            }
        }
    }

    {
        SlangSession* session = context.getSession();

        const bool hasLlvm =
            SLANG_SUCCEEDED(session->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM));

        if (hasLlvm)
        {
            SLANG_RETURN_ON_FAIL(context.locateLLVMFileCheck());
        }
    }

    // Working out what renderApis is worked on on demand through
    // _getAvailableRenderApiFlags()

    {
        // We can set the slangc command line tool, to just use the function defined here
        context.setInnerMainFunc("slangc", &SlangCTool::innerMain);
    }

    {
        // We can set the slangc command line tool, to just use the function defined here
        context.setInnerMainFunc("slangi", &SlangITool::innerMain);
    }

    SLANG_RETURN_ON_FAIL(
        Options::parse(argc, argv, StdWriters::getOut(), StdWriters::getError(), &context.options));

    Options& options = context.options;

    // CI greps this at default (Info) verbosity, so suppress it only below Info (e.g. `-v
    // failure`).
    if (options.verbosity >= VerbosityLevel::Info)
    {
        StdWriters::getOut().print("Supported backends:%s\n", supportedBackends.getBuffer());

        // Log the server count together with the detected core count, so that a log shows
        // whether the count came from the machine or from `-server-count`.
        const unsigned int coreCount = std::thread::hardware_concurrency();
        StdWriters::getOut().print(
            "Test server count: %d (logical CPU cores: %s)\n",
            options.serverCount,
            coreCount == 0 ? "unknown" : String((int)coreCount).getBuffer());
    }

    context.setMaxTestRunnerThreadCount(options.serverCount);

    // Set up the prelude/s
    TestToolUtil::setSessionDefaultPreludeFromExePath(argv[0], context.getSession());

    if (options.outputMode == TestOutputMode::TeamCity)
    {
        // On TeamCity CI there is an issue with unix/linux targets where test system may be
        // different from the build system That we rely on having compilation tools present such
        // that on x64 systems we can build x86 binaries, and that appears to not always be the
        // case. For now we only allow CPP backends to run on x86_64 targets
#if SLANG_UNIX_FAMILY && !SLANG_PROCESSOR_X86_64
        _disableCPPBackends(&context);
#endif
    }

#if SLANG_PROCESSOR_X86
    // Disable d3d12 tests on x86 right now since dxc for 32-bit windows doesn't seem to recognize
    // sm_6_6.
    _disableD3D12Backend(&context);
#endif

    _reportDisabledDownstreamValidation(&context);

    // If -only-api-detection mode, run API detection and exit
    if (options.apiDetectionOnly)
    {
        // Create a TestReporter since _getAvailableRenderApiFlags may use it in verbose mode
        TestReporter reporter;
        SLANG_RETURN_ON_FAIL(reporter.init(options));
        context.setTestReporter(&reporter);

        _getAvailableRenderApiFlags(&context);

        // Print which APIs were not checked
        printf("Not checked:");
        bool anyNotChecked = false;
        for (int i = 0; i < int(RenderApiType::CountOf); ++i)
        {
            const RenderApiType apiType = RenderApiType(i);

            // An API was "not checked" if it's not available on this platform
            bool wasChecked = false;
            if (apiType == RenderApiType::CPU)
            {
                wasChecked = (context.availableBackendFlags & PassThroughFlag::Generic_C_CPP) != 0;
            }
            else
            {
                wasChecked = RenderApiUtil::calcHasApi(apiType);
            }

            if (!wasChecked)
            {
                auto name = RenderApiUtil::getApiName(apiType);
                printf(" %.*s", (int)name.getLength(), name.begin());
                anyNotChecked = true;
            }
        }
        if (!anyNotChecked)
        {
            printf(" (none)");
        }
        printf("\n");
        fflush(stdout);

        return SLANG_OK;
    }

    if (options.subCommand.getLength())
    {
        // Get the function from the tool
        auto func = context.getInnerMainFunc(options.binDir, options.subCommand);
        if (!func)
        {
            StdWriters::getError().print(
                "error: Unable to launch tool '%s'\n",
                options.subCommand.getBuffer());
            return SLANG_FAIL;
        }

        // Copy args to a char* list
        const auto& srcArgs = options.subCommandArgs;
        List<const char*> args;
        args.setCount(srcArgs.getCount());
        for (Index i = 0; i < srcArgs.getCount(); ++i)
        {
            args[i] = srcArgs[i].getBuffer();
        }

        return func(
            StdWriters::getSingleton(),
            context.getSession(),
            int(args.getCount()),
            args.getBuffer());
    }

    {
        // Setup the reporter
        TestReporter reporter;
        SLANG_RETURN_ON_FAIL(reporter.init(options));

        context.setTestReporter(&reporter);

        // If the files run on several threads, the unit tests run with them, and the scheduler
        // orders them by device key as the tests of the files.
        const char* const unitTestModuleNames[] = {"slang-unit-test-tool", "gfx-unit-test-tool"};
        const bool unitTestsRunWithFiles = _runsTestsInParallel(&context);
        {
            TestReporter::SuiteScope suiteScope(&reporter, "tests");

            UnitTestModuleRun unitTestModules[SLANG_COUNT_OF(unitTestModuleNames)];
            List<ScheduledTest> unitTests;
            if (unitTestsRunWithFiles)
            {
                for (Index i = 0; i < SLANG_COUNT_OF(unitTestModuleNames); i++)
                {
                    // A module that does not load has no tests, as when `runUnitTestModule`
                    // fails.
                    unitTestModules[i].load(
                        &context,
                        context.getFinalSpawnType(),
                        unitTestModuleNames[i]);
                    for (auto& unitTest : unitTestModules[i].getScheduledTests())
                        unitTests.add(unitTest);
                }
            }

            // Enumerate test files according to policy
            runTestsInDirectory(&context, unitTests);
        }

        // Run the unit tests (these are internal C++ tests - not specified via files in a
        // directory) They are registered with SLANG_UNIT_TEST macro.
        //
        // With `-compile-test false`, runUnitTestModule still runs the unit tests that declare an
        // enabled API, and it ignores the others.
        {
            TestReporter::SuiteScope suiteScope(&reporter, "unit tests");
            TestReporter::set(&reporter);

            for (bool isRetry : {false, true})
            {
                auto spawnType = context.getFinalSpawnType();
                context.isRetry = isRetry;
                if (isRetry)
                {
                    if (context.options.disableRetries || context.failedUnitTests.getCount() == 0)
                        break;

                    printf("Retrying unit tests...\n");
                    context.options.testPrefixes = context.failedUnitTests;
                    context.failedUnitTests.clear();
                }

                // Run the unit tests. On the first pass, they have run already, if the files ran
                // on several threads.
                if (isRetry || !unitTestsRunWithFiles)
                {
                    for (const char* moduleName : unitTestModuleNames)
                        runUnitTestModule(&context, spawnType, moduleName);
                }
            }

            TestReporter::set(nullptr);
        }

        // If we have a couple failed tests, they maybe intermittent failures due to parallel
        // excution or driver instability. We can try running them again. Debug build has more
        // instability at this moment, so we allow more retries.
        if (context.stopSchedulingTests.load())
        {
            fprintf(
                stderr,
                "\n*** Stopped scheduling new tests after too many consecutive failures.\n"
                "*** This usually indicates a systemic issue such as a GPU driver crash.\n"
                "*** Skipping retries for %d failed tests.\n\n",
                (int)context.failedFileTests.getCount());
            fflush(stderr);

            // Skipping the retries is right; dropping the results is not. A test deferred for
            // retry has only been recorded as "pending retry", which is a placeholder rather
            // than a verdict, and the retry loop below is what normally turns it into one. On
            // this branch that loop never runs, so before this the tests vanished:
            // m_failedTestCount stayed 0, didAllSucceed() returned true, and slang-test exited
            // 0 announcing "0% of tests passed (0/0)".
            //
            // The deferred tests still reach the totals: reconcilePendingRetries() below
            // turns every unredeemed deferral into a failure, which is the general form of
            // the rule this branch used to apply for itself. What it cannot supply is the
            // `aborted` term in the exit code -- an abort tripped on a path that deferred
            // nothing leaves reconcile with nothing to fail, and the run would exit 0 again.
        }

        if (!context.options.disableRetries && !context.stopSchedulingTests.load())
        {
#if _DEBUG
            static constexpr int kFailedTestLimitForRetry = 100;
#else
            static constexpr int kFailedTestLimitForRetry = 16;
#endif
            if (context.failedFileTests.getCount() <= kFailedTestLimitForRetry)
            {
                if (context.failedFileTests.getCount() > 0)
                    printf(
                        "Retrying %d failed tests...\n",
                        (int)context.failedFileTests.getCount());
                for (auto& test : context.failedFileTests)
                {
                    context.isRetry = true;
                    FileTestInfoImpl* fileTestInfo = static_cast<FileTestInfoImpl*>(test.Ptr());
                    TestReporter::SuiteScope suiteScope(&reporter, "tests");
                    TestReporter::TestScope scope(&reporter, fileTestInfo->testName);
                    auto newResult = runTest(
                        &context,
                        fileTestInfo->filePath,
                        fileTestInfo->outputStem,
                        fileTestInfo->testName,
                        fileTestInfo->options);
                    reporter.addResult(newResult);
                }
            }
            else
            {
                // If there are too many failed tests, don't bother retrying.
                printf(
                    "Too many failed tests for retry(%d) - setting all to failed\n",
                    (int)context.failedFileTests.getCount());
                fflush(stdout);
                // Left to reconcilePendingRetries() below, as on the abort branch above.
            }
        }

        // Every retry pass has now run, so any test whose result is still deferred is never going
        // to get one. Turn those into failures before they reach the summary.
        //
        // The position matters and no unit test can hold it: the reporter tests call
        // reconcilePendingRetries() directly, so moving this above the retry loop -- where it would
        // count deferrals the retry was about to redeem -- or dropping it entirely would not fail
        // any of them. It has to run after the last retry and before outputSummary().
        reporter.reconcilePendingRetries();

        reporter.outputSummary();

        cleanupRenderTestDeviceCache(context);

        // An abort is a failure in its own right, whatever ended up recorded.
        //
        // Deliberately belt-and-braces, and not independently testable: reconcilePendingRetries()
        // converts every deferral, so any abort reachable today also leaves recorded failures and
        // would exit non-zero without this term. It is kept because the two facts are independent
        // -- one is "some tests failed", the other is "we stopped running tests" -- and only the
        // second is true of a run that abandoned its work. A future change that downgrades or
        // redeems those failures (an expected-failure list covering them, say) would restore the
        // exit-0 hole this PR exists to close, and this term is what would still catch it.
        const bool aborted = context.stopSchedulingTests.load();
        return (reporter.didAllSucceed() && !aborted) ? SLANG_OK : SLANG_FAIL;
    }
}

int main(int argc, char** argv)
{
#if !SLANG_HAS_EXCEPTIONS
    // Fatal-output tests need buffering established before runner initialization can use stderr.
    // Keep this buffer alive until the child terminates, including during the fatal signal.
    if (const char* mode = getenv("SLANG_FATAL_DIAGNOSTIC_OUTPUT_TEST"))
    {
        if (mode[0])
        {
            static char stderrBuffer[8192];
            if (setvbuf(stderr, stderrBuffer, _IOFBF, sizeof(stderrBuffer)) != 0)
            {
                fputs("fatal diagnostic buffering setup failed\n", stdout);
                return 1;
            }
        }
    }
#endif
#if SLANG_UNIX_FAMILY
    // Ignore SIGPIPE so that writing to a broken pipe (e.g. a crashed test-server)
    // returns EPIPE instead of killing this process (exit code 141).
    signal(SIGPIPE, SIG_IGN);
#endif

    // Fallback: run without cleanup if context initialization fails
    SlangResult res = innerMain(argc, argv);
    slang::shutdown();
    Slang::RttiInfo::deallocateAll();

#ifdef _MSC_VER
    _CrtDumpMemoryLeaks();
#endif
    return SLANG_SUCCEEDED(res) ? 0 : 1;
}
