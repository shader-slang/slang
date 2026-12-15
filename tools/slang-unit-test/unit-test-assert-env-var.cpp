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
//     matches no mode takes the same default path.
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
// `#if SLANG_HAS_EXCEPTIONS`).
//
// The tests call `Slang::handleAssert` directly rather than going through the
// `SLANG_ASSERT` macro, because the macro compiles away in release builds and
// the `release-asserts-only` case here must stay meaningful in any binary.
//
// The environment variable is process-global while it is set; tests run
// serially within a process (in-process, or one RPC at a time per test-server
// process) and `ScopedEnvVar` restores the prior value on scope exit, so the
// mutation is not visible outside each test's scope.

#include "core/slang-exception.h"
#include "core/slang-platform.h"
#include "core/slang-signal.h"
#include "scoped-env-var.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

// Runs one tripped assert and returns the thrown message, or an empty string
// when the assert did not throw. Catching by type proves the exception is
// catchable as an `InternalError`, which is the contract an embedding host
// relies on to survive a Slang assert. Every caller lives inside
// `#if SLANG_HAS_EXCEPTIONS`, so the helper does not exist in a build where a
// `catch` would be ill-formed (see slang-exception.h).
#if SLANG_HAS_EXCEPTIONS
String _tripAssert(const char* message, bool isReleaseAssert)
{
    try
    {
        handleAssert(message, "unit-test-assert-env-var.cpp", 123, isReleaseAssert);
    }
    catch (const InternalError& e)
    {
        return e.Message;
    }
    return String();
}
#endif

} // namespace

SLANG_UNIT_TEST(assertEnvVarDefaultThrows, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    // An empty value matches no mode, so the assert keeps the default path and
    // throws. (On Windows `_putenv_s(key, "")` also deletes the variable; on
    // POSIX it stays set but empty — both platform states behave identically here.)
    SlangUnitTest::ScopedEnvVar cleared("SLANG_ASSERT", "");
    SLANG_CHECK(_tripAssert("default-mode marker", false) != "");
    SLANG_CHECK(_tripAssert("default-mode release marker", true) != "");
#else
    SLANG_IGNORE_TEST;
#endif
}

SLANG_UNIT_TEST(assertEnvVarThrowExceptionMode, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    {
        SlangUnitTest::ScopedEnvVar mode("SLANG_ASSERT", "throw-exception");
        const String message = _tripAssert("throw-exception marker", false);
        SLANG_CHECK(message.indexOf("throw-exception marker") != -1);
        // handleSignal records the same text for getLastSignalMessage().
        SLANG_CHECK(String(getLastSignalMessage()).indexOf("assert failure") != -1);
        SLANG_CHECK(String(getLastSignalMessage()).indexOf("throw-exception marker") != -1);
        // The mode covers release asserts too: nothing in the mode table is
        // gated on isReleaseAssert except release-asserts-only's skip.
        SLANG_CHECK(_tripAssert("throw-exception release marker", true) != "");
    }
    // Mode names match case-insensitively, like the other modes.
    {
        SlangUnitTest::ScopedEnvVar mode("SLANG_ASSERT", "THROW-EXCEPTION");
        SLANG_CHECK(_tripAssert("uppercase mode marker", false) != "");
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
    SLANG_CHECK(_tripAssert("skipped debug assert marker", false) == "");
    // A release assert still goes through the throw path.
    const String message = _tripAssert("release assert marker", true);
    SLANG_CHECK(message.indexOf("release assert marker") != -1);
    // The singular spelling is an accepted alias of the same mode.
    SlangUnitTest::ScopedEnvVar alias("SLANG_ASSERT", "release-assert-only");
    SLANG_CHECK(_tripAssert("skipped debug assert marker", false) == "");
    SLANG_CHECK(_tripAssert("release assert marker", true) != "");
#else
    SLANG_IGNORE_TEST;
#endif
}

SLANG_UNIT_TEST(assertEnvVarUnsetThrows, NoRenderApi)
{
#if SLANG_HAS_EXCEPTIONS
    // A variable that does not exist at all — the state a host normally runs
    // in, and one ScopedEnvVar cannot express (it always sets a value).
    // A host may set SLANG_ASSERT globally, so save and restore whatever was
    // there while the variable is removed.
    StringBuilder oldValue;
    const bool hadValue = SLANG_SUCCEEDED(
        PlatformUtil::getEnvironmentVariable(UnownedStringSlice("SLANG_ASSERT"), oldValue));
    SlangUnitTest::unsetEnvironmentVariable("SLANG_ASSERT");
    SLANG_CHECK(_tripAssert("unset variable marker", false) != "");
    if (hadValue)
    {
        SlangUnitTest::writeEnvironmentVariable("SLANG_ASSERT", oldValue.getBuffer());
    }
#else
    SLANG_IGNORE_TEST;
#endif
}
