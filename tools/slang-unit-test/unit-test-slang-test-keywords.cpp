// unit-test-slang-test-keywords.cpp
#include "core/slang-io.h"
#include "core/slang-process-util.h"
#include "slang-test/diagnostic-annotation-util.h"
#include "slang-test/test-keyword-util.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// The decision `classify` makes for one command token, so the table reads as one line per case.
static void checkDecision(const char* command, TestKeywordUtil::Decision expected)
{
    const auto got = TestKeywordUtil::classify(UnownedStringSlice(command));
    if (got == expected)
    {
        getTestReporter()->addResultWithLocation(true, command, __FILE__, __LINE__);
        return;
    }
    StringBuilder message;
    message << command << ": expected decision " << int(expected) << ", got " << int(got);
    getTestReporter()->addResultWithLocation(false, message.getBuffer(), __FILE__, __LINE__);
}

SLANG_UNIT_TEST(slangTestKeywordClassification, NoRenderApi)
{
    using Decision = TestKeywordUtil::Decision;

    // The keywords the harness recognizes never fail the file.
    checkDecision("TEST", Decision::RunTest);
    checkDecision("TEST_INPUT", Decision::Ignore);
    checkDecision("TEST_IGNORE_FILE", Decision::Ignore);

    // Comment directives of another shape are data, not keywords, and stay silently ignored.
    checkDecision("CHECK", Decision::Ignore);
    checkDecision("SPIRV", Decision::Ignore);
    checkDecision("TODO", Decision::Ignore);
    checkDecision("HOVER", Decision::Ignore);
    // A hypothetical directive of another shape is data too.
    checkDecision("SLANG_TEST_OPTS", Decision::Ignore);
    // A misspelling that loses the shape cannot be told apart from data, so it stays ignored;
    // the historical spellings that kept the shape are caught below.
    checkDecision("TESTD", Decision::Ignore);
    checkDecision("dTEST", Decision::Ignore);

    // The removed keyword fails the file with the error that names the replacement.
    checkDecision("DIAGNOSTIC_TEST", Decision::FailRemovedDiagnosticTest);

    // Everything else shaped like a test keyword fails the file: stale spellings the corpus
    // once carried, and any future typo that keeps the shape.
    checkDecision("BOGUS_TEST", Decision::FailUnrecognized);
    checkDecision("LEGACY_TEST", Decision::FailUnrecognized);
    checkDecision("TEST_DISABLED", Decision::FailUnrecognized);
    checkDecision("DISABLED_TEST", Decision::FailUnrecognized);
    checkDecision("IGNORE_TEST", Decision::FailUnrecognized);
    checkDecision("NO_TEST", Decision::FailUnrecognized);
    checkDecision("TEST_TEST", Decision::FailUnrecognized);
    checkDecision("TEST_FOO", Decision::FailUnrecognized);
}

SLANG_UNIT_TEST(slangTestKeywordRemovedDiagnosticTestReplacement, NoRenderApi)
{
    // The replacement preserves the line's state: "Use TEST" alone would re-enable a disabled
    // line, which is not what the author of a DISABLE_DIAGNOSTIC_TEST line meant.
    SLANG_CHECK(
        UnownedStringSlice(TestKeywordUtil::getRemovedDiagnosticTestReplacement(false)) == "TEST");
    SLANG_CHECK(
        UnownedStringSlice(TestKeywordUtil::getRemovedDiagnosticTestReplacement(true)) ==
        "DISABLE_TEST");
}

SLANG_UNIT_TEST(slangTestKeywordDiagSuggestionNamesTheTestKeyword, NoRenderApi)
{
    // The "add non-exhaustive" suggestion the annotation checker prints must be a working
    // non-exhaustive directive when copied: the TEST keyword, the diag= option, and the
    // non-exhaustive option the sentence above it names. This pins the spelling.
    StringBuilder suggestion;
    suggestion << DiagnosticAnnotationUtil::kSuggestedDiagTestDirective << "CHECK"
               << DiagnosticAnnotationUtil::kSuggestedNonExhaustiveDirectiveSuffix;
    SLANG_CHECK(
        suggestion.getUnownedSlice() ==
        UnownedStringSlice::fromLiteral("  //TEST:SIMPLE(diag=CHECK,non-exhaustive):"));
    SLANG_CHECK(
        suggestion.getUnownedSlice().indexOf(UnownedStringSlice::fromLiteral("DIAGNOSTIC_TEST")) ==
        Index(-1));
}

// Runs the real slang-test binary over the temp directory `dir`, returning its combined
// output and exit code. A wiring regression in `_gatherTestsForFile` (the strip order, a
// fail-the-file return, the replacement flag) passes every classification unit test while
// silently reintroducing the behavior this change exists to prevent: test files dropped from
// runs without a trace. The directory holds one fixture whose only directive must fail the
// gather, so the child's output and exit code pin the wiring end to end.
//
// The flags keep the child cheap and non-recursive: `-test-dir` selects the fixture directory
// (positional prefixes are root-stripped, so an absolute fixture path would never match the
// discovery list), and `-compile-test false -api none` makes the child skip every unit test
// (a `NoRenderApi` test needs compile-test, an API-declaring test needs an enabled API).
static SlangResult _runSlangTestOnDir(
    UnitTestContext* context,
    const String& dir,
    String& outOutput)
{
    CommandLine cmdLine;
    cmdLine.setExecutableLocation(ExecutableLocation(context->executableDirectory, "slang-test"));
    cmdLine.addArg("-compile-test");
    cmdLine.addArg("false");
    cmdLine.addArg("-api");
    cmdLine.addArg("none");
    cmdLine.addArg("-test-dir");
    cmdLine.addArg(dir);

    ExecuteResult result;
    result.init();
    const SlangResult spawnRes = ProcessUtil::execute(cmdLine, result);
    outOutput = result.standardOutput + result.standardError;
    if (SLANG_FAILED(spawnRes))
        return spawnRes;
    return result.resultCode == 0 ? SLANG_OK : SLANG_FAIL;
}

// Runs the child over one fixture and checks that the gather fails it with `expected` in the
// output. The temp directory is removed whether the case passes or fails.
static void _checkGatherError(
    UnitTestContext* context,
    const char* name,
    const char* directive,
    const char* expected)
{
    String base;
    if (SLANG_FAILED(
            File::generateTemporary(UnownedStringSlice::fromLiteral("slang-keyword-"), base)))
    {
        getTestReporter()->addResultWithLocation(false, name, __FILE__, __LINE__);
        return;
    }
    File::remove(base);
    const String dir = base + ".d";
    if (!Path::createDirectory(dir))
    {
        getTestReporter()->addResultWithLocation(false, name, __FILE__, __LINE__);
        return;
    }

    const String fixture = Path::combine(dir, "fixture.slang");
    StringBuilder body;
    body << directive << "\nint x;\n";
    if (SLANG_FAILED(File::writeAllText(fixture, body.produceString())))
    {
        Path::removeNonEmpty(dir);
        getTestReporter()->addResultWithLocation(false, name, __FILE__, __LINE__);
        return;
    }

    String output;
    const SlangResult runRes = _runSlangTestOnDir(context, dir, output);
    Path::removeNonEmpty(dir);
    getTestReporter()->addResultWithLocation(
        SLANG_FAILED(runRes) &&
            output.getUnownedSlice().indexOf(UnownedStringSlice(expected)) != Index(-1),
        name,
        __FILE__,
        __LINE__);
}

SLANG_UNIT_TEST(slangTestKeywordGatherWiring, NoRenderApi)
{
    // A stale enabled line is told the one fix that makes it a test again.
    _checkGatherError(
        unitTestContext,
        "stale DIAGNOSTIC_TEST fails the file and says Use TEST",
        "//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):",
        "The DIAGNOSTIC_TEST keyword is removed. Use TEST in file");

    // A stale disabled line is told the replacement that preserves its state: the strip of the
    // DISABLE_ prefix reaches the replacement decision through the same wiring.
    _checkGatherError(
        unitTestContext,
        "stale DISABLE_DIAGNOSTIC_TEST fails the file and says Use DISABLE_TEST",
        "//DISABLE_DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):",
        "Use DISABLE_TEST");

    // An unrecognized test-shaped keyword fails the file.
    _checkGatherError(
        unitTestContext,
        "BOGUS_TEST fails the file with the unrecognized-keyword error",
        "//BOGUS_TEST:SIMPLE:",
        "Unrecognized test keyword 'BOGUS_TEST'");

    // The message quotes the keyword as the file spells it, before the DISABLE_ strip.
    _checkGatherError(
        unitTestContext,
        "DISABLE_BOGUS_TEST fails the file quoting the pre-strip spelling",
        "//DISABLE_BOGUS_TEST:SIMPLE:",
        "Unrecognized test keyword 'DISABLE_BOGUS_TEST'");
}
