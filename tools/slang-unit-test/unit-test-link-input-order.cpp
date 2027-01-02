// unit-test-link-input-order.cpp

#include "compiler-core/slang-artifact-impl.h"
#include "compiler-core/slang-artifact-representation-impl.h"
#include "compiler-core/slang-gcc-compiler-util.h"
#include "compiler-core/slang-visual-studio-compiler-util.h"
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

/// Returns a library that is the file at `path`, as `-r <path>` names a static library.
ComPtr<IArtifact> createFileLibrary(const char* path)
{
    auto artifact = Artifact::create(
        ArtifactDesc::make(ArtifactKind::Library, ArtifactPayload::HostCPU),
        UnownedStringSlice(path));
    ComPtr<IOSFileArtifactRepresentation> fileRep(new OSFileArtifactRepresentation(
        IOSFileArtifactRepresentation::Kind::Reference,
        UnownedStringSlice(path),
        nullptr));
    artifact->addRepresentation(fileRep);
    return artifact;
}

/// A library file of a test: the path that `-r` names, and the argument that the compiler
/// driver gets for the file.
struct LibraryFile
{
    const char* path;
    const char* arg;
};

/// Writes stand-ins for `g++` and `clang++` to `directory`: shell scripts that answer the
/// version query of the compiler that they replace, and run `body` for any other command line.
void writeStandInCompilers(const String& directory, const char* body)
{
    /// A compiler that a stand-in replaces: the name of its program, and the version text that
    /// it reports.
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
        const String path = Path::combine(directory, standIn.name);
        StringBuilder script;
        script << "#!/bin/sh\n";
        script << "if [ \"$1\" = \"-v\" ]; then\n";
        script << "    echo \"" << standIn.version << "\" >&2\n";
        script << "    exit 0\n";
        script << "fi\n";
        script << body;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(path, script)));
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::makeExecutable(path)));
    }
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

    // Each stand-in adds its arguments to the file `arguments` of its directory, one per line.
    writeStandInCompilers(directory.path, "printf '%s\\n' \"$@\" >> \"${0%/*}/arguments\"\n");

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

    // The library is a file, so the command line has its path.
    const Index userLibraryIndex = lines.indexOf(userLibrary.getUnownedSlice());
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

// A library that is a file is an input of the linker by its path, as an object file is. The
// linker then does not search its library paths for a library of that name, so the file needs
// neither a directory nor the `lib` prefix, and no shared library of the same name replaces it.
SLANG_UNIT_TEST(gccLinkLibraryFileByPath, NoRenderApi)
{
    const LibraryFile files[] = {
        {"libuser.a", "libuser.a"},
        {"sub/user.a", "sub/user.a"},
        // The compiler driver would read a relative path that starts with a dash as an option,
        // so the argument names the same file with `./` before it.
        {"-dir/libuser.a", "./-dir/libuser.a"},
        {"-user.a", "./-user.a"},
    };
    for (const LibraryFile& file : files)
    {
        ComPtr<IArtifact> userLibrary = createFileLibrary(file.path);
        IArtifact* libraries[] = {userLibrary};

        DownstreamCompileOptions options;
        options.targetType = SLANG_HOST_EXECUTABLE;
        options.platform = PlatformKind::Linux;
        options.modulePath = TerminatedCharSlice("test-module");
        options.libraries = makeSlice(libraries, 1);

        CommandLine cmdLine;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(GCCDownstreamCompilerUtil::calcArgs(options, cmdLine)));

        SLANG_CHECK(cmdLine.findArgIndex(UnownedStringSlice(file.arg)) >= 0);
        SLANG_CHECK(cmdLine.findArgIndex(toSlice("-luser")) < 0);
        SLANG_CHECK(cmdLine.findArgIndex(toSlice("-L")) < 0);
    }
}

// The linker of Visual Studio gets a library that is a file by its path as well. With `user.lib`
// and `/LIBPATH:sub` it would search for a library of that name, and it searches the current
// directory first, so a `user.lib` there would replace the file that the user named. A library
// that has only a name, as `slang-rt` has, is still one that the linker searches for.
SLANG_UNIT_TEST(visualStudioLinkLibraryFileByPath, NoRenderApi)
{
    const LibraryFile files[] = {
        {"user.lib", "user.lib"},
        {"sub\\user.lib", "sub\\user.lib"},
        {"sub/user.lib", "sub/user.lib"},
        // The linker would read a path that starts with a dash or a slash as an option, so the
        // argument names the same file in a form that starts with neither.
        {"-dir\\user.lib", ".\\-dir\\user.lib"},
        {"/libs/user.lib", "\\libs/user.lib"},
        {"//server/share/user.lib", "\\\\server/share/user.lib"},
    };
    for (const LibraryFile& file : files)
    {
        ComPtr<IArtifact> userLibrary = createFileLibrary(file.path);
        ComPtr<IArtifact> runtimeLibrary = createNamedLibrary("slang-rt");
        IArtifact* libraries[] = {userLibrary};
        IArtifact* runtimeLibraries[] = {runtimeLibrary};

        DownstreamCompileOptions options;
        options.targetType = SLANG_HOST_EXECUTABLE;
        options.modulePath = TerminatedCharSlice("test-module");
        options.libraries = makeSlice(libraries, 1);
        options.runtimeLibraries = makeSlice(runtimeLibraries, 1);

        CommandLine cmdLine;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(VisualStudioCompilerUtil::calcArgs(options, cmdLine)));

        SLANG_CHECK(cmdLine.findArgIndex(UnownedStringSlice(file.arg)) >= 0);
        SLANG_CHECK(cmdLine.findArgIndex(toSlice("slang-rt.lib")) >= 0);

        // The directory of the file is not a library path.
        bool hasLibraryPath = false;
        for (const String& arg : cmdLine.m_args)
            hasLibraryPath = hasLibraryPath || arg.startsWith("/LIBPATH:");
        SLANG_CHECK(!hasLibraryPath);
    }
}

// A program links with a static library that `-r` names without a directory, which is a file of
// the current directory, and runs.
SLANG_UNIT_TEST(hostExecutableLinksLibraryOfCurrentDirectory, NoRenderApi)
{
#if SLANG_WINDOWS_FAMILY
    // The test builds the library with the tools of a Unix system, and the linker of Visual
    // Studio searches the current directory for a library.
    SLANG_IGNORE_TEST;
#else
    if (SLANG_FAILED(unitTestContext->slangGlobalSession->checkPassThroughSupport(
            SLANG_PASS_THROUGH_GENERIC_C_CPP)))
    {
        SLANG_IGNORE_TEST;
    }

    TempFile base;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(File::generateTemporary(toSlice("slang-link-library-file"), base.path)));

    TempDirectory directory;
    directory.path = base.path + "-files";
    SLANG_CHECK_ABORT(Path::createDirectory(directory.path));

    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(
        Path::combine(directory.path, "program.slang"),
        "__extern_cpp int userValue();\n"
        "export __extern_cpp int main()\n"
        "{\n"
        "    printf(\"value %d\\n\", userValue());\n"
        "    return 0;\n"
        "}\n")));

    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(
        Path::combine(directory.path, "user.cpp"),
        "extern \"C\" int userValue()\n"
        "{\n"
        "    return 7;\n"
        "}\n")));

    {
        // The shell runs the commands in the directory that is its first argument.
        CommandLine cmdLine;
        cmdLine.setExecutableLocation(ExecutableLocation(ExecutableLocation::Name, "sh"));
        cmdLine.addArg("-c");
        cmdLine.addArg("cd \"$0\" && c++ -c user.cpp -o user.o && ar rcs libuser.a user.o");
        cmdLine.addArg(directory.path);

        ExecuteResult result;
        if (SLANG_FAILED(ProcessUtil::execute(cmdLine, result)) || result.resultCode != 0)
        {
            // The machine does not have the tools that build a static library.
            SLANG_IGNORE_TEST;
        }
    }

    // The paths of slangc and of the executable do not depend on the current directory. The
    // executable is next to the executables of Slang, as the one of the test above is.
    String slangcPath;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(Path::getCanonical(
        Path::combine(unitTestContext->executableDirectory, "slangc"),
        slangcPath)));

    String executableDirectory;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        Path::getCanonical(unitTestContext->executableDirectory, executableDirectory)));

    TempFile executable;
    executable.path = Path::combine(executableDirectory, Path::getFileName(base.path));

    {
        CommandLine cmdLine;
        cmdLine.setExecutableLocation(ExecutableLocation(ExecutableLocation::Name, "sh"));
        cmdLine.addArg("-c");
        cmdLine.addArg("cd \"$0\" && exec \"$@\"");
        cmdLine.addArg(directory.path);
        cmdLine.addArg(slangcPath);
        cmdLine.addArg("program.slang");
        cmdLine.addArg("-target");
        cmdLine.addArg("exe");
        cmdLine.addArg("-o");
        cmdLine.addArg(executable.path);
        cmdLine.addArg("-r");
        cmdLine.addArg("libuser.a");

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

// When the link of a host executable fails, slangc reports the messages of the linker and the
// error of the program that ran it. Stand-ins for `g++` and `clang++` write what gcc writes for
// a library that the linker does not find, and fail.
SLANG_UNIT_TEST(hostExecutableReportsLinkerMessages, NoRenderApi)
{
#if SLANG_WINDOWS_FAMILY
    // The stand-ins are shell scripts.
    SLANG_IGNORE_TEST;
#else
    TempFile base;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(File::generateTemporary(toSlice("slang-link-messages"), base.path)));

    TempDirectory directory;
    directory.path = base.path + "-files";
    SLANG_CHECK_ABORT(Path::createDirectory(directory.path));

    writeStandInCompilers(
        directory.path,
        "echo '/usr/bin/ld: cannot find -luser: No such file or directory' >&2\n"
        "echo 'collect2: error: ld returned 1 exit status' >&2\n"
        "exit 1\n");

    const String programSource = Path::combine(directory.path, "program.slang");
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(File::writeAllText(
        programSource,
        "export __extern_cpp int main()\n"
        "{\n"
        "    return 0;\n"
        "}\n")));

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

    ExecuteResult result;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(ProcessUtil::execute(cmdLine, result)));

    const UnownedStringSlice errors = result.standardError.getUnownedSlice();
    SLANG_CHECK(result.resultCode != 0);
    SLANG_CHECK(errors.indexOf(toSlice("cannot find -luser: No such file or directory")) >= 0);
    SLANG_CHECK(errors.indexOf(toSlice("ld returned 1 exit status")) >= 0);

    // slangc does not go on to read the executable that the link did not make.
    SLANG_CHECK(errors.indexOf(toSlice("cannot access as a blob")) < 0);
#endif
}
