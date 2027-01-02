// unit-test-gcc-linker-diagnostics.cpp

#include "compiler-core/slang-artifact-associated-impl.h"
#include "compiler-core/slang-gcc-compiler-util.h"
#include "core/slang-process-util.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// A compiler of the GCC family runs the linker, and the linker writes its messages to the output
// of the compiler. GNU ld writes its own name before a message, and the compiler driver reports
// after the messages of the linker that the link failed:
//
//     /usr/bin/ld: cannot find -luser: No such file or directory
//     collect2: error: ld returned 1 exit status
//
// slangc reports a failed compilation from the error diagnostics that the parser of this output
// makes, so these tests give the parser the output of gcc 13.3, clang 18.1 and GNU ld 2.42 for
// links that fail.

namespace
{

typedef ArtifactDiagnostic::Severity Severity;
typedef ArtifactDiagnostic::Stage Stage;

struct ExpectedDiagnostic
{
    Severity severity;
    Stage stage;
    const char* filePath;
    Int line;
    const char* text;
};

/// Returns the diagnostics of a compiler that wrote `output` and exited with `resultCode`.
ComPtr<IArtifactDiagnostics> parseCompilerOutput(const char* output, int resultCode)
{
    ExecuteResult result;
    result.standardError = output;
    result.resultCode = resultCode;

    ComPtr<IArtifactDiagnostics> diagnostics = ArtifactDiagnostics::create();
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(GCCDownstreamCompilerUtil::parseOutput(result, diagnostics)));
    return diagnostics;
}

/// Checks that `diagnostics` holds the diagnostics of `expected`, in the same order.
template<Index N>
void checkDiagnostics(IArtifactDiagnostics* diagnostics, const ExpectedDiagnostic (&expected)[N])
{
    SLANG_CHECK_ABORT(diagnostics->getCount() == N);
    for (Index i = 0; i < N; ++i)
    {
        const ArtifactDiagnostic& actual = *diagnostics->getAt(i);
        SLANG_CHECK(actual.severity == expected[i].severity);
        SLANG_CHECK(actual.stage == expected[i].stage);
        SLANG_CHECK(asStringSlice(actual.filePath) == UnownedStringSlice(expected[i].filePath));
        SLANG_CHECK(actual.location.line == expected[i].line);

        // Some patterns keep the space that follows the colon before the text, and the empty
        // line at the end of the output continues the last diagnostic.
        const UnownedStringSlice text = asStringSlice(actual.text).trim('\n').trim();
        SLANG_CHECK(text == UnownedStringSlice(expected[i].text));
    }
}

} // namespace

// A library that the linker does not find makes a note of the link stage, because the linker
// does not state a severity, and the line of the program that ran the linker makes the error.
SLANG_UNIT_TEST(gccLinkerDiagnosticsLibraryNotFound, NoRenderApi)
{
    // The name of the linker can have a directory, the target of the linker, the flavor of GNU
    // ld, and, for the linker of MinGW, a drive and the extension of an executable.
    const char* const linkerNames[] = {
        "/usr/bin/ld",
        "/usr/bin/ld.bfd",
        "/usr/bin/x86_64-linux-gnu-ld",
        "C:/msys64/mingw64/bin/../lib/gcc/x86_64-w64-mingw32/13.2.0/../../../../"
        "x86_64-w64-mingw32/bin/ld.exe",
    };
    for (const char* linkerName : linkerNames)
    {
        StringBuilder output;
        output << linkerName << ": cannot find -luser-missing: No such file or directory\n";
        output << "collect2: error: ld returned 1 exit status\n";
        auto diagnostics = parseCompilerOutput(output.getBuffer(), 1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info,
             Stage::Link,
             "",
             0,
             "cannot find -luser-missing: No such file or directory"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_FAILED(diagnostics->getResult()));
    }
    {
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld.bfd: cannot find -luser-missing: No such file or directory\n"
            "clang: error: linker command failed with exit code 1 (use -v to see invocation)\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info,
             Stage::Link,
             "",
             0,
             "cannot find -luser-missing: No such file or directory"},
            {Severity::Error,
             Stage::Link,
             "",
             0,
             "linker command failed with exit code 1 (use -v to see invocation)"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_FAILED(diagnostics->getResult()));
    }
}

// The linker locates a reference to a symbol that nothing defines by a file and an offset in a
// section of it. The file is a member of a static library when the reference comes from one, and
// the section holds data when the reference is the initial value of a global variable.
SLANG_UNIT_TEST(gccLinkerDiagnosticsUndefinedReference, NoRenderApi)
{
    {
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: libbroken-data.a(broken-data.o):(.data.rel+0x0): "
            "undefined reference to `missingFunction'\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Error,
             Stage::Link,
             "libbroken-data.a(broken-data.o)",
             0,
             "undefined reference to `missingFunction'"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // The linker names the function of the reference in a line of its own, and does not
        // write its name before the first reference of that function.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: libbroken-text.a(broken-text.o): in function `archiveValue':\n"
            "broken-text.cpp:(.text+0x9): undefined reference to `missingFunction'\n"
            "clang: error: linker command failed with exit code 1 (use -v to see invocation)\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info,
             Stage::Link,
             "",
             0,
             "libbroken-text.a(broken-text.o): in function `archiveValue':"},
            {Severity::Error,
             Stage::Link,
             "broken-text.cpp",
             0,
             "undefined reference to `missingFunction'"},
            {Severity::Error,
             Stage::Link,
             "",
             0,
             "linker command failed with exit code 1 (use -v to see invocation)"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // With debug information the linker gives the source line, and a message can state that
        // it is a warning, after the name of the linker or after the file that it is about.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: /tmp/ccQlAM8H.o: warning: relocation against `thing' in read-only "
            "section `.text'\n"
            "/usr/bin/ld: /tmp/ccQlAM8H.o: in function `main':\n"
            "/home/user/undefined.c:3:(.text+0x9): undefined reference to `other'\n"
            "/usr/bin/ld: /home/user/undefined.c:3:(.text+0xf): undefined reference to `thing'\n"
            "/usr/bin/ld: warning: creating DT_TEXTREL in a PIE\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Warning,
             Stage::Link,
             "/tmp/ccQlAM8H.o",
             0,
             "relocation against `thing' in read-only section `.text'"},
            {Severity::Info, Stage::Link, "", 0, "/tmp/ccQlAM8H.o: in function `main':"},
            {Severity::Error,
             Stage::Link,
             "/home/user/undefined.c",
             3,
             "undefined reference to `other'"},
            {Severity::Error,
             Stage::Link,
             "/home/user/undefined.c",
             3,
             "undefined reference to `thing'"},
            {Severity::Warning, Stage::Link, "", 0, "creating DT_TEXTREL in a PIE"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
}

// A message that no pattern recognizes is a note of the link stage when the linker wrote its name
// before it, and the lines after it that have no name continue it, so the output of a failed
// link is not lost.
SLANG_UNIT_TEST(gccLinkerDiagnosticsOtherMessages, NoRenderApi)
{
    {
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: duplicate-b.o: in function `archiveValue':\n"
            "duplicate.c:(.text+0x0): multiple definition of `archiveValue'; "
            "duplicate-a.o:duplicate.c:(.text+0x0): first defined here\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info,
             Stage::Link,
             "",
             0,
             "duplicate-b.o: in function `archiveValue':\n"
             "duplicate.c:(.text+0x0): multiple definition of `archiveValue'; "
             "duplicate-a.o:duplicate.c:(.text+0x0): first defined here"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // The gold linker states the severity of an error.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld.gold: error: cannot find -luser-missing\n"
            "/usr/bin/ld.gold: error: duplicate-b.o: multiple definition of 'archiveValue'\n"
            "/usr/bin/ld.gold: duplicate-a.o: previous definition here\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Error, Stage::Link, "", 0, "cannot find -luser-missing"},
            {Severity::Error,
             Stage::Link,
             "",
             0,
             "duplicate-b.o: multiple definition of 'archiveValue'"},
            {Severity::Info, Stage::Link, "", 0, "duplicate-a.o: previous definition here"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // The linker of macOS writes `ld` without a directory.
        auto diagnostics = parseCompilerOutput(
            "Undefined symbols for architecture x86_64:\n"
            "  \"_thing\", referenced from:\n"
            "      _main in c-compile-link-error-a83ace.o\n"
            "ld: symbol(s) not found for architecture x86_64\n"
            "clang: error: linker command failed with exit code 1 (use -v to see invocation)\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info, Stage::Link, "", 0, "symbol(s) not found for architecture x86_64"},
            {Severity::Error,
             Stage::Link,
             "",
             0,
             "linker command failed with exit code 1 (use -v to see invocation)"},
        };
        checkDiagnostics(diagnostics, expected);
    }
}

// A compiler that fails has an error diagnostic, whether or not a pattern recognizes a line of
// its output as an error: the whole output is the error when none does. A compiler that succeeds
// has the diagnostics of its lines only.
SLANG_UNIT_TEST(gccDiagnosticsOfFailureHaveError, NoRenderApi)
{
    {
        const char* output = "clang: error: no such file or directory: 'main.c.missing.o'\n";
        auto diagnostics = parseCompilerOutput(output, 1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Error,
             Stage::Compile,
             "",
             0,
             "clang: error: no such file or directory: 'main.c.missing.o'"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_FAILED(diagnostics->getResult()));
    }
    {
        auto diagnostics =
            parseCompilerOutput("/usr/bin/ld: warning: creating DT_TEXTREL in a PIE\n", 0);

        const ExpectedDiagnostic expected[] = {
            {Severity::Warning, Stage::Link, "", 0, "creating DT_TEXTREL in a PIE"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_SUCCEEDED(diagnostics->getResult()));
    }
}
