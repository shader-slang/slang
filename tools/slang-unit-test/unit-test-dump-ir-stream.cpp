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

static bool _contains(const String& text, const char* expected)
{
    return text.getUnownedSlice().indexOf(UnownedStringSlice(expected)) >= 0;
}

/// Deletes the file at `path` on scope exit; an empty path owns nothing. Copying is
/// deleted because two guards owning the same path would delete it twice.
struct TempFile
{
    String path;

    TempFile() = default;

    explicit TempFile(String inPath)
        : path(std::move(inPath))
    {
    }

    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    ~TempFile()
    {
        if (path.getLength())
            File::remove(path);
    }
};

/// Creates a temporary file whose path is stored in `out`. The placeholder file itself
/// is never written or read; it exists only so a TempFile can own the path and delete
/// the placeholder on cleanup.
static SlangResult _makeTempFile(const char* prefix, TempFile& out)
{
    SLANG_RETURN_ON_FAIL(File::generateTemporary(UnownedStringSlice(prefix), out.path));
    return SLANG_OK;
}

/// Runs slangc with the given arguments and captures stdout/stderr into `outResult`.
/// When the process itself fails, its stderr is reported before returning so each test
/// block only needs its own assertions.
static SlangResult _runSlangc(
    UnitTestContext* context,
    const List<String>& args,
    ExecuteResult& outResult)
{
    CommandLine cmdLine;
    cmdLine.setExecutableLocation(ExecutableLocation(context->executableDirectory, "slangc"));
    for (const auto& arg : args)
        cmdLine.addArg(arg);
    SlangResult spawnResult = ProcessUtil::execute(cmdLine, outResult);
    if (SLANG_FAILED(spawnResult))
        return spawnResult;
    if (outResult.resultCode != 0)
        getTestReporter()->message(TestMessageType::Info, outResult.standardError.getBuffer());
    return SLANG_OK;
}

/// Builds the argument list for a -target hlsl run of `slangPath` that needs no -o
/// output file: the compiled target text goes to stdout, which is exactly the split
/// the stream contract describes. `-target hlsl` needs no external compiler, so a
/// nonzero exit always means the compile itself failed, on every build
/// configuration. `dumpArgs` is `-dump-ir`, or `-dump-ir-before`/`-dump-ir-after`
/// followed by the pass name as the next separate list element.
static List<String> _hlslDumpArgs(const String& slangPath, const List<String>& dumpArgs)
{
    List<String> args = dumpArgs;
    args.add("-target");
    args.add("hlsl");
    args.add(slangPath);
    return args;
}

static List<String> _oneArg(const char* flag)
{
    List<String> args;
    args.add(flag);
    return args;
}

static List<String> _dumpBeforeArg(const char* passName)
{
    List<String> args;
    args.add("-dump-ir-before");
    args.add(passName);
    return args;
}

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
    // stream carries the output, not what the IR contains. The `.slang` suffix is
    // load-bearing — slangc infers the source language from the path extension.
    TempFile input;
    SLANG_CHECK(SLANG_SUCCEEDED(_makeTempFile("slangc-dump-ir-in", input)));
    const String slangPath = input.path + ".slang";
    SLANG_CHECK(
        SLANG_SUCCEEDED(File::writeAllText(slangPath, "[shader(\"compute\")] void main() {}\n")));
    TempFile slangGuard(slangPath);

    // Test 1: with -dump-ir, the section headers travel on stderr while stdout
    // carries the compiled target text — a plain `>` capture of stdout holds no IR.
    {
        ExecuteResult result;
        SLANG_CHECK(SLANG_SUCCEEDED(
            _runSlangc(unitTestContext, _hlslDumpArgs(slangPath, _oneArg("-dump-ir")), result)));
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(_contains(result.standardError, "### "));
        SLANG_CHECK(!_contains(result.standardOutput, "### "));
    }

    // Test 2: a pass name whose case does not match compiles successfully but
    // produces no dump section and no diagnostic on either stream — the silent
    // miss that the documentation warns about. The empty-stderr check is what
    // makes the silence itself part of the pinned contract.
    {
        ExecuteResult result;
        SLANG_CHECK(SLANG_SUCCEEDED(_runSlangc(
            unitTestContext,
            _hlslDumpArgs(slangPath, _dumpAfterArg("SpecializeModule")),
            result)));
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(result.standardError.getLength() == 0);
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
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(_contains(result.standardError, "### AFTER specializeModule:"));
    }

    // Test 4: the correctly-cased -dump-ir-before name produces its section on
    // stderr, so the BEFORE variant's routing is pinned like the AFTER variant's.
    {
        ExecuteResult result;
        SLANG_CHECK(SLANG_SUCCEEDED(_runSlangc(
            unitTestContext,
            _hlslDumpArgs(slangPath, _dumpBeforeArg("specializeModule")),
            result)));
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(_contains(result.standardError, "### BEFORE specializeModule:"));
    }
}
