// unit-test-assert-env-var.cpp
//
// Contract under test
// -------------------
// The `SLANG_ASSERT` environment variable selects how a tripped assert
// behaves, parsed cross-platform by `Slang::handleAssert` on every assert.
// The contract:
//
//   * Unset (or empty): the assert routes to `handleSignal`, which in a
//     build with exceptions enabled throws a catchable `InternalError`
//     carrying "assert failure: <file>(<line>): <message>". A value that
//     matches no mode takes the same default throw path.
//   * `throw-exception`: the same throw path, as an explicit named mode
//     rather than an accident of the unrecognized-value fall-through.
//     Mode names are compared case-insensitively, like every other mode.
//   * `release-asserts-only` (also spelled `release-assert-only`): a debug
//     assert (`isReleaseAssert == false`) is skipped and execution
//     continues; a release assert still throws.
//
// A build with exceptions disabled terminates the process from `handleSignal`
// instead of throwing, so there is nothing to observe in-process and these
// tests ignore themselves there (`SLANG_IGNORE_TEST` in the `#else` arm of
// `#if SLANG_HAS_EXCEPTIONS`). The `throw-exception` branch's only unique
// behavior — the "unsupported in this build" note it prints in that build —
// is unobservable here by design; a no-exceptions build pins it in
// unit-test-fatal-diagnostic-output.cpp's assert-throw-exception child mode.
// No in-tree build compiles that configuration — it is produced by embedders
// building Slang's sources with `SLANG_DISABLE_EXCEPTIONS` — so in-tree the
// pin is coverage by construction.
//
// The tests call `Slang::handleAssert` directly rather than going through the
// `SLANG_ASSERT` macro: the macro compiles away in release builds, so through
// it every case here would be a no-op in such a binary, and the skip behavior
// must stay observable in any binary.
//
// The environment variable is process-global while it is set; tests run
// serially within a process (in-process, or one RPC at a time per test-server
// process) and each test restores the prior value on scope exit, so the
// mutation is not visible outside each test's scope.

#include "core/slang-exception.h"
#include "core/slang-platform.h"
#include "core/slang-signal.h"
#include "scoped-env-var.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

// Trips one assert and returns the message of the thrown `InternalError`, or
// an empty string when the assert did not throw. Catching by type proves the
// exception is catchable as an `InternalError`, which is the contract an
// embedding host relies on to survive a Slang assert. The location prefix in
// the thrown message always names this definition site, not the caller; the
// checks match only the marker text, so the fixed location is intentional.
// Every caller lives inside `#if SLANG_HAS_EXCEPTIONS`, so the helper does
// not exist in a build where a `catch` would be ill-formed (see
// slang-exception.h).
#if SLANG_HAS_EXCEPTIONS
String _thrownAssertMessage(const char* message, bool isReleaseAssert)
{
    try
    {
        handleAssert(message, __FILE__, __LINE__, isReleaseAssert);
    }
    catch (const InternalError& e)
    {
        return e.Message;
    }
    return String();
}
#endif

#if SLANG_HAS_EXCEPTIONS
// A scope guard for the truly-unset environment-variable state, which
// `ScopedEnvVar` cannot express because it always sets a value. The
// destructor restores the prior value on any scope exit — including the
// unwind when a throwing check macro (`SLANG_CHECK_ABORT`,
// `SLANG_IGNORE_TEST`) aborts the test — where an explicit restore call at
// the end of the body would be skipped; a host that sets `SLANG_ASSERT`
// globally is restored too.
struct ScopedAssertEnvVarUnset
{
    String oldValue;
    bool hadValue = false;

    ScopedAssertEnvVarUnset()
    {
        StringBuilder value;
        hadValue = SLANG_SUCCEEDED(
            PlatformUtil::getEnvironmentVariable(UnownedStringSlice("SLANG_ASSERT"), value));
        if (hadValue)
        {
            oldValue = value;
        }
        SlangUnitTest::unsetEnvironmentVariable("SLANG_ASSERT");
    }

    ~ScopedAssertEnvVarUnset()
    {
        if (hadValue)
        {
            SlangUnitTest::writeEnvironmentVariable("SLANG_ASSERT", oldValue.getBuffer());
        }
    }
};
#endif

} // namespace

SLANG_UNIT_TEST(assertEnvVarEmptyValueThrows, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    // An empty value matches no mode, so the assert keeps the default path and
    // throws. (On Windows `_putenv_s(key, "")` also deletes the variable; on
    // POSIX it stays set but empty — both platform states behave identically here.)
    SlangUnitTest::ScopedEnvVar cleared("SLANG_ASSERT", "");
    SLANG_CHECK(_thrownAssertMessage("default-mode marker", false) != "");
    SLANG_CHECK(_thrownAssertMessage("default-mode release marker", true) != "");
#else
    SLANG_IGNORE_TEST;
#endif
}

SLANG_UNIT_TEST(assertEnvVarUnrecognizedValueThrows, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    // A value that matches no mode takes the same default path on every
    // platform. Unlike the empty value, this spelling survives Windows's
    // `_putenv_s(key, "")` deletion, so the fall-through for a set-but-
    // unrecognized value is pinned there too.
    SlangUnitTest::ScopedEnvVar garbage("SLANG_ASSERT", "not-a-real-mode");
    SLANG_CHECK(_thrownAssertMessage("unrecognized mode marker", false) != "");
    SLANG_CHECK(_thrownAssertMessage("unrecognized mode release marker", true) != "");
#else
    SLANG_IGNORE_TEST;
#endif
}

SLANG_UNIT_TEST(assertEnvVarThrowExceptionModeThrows, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    {
        SlangUnitTest::ScopedEnvVar mode("SLANG_ASSERT", "throw-exception");
        const String message = _thrownAssertMessage("throw-exception marker", false);
        SLANG_CHECK(message.indexOf("throw-exception marker") != -1);
        // handleSignal records the same text for getLastSignalMessage().
        SLANG_CHECK(String(getLastSignalMessage()).indexOf("assert failure") != -1);
        SLANG_CHECK(String(getLastSignalMessage()).indexOf("throw-exception marker") != -1);
        // The mode covers release asserts too: nothing in the mode table is
        // gated on isReleaseAssert except release-asserts-only's skip.
        SLANG_CHECK(_thrownAssertMessage("throw-exception release marker", true) != "");
    }
    // Mode names match case-insensitively, like the other modes.
    {
        SlangUnitTest::ScopedEnvVar mode("SLANG_ASSERT", "THROW-EXCEPTION");
        SLANG_CHECK(_thrownAssertMessage("uppercase mode marker", false) != "");
    }
#else
    SLANG_IGNORE_TEST;
#endif
}

SLANG_UNIT_TEST(assertEnvVarReleaseAssertsOnlySkipsDebugAsserts, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    SlangUnitTest::ScopedEnvVar mode("SLANG_ASSERT", "release-asserts-only");
    // A debug assert is skipped: handleAssert returns instead of throwing.
    SLANG_CHECK(_thrownAssertMessage("skipped debug assert marker", false) == "");
    // A release assert still goes through the throw path.
    const String message = _thrownAssertMessage("release assert marker", true);
    SLANG_CHECK(message.indexOf("release assert marker") != -1);
    // The singular spelling is an accepted alias of the same mode.
    SlangUnitTest::ScopedEnvVar alias("SLANG_ASSERT", "release-assert-only");
    SLANG_CHECK(_thrownAssertMessage("skipped debug assert marker", false) == "");
    SLANG_CHECK(_thrownAssertMessage("release assert marker", true) != "");
#else
    SLANG_IGNORE_TEST;
#endif
}

SLANG_UNIT_TEST(assertEnvVarUnsetThrows, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    ScopedAssertEnvVarUnset unset;
    SLANG_CHECK(_thrownAssertMessage("unset variable marker", false) != "");
#else
    SLANG_IGNORE_TEST;
#endif
}
