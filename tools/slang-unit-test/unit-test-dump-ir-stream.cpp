// unit-test-dump-ir-stream.cpp
// Pins the stream contract of -dump-ir that the documentation states: the IR dump is
// written to stderr (never the same stream as the compiled target text), and
// -dump-ir-before/-dump-ir-after pass-name matching is exact and case-sensitive, with
// no diagnostic when a name matches no pass. The filecheck tests cannot pin either
// fact because the test harness concatenates stdout and stderr into a single input
// before matching, so a routing regression would pass the whole suite while breaking
// every documented 2> capture.

#include "core/slang-io.h"
#include "core/slang-process-util.h"
#include "core/slang-string-util.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

/// Returns true if `text` contains the substring `expected`.
static bool _contains(const String& text, const char* expected)
{
    return text.getUnownedSlice().indexOf(UnownedStringSlice(expected)) >= 0;
}

/// RAII wrapper that deletes a temporary file on destruction.
struct TempFile
{
    String path;

    ~TempFile()
    {
        if (path.getLength())
            Path::removeNonEmpty(path);
    }
};

/// Creates a temporary file and stores its path in `out`.
static SlangResult _makeTempFile(const char* prefix, TempFile& out)
{
    SLANG_RETURN_ON_FAIL(File::generateTemporary(UnownedStringSlice(prefix), out.path));
    return SLANG_OK;
}

/// Runs slangc with the given arguments and captures stdout/stderr into `outResult`.
static SlangResult _runSlangc(
    UnitTestContext* context,
    const List<String>& args,
    ExecuteResult& outResult)
{
    CommandLine cmdLine;
    cmdLine.setExecutableLocation(ExecutableLocation(context->executableDirectory, "slangc"));
    for (const auto& arg : args)
        cmdLine.addArg(arg);
    return ProcessUtil::execute(cmdLine, outResult);
}

/// Builds the argument list for a -target hlsl run of `slangPath` that needs no -o
/// output file: the compiled target text goes to stdout, which is exactly the split
/// the stream contract describes. A full compile with no external tool dependency
/// keeps the exit status meaningful on every build configuration. `dumpArgs`
/// holds the -dump-ir flag and, where one applies, its pass-name value as
/// separate arguments.
static List<String> _hlslDumpArgs(const String& slangPath, const List<String>& dumpArgs)
{
    List<String> args = dumpArgs;
    args.add("-target");
    args.add("hlsl");
    args.add(slangPath);
    return args;
}

/// Returns the single-element list holding `flag`.
static List<String> _oneArg(const char* flag)
{
    List<String> args;
    args.add(flag);
    return args;
}

/// Returns the two-element list `-dump-ir-after <passName>`.
static List<String> _dumpAfterArg(const char* passName)
{
    List<String> args;
    args.add("-dump-ir-after");
    args.add(passName);
    return args;
}

SLANG_UNIT_TEST(DumpIrStreamContract, NoRenderApi)
{
    // A trivial compute shader is enough: the contract under test is about which
    // stream carries the output, not what the IR contains.
    TempFile input;
    SLANG_CHECK(SLANG_SUCCEEDED(_makeTempFile("slangc-dump-ir-in", input)));
    const String slangPath = input.path + ".slang";
    SLANG_CHECK(SLANG_SUCCEEDED(
        File::writeAllText(slangPath, "[shader(\"compute\")] void main() {}\n")));

    // Test 1: with -dump-ir, the section headers travel on stderr while stdout
    // carries the compiled target text — a plain `>` capture of stdout holds no IR.
    {
        ExecuteResult result;
        SLANG_CHECK(SLANG_SUCCEEDED(
            _runSlangc(unitTestContext, _hlslDumpArgs(slangPath, _oneArg("-dump-ir")), result)));
        if (result.resultCode != 0)
            getTestReporter()->message(TestMessageType::Info, result.standardError.getBuffer());
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(_contains(result.standardError, "### "));
        SLANG_CHECK(!_contains(result.standardOutput, "### "));
    }

    // Test 2: a pass name whose case does not match compiles successfully but
    // produces no dump section and no diagnostic on either stream — the silent
    // miss that the documentation warns about.
    {
        ExecuteResult result;
        SLANG_CHECK(SLANG_SUCCEEDED(_runSlangc(
            unitTestContext,
            _hlslDumpArgs(slangPath, _dumpAfterArg("SpecializeModule")),
            result)));
        if (result.resultCode != 0)
            getTestReporter()->message(TestMessageType::Info, result.standardError.getBuffer());
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(!_contains(result.standardError, "### "));
        SLANG_CHECK(!_contains(result.standardOutput, "### "));
    }

    // Test 3: the correctly-cased name of the same pass does produce its section,
    // so the empty result above is attributable to the case mismatch alone.
    {
        ExecuteResult result;
        SLANG_CHECK(SLANG_SUCCEEDED(_runSlangc(
            unitTestContext,
            _hlslDumpArgs(slangPath, _dumpAfterArg("specializeModule")),
            result)));
        if (result.resultCode != 0)
            getTestReporter()->message(TestMessageType::Info, result.standardError.getBuffer());
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(_contains(result.standardError, "### AFTER specializeModule:"));
    }
}
