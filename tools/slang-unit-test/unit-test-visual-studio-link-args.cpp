// unit-test-visual-studio-link-args.cpp

#include "compiler-core/slang-visual-studio-compiler-util.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{

// Returns the command line that the Visual Studio compiler gets for `options`.
CommandLine calcVisualStudioArgs(const DownstreamCompileOptions& options)
{
    CommandLine cmdLine;
    SLANG_CHECK(SLANG_SUCCEEDED(VisualStudioCompilerUtil::calcArgs(options, cmdLine)));
    return cmdLine;
}

// Returns whether `arg` is an argument of `cmdLine`.
bool hasArg(const CommandLine& cmdLine, const char* arg)
{
    return cmdLine.findArgIndex(UnownedStringSlice(arg)) >= 0;
}

// Returns whether an argument of `cmdLine` starts with `prefix`.
bool hasArgWithPrefix(const CommandLine& cmdLine, const char* prefix)
{
    for (const String& arg : cmdLine.m_args)
    {
        if (arg.startsWith(prefix))
            return true;
    }
    return false;
}

} // namespace

// A link without a C runtime library runs only on a machine that has Visual Studio, and the
// subsystem of an executable shows only when the system starts it, so this test checks the
// command line, which every platform computes.
SLANG_UNIT_TEST(visualStudioLinkArgs, NoRenderApi)
{
    DownstreamCompileOptions baseOptions;
    baseOptions.targetType = SLANG_HOST_EXECUTABLE;
    baseOptions.modulePath = TerminatedCharSlice("test-module");

    // A link with the default options leaves the libraries, the entry point and the subsystem
    // to the linker.
    {
        const CommandLine cmdLine = calcVisualStudioArgs(baseOptions);
        SLANG_CHECK(!hasArg(cmdLine, "/NODEFAULTLIB"));
        SLANG_CHECK(!hasArgWithPrefix(cmdLine, "/ENTRY:"));
        SLANG_CHECK(!hasArgWithPrefix(cmdLine, "/SUBSYSTEM:"));
    }

    // `disableCRT` and `entryPointName` are independent of each other.
    {
        DownstreamCompileOptions options = baseOptions;
        options.disableCRT = true;

        const CommandLine cmdLine = calcVisualStudioArgs(options);
        SLANG_CHECK(hasArg(cmdLine, "/NODEFAULTLIB"));
        SLANG_CHECK(!hasArgWithPrefix(cmdLine, "/ENTRY:"));
    }
    {
        DownstreamCompileOptions options = baseOptions;
        options.entryPointName = TerminatedCharSlice("startImage");

        const CommandLine cmdLine = calcVisualStudioArgs(options);
        SLANG_CHECK(hasArg(cmdLine, "/ENTRY:startImage"));
        SLANG_CHECK(!hasArg(cmdLine, "/NODEFAULTLIB"));
    }

    {
        DownstreamCompileOptions options = baseOptions;
        options.subsystem = DownstreamCompileOptions::Subsystem::Console;

        const CommandLine cmdLine = calcVisualStudioArgs(options);
        SLANG_CHECK(hasArg(cmdLine, "/SUBSYSTEM:CONSOLE"));
        SLANG_CHECK(!hasArg(cmdLine, "/SUBSYSTEM:WINDOWS"));
    }
    {
        DownstreamCompileOptions options = baseOptions;
        options.subsystem = DownstreamCompileOptions::Subsystem::Windows;

        const CommandLine cmdLine = calcVisualStudioArgs(options);
        SLANG_CHECK(hasArg(cmdLine, "/SUBSYSTEM:WINDOWS"));
        SLANG_CHECK(!hasArg(cmdLine, "/SUBSYSTEM:CONSOLE"));
    }
}
