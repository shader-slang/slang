// unit-test-link-input-order.cpp

#include "compiler-core/slang-artifact-impl.h"
#include "compiler-core/slang-artifact-representation-impl.h"
#include "compiler-core/slang-gcc-compiler-util.h"
#include "core/slang-io.h"
#include "core/slang-platform.h"
#include "core/slang-process-util.h"
#include "core/slang-string-util.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// The linkers of the GCC family of compilers resolve symbols in the order of the command line:
// an input can use a library only if the library follows it. Code that the user links with a
// program can call the runtime library of Slang, `slang-rt`, so the runtime library has to follow
// every input of the user. Consider this program, which the user links with a static library:
//
//     __extern_cpp int archiveValue();    // defined in `libuser.a`, calls `slang-rt`
//     export __extern_cpp int main() { printf("%d\n", archiveValue()); return 0; }
//
//     slangc main.slang -target exe -o main -Xgenericcpp libuser.a
//
// With `-lslang-rt` before `libuser.a`, a linker that keeps only the libraries that the earlier
// inputs use, which is what the gcc of Ubuntu asks for, drops `slang-rt` before it sees the
// reference of `libuser.a`, and the link fails.

namespace
{

/// Returns a library that a command line names as `-l<name>`, without a directory, as
/// `slang-rt` is named.
ComPtr<IArtifact> createNamedLibrary(const char* name)
{
    auto artifact = Artifact::create(
        ArtifactDesc::make(ArtifactKind::Library, ArtifactPayload::HostCPU),
        UnownedStringSlice(name));
    ComPtr<IOSFileArtifactRepresentation> fileRep(new OSFileArtifactRepresentation(
        IOSFileArtifactRepresentation::Kind::NameOnly,
        UnownedStringSlice(name),
        nullptr));
    artifact->addRepresentation(fileRep);
    return artifact;
}

/// Deletes the file at `path` when it goes out of scope.
struct TempFile
{
    String path;

    ~TempFile()
    {
        if (path.getLength())
            File::remove(path);
    }
};

/// Deletes the directory at `path` and the files in it when it goes out of scope.
struct TempDirectory
{
    String path;

    ~TempDirectory()
    {
        if (path.getLength())
            Path::removeNonEmpty(path);
    }
};

} // namespace

// The command line has the library that the user references and the argument of the user for the
// compiler before the runtime libraries, which keep their order: a runtime library can use the
// ones after it.
SLANG_UNIT_TEST(gccLinkInputOrder, NoRenderApi)
{
    ComPtr<IArtifact> userLibrary = createNamedLibrary("user");
    ComPtr<IArtifact> runtimeLibrary = createNamedLibrary("slang-rt");
    ComPtr<IArtifact> runtimeDependency = createNamedLibrary("dl");
    IArtifact* libraries[] = {userLibrary};
    IArtifact* runtimeLibraries[] = {runtimeLibrary, runtimeDependency};
    TerminatedCharSlice userArgs[] = {TerminatedCharSlice("libuser-archive.a")};

    DownstreamCompileOptions options;
    options.targetType = SLANG_HOST_EXECUTABLE;
    options.platform = PlatformKind::Linux;
    options.modulePath = TerminatedCharSlice("test-module");
    options.libraries = makeSlice(libraries, 1);
    options.runtimeLibraries = makeSlice(runtimeLibraries, 2);
    options.compilerSpecificArguments = makeSlice(userArgs, 1);

    CommandLine cmdLine;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(GCCDownstreamCompilerUtil::calcArgs(options, cmdLine)));

    const Index userLibraryIndex = cmdLine.findArgIndex(toSlice("-luser"));
    const Index userArgIndex = cmdLine.findArgIndex(toSlice("libuser-archive.a"));
    const Index runtimeLibraryIndex = cmdLine.findArgIndex(toSlice("-lslang-rt"));
    const Index runtimeDependencyIndex = cmdLine.findArgIndex(toSlice("-ldl"));

    SLANG_CHECK(userLibraryIndex >= 0);
    SLANG_CHECK(userLibraryIndex < userArgIndex);
    SLANG_CHECK(userArgIndex < runtimeLibraryIndex);
    SLANG_CHECK(runtimeLibraryIndex < runtimeDependencyIndex);
}

// The command line that slangc gives to the downstream compiler for a host executable has the
// library that the user references and the argument of the user before `slang-rt`. A static
// `slang-rt` does not record the libraries that it needs, so on Linux the library of `dlopen`
// follows `slang-rt`. Stand-ins for `g++` and `clang++` write the command line to a file instead
// of compiling, so the test does not depend on what the linker of the machine does with the order.
SLANG_UNIT_TEST(hostExecutableCommandLineHasRuntimeLibrariesLast, NoRenderApi)
{
#if SLANG_WINDOWS_FAMILY
    // The stand-ins are shell scripts.
    SLANG_IGNORE_TEST;
#else
    TempFile base;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(File::generateTemporary(toSlice("slang-link-command-line"), base.path)));

    TempDirectory directory;
    directory.path = base.path + "-files";
    SLANG_CHECK_ABORT(Path::createDirectory(directory.path));

    // Each stand-in answers the version query of the compiler that it replaces, and adds its
    // arguments to the file `arguments` of its directory, one per line.
    struct StandIn
    {
        const char* name;
        const char* version;
    };
    const StandIn standIns[] = {
        {"g++", "gcc version 13.0.0"},
        {"clang++", "clang version 17.0.0"},
    };
    for (const auto& standIn : standIns)
    {
        const String path = Path::combine(directory.path, standIn.name);
        StringBuilder script;
        script << "#!/bin/sh\n";
        script << "echo \"" << standIn.version << "\" >&2\n";
        script << "printf '%s\\n' \"$@\" >> \"${0%/*}/arguments\"\n";
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(path, script)));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::makeExecutable(path)));
    }

    const String programSource = Path::combine(directory.path, "program.slang");
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(
        programSource,
        "export __extern_cpp int main()\n"
        "{\n"
        "    return 0;\n"
        "}\n")));

    // slangc names the library in the command line and does not read it.
    const String userLibrary = Path::combine(directory.path, "libuser.a");
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(userLibrary, "")));

    CommandLine cmdLine;
    cmdLine.setExecutableLocation(
        ExecutableLocation(unitTestContext->executableDirectory, "slangc"));
    cmdLine.addArg(programSource);
    cmdLine.addArg("-target");
    cmdLine.addArg("exe");
    cmdLine.addArg("-o");
    cmdLine.addArg(Path::combine(directory.path, "program"));
    cmdLine.addArg("-gcc-path");
    cmdLine.addArg(directory.path);
    cmdLine.addArg("-clang-path");
    cmdLine.addArg(directory.path);
    cmdLine.addArg("-r");
    cmdLine.addArg(userLibrary);
    cmdLine.addArg("-Xgenericcpp");
    cmdLine.addArg("libuser-archive.a");

    ExecuteResult result;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(ProcessUtil::execute(cmdLine, result)));

    String arguments;
    File::readAllText(Path::combine(directory.path, "arguments"), arguments);
    List<UnownedStringSlice> lines;
    StringUtil::calcLines(arguments.getUnownedSlice(), lines);

    const Index userLibraryIndex = lines.indexOf(toSlice("-luser"));
    const Index userArgIndex = lines.indexOf(toSlice("libuser-archive.a"));
    const Index runtimeLibraryIndex = lines.indexOf(toSlice("-lslang-rt"));
    const Index runtimeDependencyIndex = lines.indexOf(toSlice("-ldl"));

    if (runtimeLibraryIndex < 0)
        getTestReporter()->message(TestMessageType::Info, result.standardError.getBuffer());

    SLANG_CHECK(userLibraryIndex >= 0);
    SLANG_CHECK(userLibraryIndex < userArgIndex);
    SLANG_CHECK(userArgIndex < runtimeLibraryIndex);
    if (PlatformUtil::isFamily(PlatformFamily::Linux, PlatformUtil::getPlatformKind()))
    {
        SLANG_CHECK(runtimeLibraryIndex < runtimeDependencyIndex);
    }
    else
    {
        SLANG_CHECK(runtimeDependencyIndex < 0);
    }
#endif
}

// A program that calls nothing of `slang-rt` links with user code that does, and runs. The user
// code is a C++ source file that is an argument for the downstream compiler: the compiler passes
// its object code to the linker at the position of the argument, as it passes a static library.
SLANG_UNIT_TEST(hostExecutableLinksUserCodeThatCallsRuntimeLibrary, NoRenderApi)
{
#if SLANG_WINDOWS_FAMILY
    // The linkers of Windows resolve a symbol with any library of the command line, and the
    // Visual Studio compiler gives the arguments of the user to the linker, which takes no source
    // file.
    SLANG_IGNORE_TEST;
#else
    if (SLANG_FAILED(unitTestContext->slangGlobalSession->checkPassThroughSupport(
            SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    TempFile base;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(File::generateTemporary(toSlice("slang-link-input-order"), base.path)));

    TempFile programSource;
    programSource.path = base.path + ".slang";
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(
        programSource.path,
        "__extern_cpp int userValue();\n"
        "export __extern_cpp int main()\n"
        "{\n"
        "    printf(\"value %d\\n\", userValue());\n"
        "    return 0;\n"
        "}\n")));

    TempFile userSource;
    userSource.path = base.path + "-user.cpp";
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(
        userSource.path,
        "extern \"C\" void* _slang_rt_load_dll(const char* modulePath);\n"
        "extern \"C\" int userValue()\n"
        "{\n"
        "    return _slang_rt_load_dll(\"\") ? 7 : 3;\n"
        "}\n")));

    // The executable finds `slang-rt` relative to its own directory, so it is next to the
    // executables of Slang. It has the unique name of the temporary file, so that test runs that
    // share the directory do not use the same file.
    TempFile executable;
    executable.path =
        Path::combine(unitTestContext->executableDirectory, Path::getFileName(base.path));

    {
        CommandLine cmdLine;
        cmdLine.setExecutableLocation(
            ExecutableLocation(unitTestContext->executableDirectory, "slangc"));
        cmdLine.addArg(programSource.path);
        cmdLine.addArg("-target");
        cmdLine.addArg("exe");
        cmdLine.addArg("-o");
        cmdLine.addArg(executable.path);
        cmdLine.addArg("-Xgenericcpp");
        cmdLine.addArg(userSource.path);

        ExecuteResult result;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(ProcessUtil::execute(cmdLine, result)));
        if (result.resultCode != 0)
            getTestReporter()->message(TestMessageType::Info, result.standardError.getBuffer());
        SLANG_CHECK_ABORT(result.resultCode == 0);
    }

    {
        CommandLine cmdLine;
        cmdLine.setExecutableLocation(
            ExecutableLocation(ExecutableLocation::Path, executable.path));

        ExecuteResult result;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(ProcessUtil::execute(cmdLine, result)));
        SLANG_CHECK(result.resultCode == 0);
        SLANG_CHECK(result.standardOutput == "value 7\n");
    }
#endif
}
