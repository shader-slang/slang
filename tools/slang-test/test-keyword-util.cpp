// test-keyword-util.cpp
#include "test-keyword-util.h"

namespace Slang
{

/* static */ TestKeywordUtil::Decision TestKeywordUtil::classify(const UnownedStringSlice& command)
{
    // The one keyword that gathers a test. The caller handles it before it needs the
    // classifier, but the classifier owns the full keyword set, so a future caller gets the
    // same answer.
    if (command == "TEST")
        return Decision::RunTest;

    // Known non-test or auxiliary keywords: silently ignored here.
    if (command == "TEST_INPUT" || command == "TEST_IGNORE_FILE")
        return Decision::Ignore;

    // Everything the harness recognizes, and every misspelling it has had to clean up, ends
    // with `_TEST` or starts with `TEST_` (see the header). Anything else is data.
    const UnownedStringSlice testSuffix = UnownedStringSlice::fromLiteral("_TEST");
    const UnownedStringSlice testPrefix = UnownedStringSlice::fromLiteral("TEST_");
    if (!command.endsWith(testSuffix) && !command.startsWith(testPrefix))
        return Decision::Ignore;

    // The removed keyword. `diag=` does all the diagnostic work it ever did, so a stale
    // line gets an error that names the one replacement.
    if (command == "DIAGNOSTIC_TEST")
        return Decision::FailRemovedDiagnosticTest;

    return Decision::FailUnrecognized;
}

/* static */ const char* TestKeywordUtil::getRemovedDiagnosticTestReplacement(bool wasDisabled)
{
    return wasDisabled ? "DISABLE_TEST" : "TEST";
}

} // namespace Slang
