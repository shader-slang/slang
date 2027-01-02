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
        ("C:/msys64/mingw64/bin/../lib/gcc/x86_64-w64-mingw32/13.2.0/../../../../"
         "x86_64-w64-mingw32/bin/ld.exe"),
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
    {
        // The linker of MinGW names the object file and the source file of a reference that
        // data makes.
        auto diagnostics = parseCompilerOutput(
            "/tmp/ccS0JCWe.o:c-compile-link-error.c:"
            "(.rdata$.refptr.thing[.refptr.thing]+0x0): undefined reference to `thing'\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Error,
             Stage::Link,
             "c-compile-link-error.c",
             0,
             "undefined reference to `thing'"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
}

// The name of a C++ symbol has colons of its own, which the fields of a message are split at,
// so the message of a reference is all the fields after its location.
SLANG_UNIT_TEST(gccLinkerDiagnosticsQualifiedName, NoRenderApi)
{
    {
        // Without debug information, the location is the source file after the line that names
        // the function, and the object file for a reference that data makes.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: /tmp/ccsL05Ru.o: in function `ns::Foo::baz()':\n"
            "q-member.cpp:(.text+0x18): undefined reference to `ns::Foo::bar()'\n"
            "/usr/bin/ld: /tmp/ccZCFPhC.o:(.data.rel+0x0): undefined reference to `Foo::bar()'\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info, Stage::Link, "", 0, "/tmp/ccsL05Ru.o: in function `ns::Foo::baz()':"},
            {Severity::Error,
             Stage::Link,
             "q-member.cpp",
             0,
             "undefined reference to `ns::Foo::bar()'"},
            {Severity::Error,
             Stage::Link,
             "/tmp/ccZCFPhC.o",
             0,
             "undefined reference to `Foo::bar()'"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // With debug information, the line follows the source file, and the source file follows
        // the object file for a reference that data makes.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: /tmp/cclDJVDf.o: in function `ns::Foo::baz()':\n"
            "/home/user/q-member.cpp:2:(.text+0x18): undefined reference to `ns::Foo::bar()'\n"
            "/usr/bin/ld: /tmp/ccGJPPwH.o:/home/user/q-data.cpp:3:(.data.rel+0x0): "
            "undefined reference to `Foo::bar()'\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info, Stage::Link, "", 0, "/tmp/cclDJVDf.o: in function `ns::Foo::baz()':"},
            {Severity::Error,
             Stage::Link,
             "/home/user/q-member.cpp",
             2,
             "undefined reference to `ns::Foo::bar()'"},
            {Severity::Error,
             Stage::Link,
             "/home/user/q-data.cpp",
             3,
             "undefined reference to `Foo::bar()'"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // An older linker gives the line without a section offset, and a linker can write its
        // name without a directory.
        auto diagnostics = parseCompilerOutput(
            "/tmp/user-301c8c.o: In function `main':\n"
            "/home/user/user.cpp:2: undefined reference to `Foo::bar()'\n"
            "ld: /home/user/user.cpp:3:(.text+0x5): undefined reference to `Foo::baz()'\n"
            "clang-7: error: linker command failed with exit code 1 (use -v to see invocation)\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Error,
             Stage::Link,
             "/home/user/user.cpp",
             2,
             "undefined reference to `Foo::bar()'"},
            {Severity::Error,
             Stage::Link,
             "/home/user/user.cpp",
             3,
             "undefined reference to `Foo::baz()'"},
            {Severity::Error,
             Stage::Link,
             "",
             0,
             "linker command failed with exit code 1 (use -v to see invocation)"},
        };
        checkDiagnostics(diagnostics, expected);
    }
}

// The linker locates other messages than an undefined reference by a section offset as well. One
// that states that it is a warning can come from a link that succeeds, for example for a function
// of the C library that is dangerous to use, and leaves the result of the compiler a success.
SLANG_UNIT_TEST(gccLinkerDiagnosticsSectionOffsetMessages, NoRenderApi)
{
    {
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: /tmp/ccH8M6Vw.o:(.data.rel+0x0): warning: "
            "the use of `tmpnam' is dangerous, better use `mkstemp'\n"
            "/usr/bin/ld: /tmp/ccczOg6r.o:/home/user/tmpnam.c:2:(.data.rel+0x0): warning: "
            "the use of `tmpnam' is dangerous, better use `mkstemp'\n"
            "/usr/bin/ld: libuser-data.a(user-data.o):(.data.rel+0x0): warning: custom warning\n"
            "/usr/bin/ld: /tmp/ccLZASR5.o: in function `main':\n"
            "user-text.c:(.text+0x9): warning: custom warning\n"
            "/usr/bin/ld: /tmp/ccBPLAHs.o: in function `main':\n"
            "/home/user/user-text.c:2:(.text+0x9): warning: custom warning\n",
            0);

        const ExpectedDiagnostic expected[] = {
            {Severity::Warning,
             Stage::Link,
             "/tmp/ccH8M6Vw.o",
             0,
             "the use of `tmpnam' is dangerous, better use `mkstemp'"},
            {Severity::Warning,
             Stage::Link,
             "/home/user/tmpnam.c",
             2,
             "the use of `tmpnam' is dangerous, better use `mkstemp'"},
            {Severity::Warning, Stage::Link, "libuser-data.a(user-data.o)", 0, "custom warning"},
            {Severity::Info, Stage::Link, "", 0, "/tmp/ccLZASR5.o: in function `main':"},
            {Severity::Warning, Stage::Link, "user-text.c", 0, "custom warning"},
            {Severity::Info, Stage::Link, "", 0, "/tmp/ccBPLAHs.o: in function `main':"},
            {Severity::Warning, Stage::Link, "/home/user/user-text.c", 2, "custom warning"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_SUCCEEDED(diagnostics->getResult()));
    }
    {
        // A symbol that two inputs define is an error of the link stage, and the location of
        // the first definition is part of its message.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: duplicate-b.o: in function `archiveValue':\n"
            "duplicate.c:(.text+0x0): multiple definition of `archiveValue'; "
            "duplicate-a.o:duplicate.c:(.text+0x0): first defined here\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info, Stage::Link, "", 0, "duplicate-b.o: in function `archiveValue':"},
            {Severity::Error,
             Stage::Link,
             "duplicate.c",
             0,
             "multiple definition of `archiveValue'; "
             "duplicate-a.o:duplicate.c:(.text+0x0): first defined here"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_FAILED(diagnostics->getResult()));
    }
}

// A line of the linker that starts with an object file is a located message when the source file
// and the line follow the object file, and it is an error unless it states another severity.
// Other lines start with an object file as well, and they are not errors, so a link that succeeds
// with them stays a success.
SLANG_UNIT_TEST(gccLinkerDiagnosticsObjectFileLines, NoRenderApi)
{
    {
        // Two object files with debug information define one global variable.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: data-b.o:/home/user/data-b.c:1: multiple definition of `gValue'; "
            "data-a.o:/home/user/data-a.c:1: first defined here\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Error,
             Stage::Link,
             "/home/user/data-b.c",
             1,
             "multiple definition of `gValue'; "
             "data-a.o:/home/user/data-a.c:1: first defined here"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // The line that names the function of the messages after it has, for a member function,
        // as many fields as a location. The last line is a message that states its severity
        // after the object file and has a colon of its own.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: /tmp/cczwQUnk.o: in function `Foo::run()':\n"
            "member.cpp:(.text+0x11): warning: custom warning\n"
            "/usr/bin/ld: user.o: warning: detail: explanation\n",
            0);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info, Stage::Link, "", 0, "/tmp/cczwQUnk.o: in function `Foo::run()':"},
            {Severity::Warning, Stage::Link, "member.cpp", 0, "custom warning"},
            {Severity::Warning, Stage::Link, "user.o", 0, "detail: explanation"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_SUCCEEDED(diagnostics->getResult()));
    }
    {
        // With `-Wl,--warn-unresolved-symbols` an undefined reference is a warning and the link
        // succeeds. The linker locates the sixth reference in a row to one symbol by the object
        // file and the source line, and states the severity after them.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: many.o:/home/user/many.c:13: warning: "
            "more undefined references to `missing' follow\n",
            0);

        const ExpectedDiagnostic expected[] = {
            {Severity::Warning,
             Stage::Link,
             "/home/user/many.c",
             13,
             "more undefined references to `missing' follow"},
        };
        checkDiagnostics(diagnostics, expected);
        SLANG_CHECK(SLANG_SUCCEEDED(diagnostics->getResult()));
    }
}

// A message that no pattern recognizes is a note of the link stage when the linker wrote its name
// before it, and the lines after it that have no name continue it, so the output of a failed
// link is not lost.
SLANG_UNIT_TEST(gccLinkerDiagnosticsOtherMessages, NoRenderApi)
{
    {
        // With debug information the linker locates a symbol that two inputs define by the
        // source line alone, which no pattern recognizes.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld: duplicate-b.o: in function `archiveValue':\n"
            "/home/user/duplicate.c:1: multiple definition of `archiveValue'; "
            "duplicate-a.o:/home/user/duplicate.c:1: first defined here\n"
            "collect2: error: ld returned 1 exit status\n",
            1);

        const ExpectedDiagnostic expected[] = {
            {Severity::Info,
             Stage::Link,
             "",
             0,
             "duplicate-b.o: in function `archiveValue':\n"
             "/home/user/duplicate.c:1: multiple definition of `archiveValue'; "
             "duplicate-a.o:/home/user/duplicate.c:1: first defined here"},
            {Severity::Error, Stage::Link, "", 0, "ld returned 1 exit status"},
        };
        checkDiagnostics(diagnostics, expected);
    }
    {
        // The gold linker states the severity of an error. It locates a reference in a form of
        // its own, with the function before the section offset, which no pattern recognizes.
        auto diagnostics = parseCompilerOutput(
            "/usr/bin/ld.gold: error: cannot find -luser-missing\n"
            "/tmp/cc9Gg0V8.o:main.c:function main:(.text+0x9): error: "
            "undefined reference to 'archiveValue'\n"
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
