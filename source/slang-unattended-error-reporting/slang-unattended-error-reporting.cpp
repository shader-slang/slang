// slang-unattended-error-reporting.cpp

// When Slang is configured with `SLANG_IGNORE_ABORT_MSG=ON`, `slang_add_target` links this
// translation unit into every executable and shared library it builds (see
// cmake/SlangTarget.cmake). The only thing it contains is a static initializer that runs when
// the module loads. That initializer makes runtime failures write a message to stderr and
// terminate the process, instead of opening a modal dialog. A dialog blocks an unattended run,
// such as CI or an agent driving slang-test, until someone clicks it away.
//
// Consider a debug build in which `slang-unit-test-tool.dll` frees a block that a different
// module allocated. The debug heap in that DLL fails `_ASSERTE(__acrt_first_block == header)`,
// and by default the CRT answers with an "Abort / Retry / Ignore" message box, so slang-test
// hangs. With this initializer linked into the DLL, the same failure prints
//
//     CRT assertion failure in slang-unit-test-tool.dll:
//     ...\heap\debug_heap.cpp(...) : Assertion failed: __acrt_first_block == header
//
// to stderr and exits with code 3, and slang-test reports the crash right away.
//
// Slang links the CRT statically (`CMAKE_MSVC_RUNTIME_LIBRARY` in CMakePresets.json), so every
// executable and DLL carries a private copy of the CRT, with its own report hooks, abort behavior
// and error mode. Configuring the CRT from `main` only reaches the executable's copy, which is why
// we link this initializer into every module instead.
//
// CMake compiles and links this file only when `SLANG_IGNORE_ABORT_MSG` is ON, and defines the
// macro for it. The `#if` below states the same condition in the source, so that a reader can see
// that the initializer never runs in a build with the option OFF.

#if SLANG_IGNORE_ABORT_MSG && defined(_MSC_VER)

#include <crtdbg.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// The linker defines `__ImageBase` as the base address of the module being linked, which lets the
// initializer tell whether it runs in the executable or in a DLL.
extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace
{

/// Write the NUL-terminated UTF-8 `text` to the process's standard error handle.
///
/// We call `WriteFile` instead of CRT stdio because the failure being reported may be heap or CRT
/// corruption, and because each module's CRT keeps its own `stderr` buffer.
void writeStdErr(const char* text)
{
    HANDLE handle = GetStdHandle(STD_ERROR_HANDLE);
    if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    WriteFile(handle, text, (DWORD)strlen(text), &written, nullptr);
}

/// Write the NUL-terminated UTF-16 `text` to standard error as UTF-8, truncated to a few thousand
/// characters so that the conversion fits a stack buffer.
void writeStdErr(const wchar_t* text)
{
    // A UTF-16 code unit becomes at most three UTF-8 bytes.
    char buffer[4096];
    const int maxUnits = int(sizeof(buffer) / 3) - 1;
    const size_t length = wcslen(text);
    const int units = length < size_t(maxUnits) ? int(length) : maxUnits;
    const int bytes = WideCharToMultiByte(
        CP_UTF8,
        0,
        text,
        units,
        buffer,
        int(sizeof(buffer)) - 1,
        nullptr,
        nullptr);
    buffer[bytes] = 0;
    writeStdErr(buffer);
}

/// Write the file name of the module this translation unit is linked into, such as
/// `slang-compiler.dll`, to standard error.
void writeModuleName()
{
    char path[MAX_PATH];
    const DWORD length = GetModuleFileNameA((HMODULE)&__ImageBase, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
    {
        writeStdErr("<unknown module>");
        return;
    }
    const char* name = path;
    for (const char* p = path; *p; ++p)
    {
        if (*p == '\\' || *p == '/')
            name = p + 1;
    }
    writeStdErr(name);
}

/// Write the header line of a failure report, such as
/// `CRT assertion failure in slang-compiler.dll:`, to standard error.
void writeReportHeader(const char* kind)
{
    writeStdErr("\n");
    writeStdErr(kind);
    writeStdErr(" in ");
    writeModuleName();
    writeStdErr(":\n");
}

/// Terminate the process after a failure has been reported, with the exit code of `abort`.
///
/// We exit directly instead of calling `abort` so that `abortSignalHandler` does not add a second,
/// less specific report.
[[noreturn]] void terminateAfterReport()
{
    _exit(3);
}

/// Report a call to `abort` on stderr; the CRT then exits with code 3.
///
/// An uncaught C++ exception, a `std::terminate`, or a failed `assert` all end in `abort`. Its
/// default debug-build dialog is the only place that said so, and `configureModuleCrt` turns that
/// dialog off, so without this handler the process would vanish with nothing but its exit code.
void __cdecl abortSignalHandler(int)
{
    writeStdErr("\nabort() was called in ");
    writeModuleName();
    writeStdErr("\n");
}

#if defined(_DEBUG)

/// Write a debug-CRT assertion or error report to stderr, then stop.
///
/// The debug CRT routes `_ASSERTE`, the STL's debug checks, debug-heap validation and
/// invalid-parameter reports through `_CrtDbgReport` or `_CrtDbgReportW`. Both call the installed
/// hooks before they fall back to the report mode, whose default for `_CRT_ASSERT` and
/// `_CRT_ERROR` is a message box, and both pass every report to the narrow hooks, converting a wide
/// message first, so this one hook sees them all. Returning TRUE skips the report mode. If a
/// debugger is attached, we set the result to 1, which makes the reporting macro break into the
/// debugger just as the dialog's "Retry" button does; otherwise we terminate the process. Warnings
/// (`_CRT_WARN`, such as leak dumps) never block, so they keep their default handling.
int __cdecl reportHook(int reportType, char* message, int* returnValue)
{
    if (reportType == _CRT_WARN)
        return FALSE;

    writeReportHeader(reportType == _CRT_ASSERT ? "CRT assertion failure" : "CRT error");
    writeStdErr(message);
    const size_t length = strlen(message);
    if (length == 0 || message[length - 1] != '\n')
        writeStdErr("\n");

    if (IsDebuggerPresent())
    {
        *returnValue = 1;
        return TRUE;
    }
    terminateAfterReport();
}

#endif

/// Write an invalid-argument failure of a CRT function to stderr, then stop.
///
/// Without a handler, the CRT terminates through `__fastfail`, which bypasses both `abort` and the
/// process error mode, and so can still open the just-in-time debugger dialog. Release builds of
/// the CRT pass null for every argument; debug builds report the failed check through
/// `reportHook` before they get here.
void __cdecl invalidParameterHandler(
    const wchar_t* expression,
    const wchar_t* function,
    const wchar_t* file,
    unsigned int line,
    uintptr_t)
{
    writeReportHeader("CRT invalid parameter");
    if (!function && !expression && !file)
        writeStdErr("(a release CRT does not record which check failed)");
    if (function)
    {
        writeStdErr(function);
        writeStdErr(": ");
    }
    if (expression)
        writeStdErr(expression);
    if (file)
    {
        char lineText[16];
        _ultoa_s(line, lineText, sizeof(lineText), 10);
        writeStdErr(" (");
        writeStdErr(file);
        writeStdErr(":");
        writeStdErr(lineText);
        writeStdErr(")");
    }
    writeStdErr("\n");

    if (IsDebuggerPresent())
        __debugbreak();
    terminateAfterReport();
}

/// Make the CRT instance of this module report failures on stderr instead of in a dialog.
///
/// `assert` writes to stderr only when the error mode says so or when the CRT knows it serves a
/// console application. A statically linked CRT inside a DLL does not know, so `assert` in, for
/// example, glslang inside `slang-glslang.dll` opens a message box unless we set the error mode.
/// `abort` opens a "Debug Error!" dialog in debug builds (`_WRITE_ABORT_MSG`) and calls
/// `__fastfail` in every build (`_CALL_REPORTFAULT`), which can open the just-in-time debugger
/// dialog; with both bits cleared it raises `SIGABRT` and exits with code 3.
void configureModuleCrt()
{
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    signal(SIGABRT, abortSignalHandler);
    _set_invalid_parameter_handler(invalidParameterHandler);
#if defined(_DEBUG)
    _CrtSetReportHook2(_CRT_RPTHOOK_INSTALL, reportHook);
#endif
}

/// Turn off the process-wide system dialogs.
///
/// `SEM_NOGPFAULTERRORBOX` stops an unhandled exception, such as an access violation, from
/// opening Windows Error Reporting or the just-in-time debugger dialog, and
/// `SEM_FAILCRITICALERRORS` stops the loader's "missing DLL" dialog; either way the process ends
/// with the exception or status code as its exit code. Child processes inherit the error mode, so
/// the processes slang-test spawns get the same treatment from their first instruction on.
void configureProcessErrorMode()
{
    SetErrorMode(GetErrorMode() | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
}

/// Configure error reporting for this module when it loads.
///
/// Process-wide state belongs to the executable, so a DLL never changes it. With a statically
/// linked CRT every module configures its own CRT copy. With the DLL CRT (`/MD`, which defines
/// `_DLL`), every module shares one CRT instance; the executable configures it, and a DLL installs
/// nothing, because a hook pointing into a DLL would dangle once the DLL unloads.
struct UnattendedErrorReportingInitializer
{
    UnattendedErrorReportingInitializer()
    {
        const bool isExecutable = (HMODULE)&__ImageBase == GetModuleHandleW(nullptr);
#if defined(_DLL)
        const bool moduleOwnsCrt = isExecutable;
#else
        const bool moduleOwnsCrt = true;
#endif
        if (moduleOwnsCrt)
            configureModuleCrt();
        if (isExecutable)
            configureProcessErrorMode();
    }
};

const UnattendedErrorReportingInitializer gUnattendedErrorReportingInitializer;

} // namespace

#endif // SLANG_IGNORE_ABORT_MSG && defined(_MSC_VER)
