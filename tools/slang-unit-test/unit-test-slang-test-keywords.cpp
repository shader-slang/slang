// unit-test-slang-test-keywords.cpp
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
    checkDecision("SLANG_TEST_OPTS", Decision::Ignore);
    // A misspelling that loses the shape (no `_TEST` suffix, no `TEST_` prefix) cannot be told
    // apart from data, so it stays ignored; the migration fixed the known ones by hand.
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
    // The "add non-exhaustive" suggestion the annotation checker prints must name the TEST
    // keyword and the diag= option, so that copying the line makes a directive the harness
    // recognizes. This pins the spelling the migration wrote.
    const UnownedStringSlice suggestion(DiagnosticAnnotationUtil::kSuggestedDiagTestDirective);
    SLANG_CHECK(suggestion.startsWith(UnownedStringSlice::fromLiteral("  //TEST:SIMPLE(diag=")));
    SLANG_CHECK(
        suggestion.indexOf(UnownedStringSlice::fromLiteral("DIAGNOSTIC_TEST")) == Index(-1));
}
