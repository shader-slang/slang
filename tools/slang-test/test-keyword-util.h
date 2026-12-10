// test-keyword-util.h
//
// Classifies the test-keyword part of a `//` directive line in a test file, in the form
// `_gatherTestsForFile` passes it: the command token with any `DISABLE_` prefix already
// stripped.
#ifndef TEST_KEYWORD_UTIL_H
#define TEST_KEYWORD_UTIL_H

#include "core/slang-basic.h"

namespace Slang
{

// The decision `_gatherTestsForFile` makes for a directive line's command token.
//
// Every recognized keyword except `TEST` itself carries the test-keyword shape (it ends with
// `_TEST` or starts with `TEST_`): DISABLE_TEST, TEST_INPUT, TEST_IGNORE_FILE, the deprecated
// DIAGNOSTIC_TEST, and the historical misspellings the corpus carried before they were
// cleaned up (TEST_DISABLED, DISABLED_TEST, IGNORE_TEST, NO_TEST, TEST_TEST). `TEST` is
// matched exactly, because it has no distinguishing shape — a shape-losing typo of it stays
// uncatchable (see the unit test). A misspelling of a test keyword is almost always still
// shaped like one, so the shape is the signal that a line the scanner does not recognize was
// meant to be a test; anything of another shape is data and stays silently ignored.
struct TestKeywordUtil
{
    enum class Decision
    {
        Ignore,  ///< Not a test keyword: `//CHECK:` and friends stay silently ignored.
        RunTest, ///< The TEST keyword: the caller gathers the line as a test.
        RunDeprecatedDiagnosticTest, ///< The deprecated DIAGNOSTIC_TEST keyword: the caller
                                     ///< gathers the line as a test, like TEST, and warns that
                                     ///< the keyword is going away.
        FailUnrecognized, ///< A test-shaped keyword the harness does not know: fail the file.
    };

    /// Classifies `command`, a command token with the `DISABLE_` prefix already stripped.
    static Decision classify(const UnownedStringSlice& command);

    /// Returns the keyword that replaces a DIAGNOSTIC_TEST line: TEST for a line that runs,
    /// DISABLE_TEST for a line whose `DISABLE_` prefix was stripped, so that fixing the line as
    /// the warning suggests preserves its disabled state.
    static const char* getDiagnosticTestReplacement(bool wasDisabled);
};

} // namespace Slang

#endif // TEST_KEYWORD_UTIL_H
