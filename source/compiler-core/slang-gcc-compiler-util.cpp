// slang-gcc-compiler-util.cpp
#include "slang-gcc-compiler-util.h"

#include "core/slang-char-util.h"
#include "core/slang-common.h"
#include "core/slang-io.h"
#include "core/slang-shared-library.h"
#include "core/slang-string-slice-pool.h"
#include "core/slang-string-util.h"
#include "slang-artifact-desc-util.h"
#include "slang-artifact-diagnostic-util.h"
#include "slang-artifact-representation-impl.h"
#include "slang-artifact-util.h"
#include "slang-com-helper.h"

#include <mutex>

namespace Slang
{

static Index _findVersionEnd(const UnownedStringSlice& in)
{
    Index numDots = 0;
    const Index len = in.getLength();

    for (Index i = 0; i < len; ++i)
    {
        const char c = in[i];
        if (CharUtil::isDigit(c))
        {
            continue;
        }
        if (c == '.')
        {
            if (numDots >= 2)
            {
                return i;
            }
            numDots++;
            continue;
        }
        return i;
    }
    return len;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::parseVersion(
    const UnownedStringSlice& text,
    const UnownedStringSlice& prefix,
    DownstreamCompilerDesc& outDesc)
{
    List<UnownedStringSlice> lines;
    StringUtil::calcLines(text, lines);

    for (auto line : lines)
    {
        Index prefixIndex = line.indexOf(prefix);
        if (prefixIndex < 0)
        {
            continue;
        }

        const UnownedStringSlice remainingSlice =
            UnownedStringSlice(line.begin() + prefixIndex + prefix.getLength(), line.end()).trim();

        const Index versionEndIndex = _findVersionEnd(remainingSlice);
        if (versionEndIndex < 0)
        {
            return SLANG_FAIL;
        }

        const UnownedStringSlice versionSlice(
            remainingSlice.begin(),
            remainingSlice.begin() + versionEndIndex);

        // Version is in format 0.0.0
        List<UnownedStringSlice> split;
        StringUtil::split(versionSlice, '.', split);
        List<Int> digits;

        for (auto v : split)
        {
            Int version;
            SLANG_RETURN_ON_FAIL(StringUtil::parseInt(v, version));
            digits.add(version);
        }

        if (digits.getCount() < 2)
        {
            return SLANG_FAIL;
        }

        outDesc.version.set(int(digits[0]), int(digits[1]));
        return SLANG_OK;
    }

    return SLANG_FAIL;
}

// Compiler version detection patterns
// Replaces parallel arrays with structured type for safety
struct CompilerVersionPattern
{
    const char* versionPrefix;
    SlangPassThrough compilerType;
};

static const CompilerVersionPattern s_compilerVersionPatterns[] = {
    {"clang version", SLANG_PASS_THROUGH_CLANG},
    {"gcc version", SLANG_PASS_THROUGH_GCC},
    {"Apple LLVM version", SLANG_PASS_THROUGH_CLANG},
    {"Apple metal version", SLANG_PASS_THROUGH_METAL},
};

SlangResult GCCDownstreamCompilerUtil::calcVersion(
    const ExecutableLocation& exe,
    DownstreamCompilerDesc& outDesc)
{
    CommandLine cmdLine;
    cmdLine.setExecutableLocation(exe);
    cmdLine.addArg("-v");

    ExecuteResult exeRes;
    SLANG_RETURN_ON_FAIL(ProcessUtil::execute(cmdLine, exeRes));

    // Note: Compiler output may have additional words before version string
    // e.g., "Ubuntu clang version 14.0.0" or "gcc version 13.1.0"
    // Try each known version prefix pattern
    for (const auto& pattern : s_compilerVersionPatterns)
    {
        outDesc.type = pattern.compilerType;
        UnownedStringSlice prefix(pattern.versionPrefix);

        if (SLANG_SUCCEEDED(parseVersion(exeRes.standardError.getUnownedSlice(), prefix, outDesc)))
        {
            return SLANG_OK;
        }
    }

    return SLANG_FAIL;
}

namespace
{ // anonymous

enum class LineParseResult
{
    Single,       ///< It's a single line
    Start,        ///< Line was the start of a message
    Continuation, ///< Not totally clear, add to previous line if nothing else hit
    Ignore,       ///< Ignore the line
};

// String constants - single source of truth for compiler/error pattern matching
struct GCCPatternStrings
{
    static constexpr const char* CLANG = "clang";
    static constexpr const char* GCC = "gcc";
    static constexpr const char* GPP = "g++";
    static constexpr const char* COLLECT2 = "collect2";
    static constexpr const char* METAL = "metal";
    static constexpr const char* LD = "ld";
    static constexpr const char* MOLD = "mold";
    static constexpr const char* UNDEFINED_REF = "undefined reference";
    static constexpr const char* LD_RETURNED = "ld returned";
    static constexpr const char* LINKER_FAILED = "linker command failed";
    static constexpr const char* LINK_KEYWORD = "link";
};

// Pattern matcher interface for GCC-family compiler output
// Each pattern has a priority (lower = checked first) and a tryParse function
// that attempts to match and extract diagnostic information from a line
struct GCCPatternMatcher
{
    int priority;            // Lower values = higher priority (checked first)
    const char* patternName; // Human-readable name for debugging

    // Attempt to parse the line. Returns SLANG_OK if pattern matches.
    // On success, fills outDiagnostic and outLineParseResult.
    // On failure (pattern doesn't match), returns SLANG_FAIL.
    SlangResult (*tryParse)(
        SliceAllocator& allocator,
        const UnownedStringSlice& line,
        const List<UnownedStringSlice>& split,
        LineParseResult& outLineParseResult,
        ArtifactDiagnostic& outDiagnostic);
};

} // namespace

static SlangResult _parseSeverity(
    const UnownedStringSlice& in,
    ArtifactDiagnostic::Severity& outSeverity)
{
    typedef ArtifactDiagnostic::Severity Severity;

    if (in == "error" || in == "fatal error")
    {
        outSeverity = Severity::Error;
    }
    else if (in == "warning")
    {
        outSeverity = Severity::Warning;
    }
    else if (in == "info" || in == "note")
    {
        outSeverity = Severity::Info;
    }
    else
    {
        return SLANG_FAIL;
    }
    return SLANG_OK;
}

// Pattern parsers - each handles a specific error format
// Ordered from simplest to most complex for easier understanding

// Fallback: Continuation line (always succeeds)
static SlangResult _parseContinuation(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(allocator);
    SLANG_UNUSED(line);
    SLANG_UNUSED(split);
    SLANG_UNUSED(outDiagnostic);

    outLineParseResult = LineParseResult::Continuation;
    return SLANG_OK;
}

// Pattern: severity:message (e.g., "error: message")
static SlangResult _parseSimpleSeverity(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    if (split.getCount() != 2)
        return SLANG_FAIL;

    const auto split0 = split[0].trim();

    if (SLANG_FAILED(_parseSeverity(split0, outDiagnostic.severity)))
        return SLANG_FAIL;

    outDiagnostic.stage = ArtifactDiagnostic::Stage::Compile;
    outDiagnostic.text = allocator.allocate(split[1].trim());
    outLineParseResult = LineParseResult::Single;

    return SLANG_OK;
}

// Pattern: file:line:message (link error with line number, no column)
// Handles: /usr/include/stdio2.h:112: undefined reference to `thing'
static SlangResult _parseFileLineMessage(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    if (split.getCount() < 3)
        return SLANG_FAIL;

    // Must contain "undefined reference" to be a link error
    if (split[2].indexOf(UnownedStringSlice(GCCPatternStrings::UNDEFINED_REF)) == -1)
        return SLANG_FAIL;

    // The message is the rest of the line, because the name of a C++ symbol has colons of its
    // own: undefined reference to `Foo::bar()'
    const auto text = UnownedStringSlice(split[2].begin(), split.getLast().end()).trim();

    // Parse line number
    Int lineNumber = 0;
    if (SLANG_FAILED(StringUtil::parseInt(split[1].trim(), lineNumber)))
        return SLANG_FAIL;

    outDiagnostic.filePath = allocator.allocate(split[0]);
    outDiagnostic.location.line = lineNumber;
    outDiagnostic.location.column = 0;
    outDiagnostic.severity = ArtifactDiagnostic::Severity::Error;
    outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;
    outDiagnostic.text = allocator.allocate(text);
    outLineParseResult = LineParseResult::Single;

    return SLANG_OK;
}

/// Returns whether `field` is an offset in a section, which is how the linker locates a reference
/// in an object file: `(.text+0x19)`.
static bool _isSectionOffset(const UnownedStringSlice& field)
{
    return field.startsWith("(") && field.endsWith(")") && field.indexOf(toSlice("+0x")) >= 0;
}

/// Returns the message that the linker wrote after a location, which starts at the field
/// `messageIndex`, and sets `outSeverity` to the severity that the message states, or to an error.
static UnownedStringSlice _getLocatedLinkerMessage(
    const List<UnownedStringSlice>& split,
    Index messageIndex,
    ArtifactDiagnostic::Severity& outSeverity)
{
    // The message is an error unless it states another severity at its start, as the linker
    // does for a link that succeeds:
    //
    //     /tmp/user.o:(.data.rel+0x0): warning: the use of `tmpnam' is dangerous
    outSeverity = ArtifactDiagnostic::Severity::Error;
    if (messageIndex + 1 < split.getCount() &&
        SLANG_SUCCEEDED(_parseSeverity(split[messageIndex].trim(), outSeverity)))
    {
        messageIndex++;
    }

    // The message is the rest of the line, because it can have colons of its own, as the
    // qualified name of "undefined reference to `Foo::bar()'" has.
    return UnownedStringSlice(split[messageIndex].begin(), split.getLast().end()).trim();
}

// Pattern: [objectfile:]file[:line]:(section+0x0):message (a message that the linker locates
// by an offset in a section)
// Handles: test-link.c:(.text+0xa):undefined reference to `thing'
//          libuser.a(user.o):(.data.rel+0x0): undefined reference to `thing'
static SlangResult _parseTextSectionError(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    // GNU ld writes the object file, then the source file when it knows it, then the line when
    // the object file has debug information. It leaves the object file out when a line before
    // the message names it together with the function. The section offset follows:
    //
    //     /tmp/user.o:(.data.rel+0x0): ...
    //     /tmp/user.o:/home/user/user.c:2:(.data.rel+0x0): ...
    //     user.c:(.text+0x9): ...
    //     /home/user/user.c:2:(.text+0x9): ...
    //
    // The section is `.text` for a reference that code makes, and a data section such as
    // `.data.rel` for one that data makes, for example a global function pointer whose initial
    // value is an undefined function.
    Index offsetIndex = -1;
    for (Index i = 1; i <= 3 && i + 1 < split.getCount(); ++i)
    {
        if (_isSectionOffset(split[i].trim()))
        {
            offsetIndex = i;
            break;
        }
    }
    if (offsetIndex < 0)
        return SLANG_FAIL;

    // The file of the diagnostic is the source file when the linker names one, and the object
    // file otherwise. Only the object file can come before it: the gold linker names the
    // function there, `user.o:user.c:function main:(.text+0x9)`, which is not this form.
    Index fileIndex = offsetIndex - 1;
    Int lineNumber = 0;
    if (fileIndex > 0 && SLANG_SUCCEEDED(StringUtil::parseInt(split[fileIndex].trim(), lineNumber)))
        fileIndex--;
    if (fileIndex > 1)
        return SLANG_FAIL;

    const UnownedStringSlice text =
        _getLocatedLinkerMessage(split, offsetIndex + 1, outDiagnostic.severity);

    outDiagnostic.filePath = allocator.allocate(split[fileIndex].trim());
    outDiagnostic.location.line = lineNumber;
    outDiagnostic.location.column = 0;
    // Only the linker locates a message by a section offset.
    outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;
    outDiagnostic.text = allocator.allocate(text);
    outLineParseResult = LineParseResult::Single;

    return SLANG_OK;
}

// Pattern: compiler:severity:message (e.g., "clang: error: message")
static SlangResult _parseCompilerCommandError(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    if (split.getCount() != 3)
        return SLANG_FAIL;

    const auto split0 = split[0].trim();
    const auto text = split[2].trim();

    // Check for compiler names (clang, metal, Clang, g++, gcc), and for collect2, the program
    // of gcc that runs the linker and reports that it failed.
    if (!split0.startsWith(UnownedStringSlice(GCCPatternStrings::CLANG)) &&
        !split0.startsWith(UnownedStringSlice(GCCPatternStrings::METAL)) &&
        !split0.startsWith(UnownedStringSlice::fromLiteral("Clang")) &&
        split0 != UnownedStringSlice(GCCPatternStrings::GPP) &&
        split0 != UnownedStringSlice(GCCPatternStrings::GCC) &&
        split0 != UnownedStringSlice(GCCPatternStrings::COLLECT2))
    {
        return SLANG_FAIL;
    }

    // Extract the severity
    SLANG_RETURN_ON_FAIL(_parseSeverity(split[1].trim(), outDiagnostic.severity));

    outDiagnostic.stage = ArtifactDiagnostic::Stage::Compile;

    // Check if this is a linker error
    if (text.startsWith(UnownedStringSlice(GCCPatternStrings::LINKER_FAILED)))
    {
        outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;
    }
    else if (text.startsWith(UnownedStringSlice(GCCPatternStrings::LD_RETURNED)))
    {
        outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;
    }

    outDiagnostic.text = allocator.allocate(text);
    outLineParseResult = LineParseResult::Start;

    return SLANG_OK;
}

// Pattern: objectfile:file:line:[severity:]message (a message that the linker locates by a
// source line of an object file)
// Handles: /tmp/data.o:/home/user/data.c:1: multiple definition of `gValue'; ...
//          /tmp/user.o:/home/user/user.c:13: warning: more undefined references to `thing' follow
static SlangResult _parseObjectFileLinkError(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    if (split.getCount() < 4)
        return SLANG_FAIL;

    // Check if first element has .o or .obj extension
    String ext = Path::getPathExt(split[0]);
    if (ext != "o" && ext != "obj")
        return SLANG_FAIL;

    // The line follows the source file. A line that starts with an object file and is not a
    // location has other fields there, for example the line that names the function of the
    // messages after it, whose fields come from the colons of a member function:
    //
    //     /tmp/user.o: in function `Foo::run()':
    Int lineNumber = 0;
    if (SLANG_FAILED(StringUtil::parseInt(split[2].trim(), lineNumber)))
        return SLANG_FAIL;

    // With `--warn-unresolved-symbols` the link succeeds, and the linker locates the sixth
    // reference in a row to one undefined symbol in this form, with the severity:
    //
    //     /tmp/user.o:/home/user/user.c:13: warning: more undefined references to `thing' follow
    const UnownedStringSlice text = _getLocatedLinkerMessage(split, 3, outDiagnostic.severity);

    outDiagnostic.filePath = allocator.allocate(split[1]);
    outDiagnostic.location.line = lineNumber;
    outDiagnostic.location.column = 0;
    outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;
    outDiagnostic.text = allocator.allocate(text);
    outLineParseResult = LineParseResult::Start;

    return SLANG_OK;
}

// Pattern: gcc:filename:link error:message (GCC 13.x format)
static SlangResult _parseGCC13LinkError(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    if (split.getCount() != 4)
        return SLANG_FAIL;

    const auto split0 = split[0].trim();
    const auto split1 = split[1].trim();
    const auto split2 = split[2].trim();

    // Check for GCC 13.x format: "gcc 13.3: filename: link error : message"
    // or "gcc 13.3: : link error : message" (when filename is empty)
    // Verify it's actually a link error by checking split[2] contains "link"
    if (!split0.startsWith(UnownedStringSlice(GCCPatternStrings::GCC)) &&
        !split0.startsWith(UnownedStringSlice(GCCPatternStrings::GPP)))
    {
        return SLANG_FAIL;
    }

    if (split2.indexOf(UnownedStringSlice(GCCPatternStrings::LINK_KEYWORD)) == -1)
        return SLANG_FAIL;

    // "link error" is not a standard severity keyword
    outDiagnostic.severity = ArtifactDiagnostic::Severity::Error;
    outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;

    // Use split1 as filename if not empty
    if (split1.getLength() > 0)
    {
        outDiagnostic.filePath = allocator.allocate(split1);
    }

    outDiagnostic.text = allocator.allocate(split[3].trim());
    outLineParseResult = LineParseResult::Single;

    return SLANG_OK;
}

// Pattern: file:line:column:severity:message (standard compile error)
static SlangResult _parseStandardCompileError(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    // Requires exactly 5+ splits: file:line:column:severity:message
    if (split.getCount() < 5)
        return SLANG_FAIL;

    // Must be valid severity
    if (SLANG_FAILED(_parseSeverity(split[3].trim(), outDiagnostic.severity)))
        return SLANG_FAIL;

    // Parse line number
    SLANG_RETURN_ON_FAIL(StringUtil::parseInt(split[1], outDiagnostic.location.line));

    // Parse column number (FIXES BUG: was missing in original)
    SLANG_RETURN_ON_FAIL(StringUtil::parseInt(split[2], outDiagnostic.location.column));

    outDiagnostic.stage = ArtifactDiagnostic::Stage::Compile;
    outDiagnostic.filePath = allocator.allocate(split[0]);
    outDiagnostic.text = allocator.allocate(split[4].begin(), split.getLast().end());
    outLineParseResult = LineParseResult::Start;

    return SLANG_OK;
}

// Pattern: mold:severity:message (mold linker errors)
// Handles: mold: error: undefined symbol: thing
static SlangResult _parseMoldError(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    SLANG_UNUSED(line);

    // Need at least 3 parts: mold:severity:message
    if (split.getCount() < 3)
        return SLANG_FAIL;

    const auto split0 = split[0].trim();
    if (split0 != UnownedStringSlice(GCCPatternStrings::MOLD))
        return SLANG_FAIL;

    // Parse severity
    if (SLANG_FAILED(_parseSeverity(split[1].trim(), outDiagnostic.severity)))
        return SLANG_FAIL;

    // mold is always a linker, so this is always a link-stage diagnostic
    outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;

    // Combine remaining parts as the message
    outDiagnostic.text = allocator.allocate(split[2].begin(), split.getLast().end());
    outLineParseResult = LineParseResult::Start;

    return SLANG_OK;
}

namespace
{ // anonymous

// Pattern registry - ORDERED by priority (low to high number)
// Priority ranges:
//   0-99:   Link errors (check first due to ambiguity with standard errors)
//   100-199: Compiler-prefixed errors (clang:, gcc:)
//   200-299: Standard compile errors (file:line:col:severity:msg)
//   300-399: Simple errors (severity:msg)
//   400+:    Fallback/continuation
static const GCCPatternMatcher s_gccPatterns[] = {
    // Link errors (priority 0-99)
    {15, "mold-error", _parseMoldError},
    {20, "gcc13-link-error", _parseGCC13LinkError},
    // A section offset locates a message whatever the fields before it are, so its pattern
    // comes before the one for an object file, a file and a line, which those fields can be.
    {25, "text-section-error", _parseTextSectionError},
    {30, "object-file-link-error", _parseObjectFileLinkError},
    {35, "file-line-message", _parseFileLineMessage},

    // Compiler-prefixed (priority 100-199)
    {100, "compiler-command-error", _parseCompilerCommandError},

    // Standard errors (priority 200-299)
    {200, "standard-compile-error", _parseStandardCompileError},

    // Simple patterns (priority 300-399)
    {300, "simple-severity", _parseSimpleSeverity},

    // Fallback (priority 400+)
    {400, "continuation", _parseContinuation},
};

} // anonymous namespace

/// Splits `line` into the fields that its colons separate. The drive letter of a Windows path
/// stays in the field of the path.
static void _splitFields(const UnownedStringSlice& line, List<UnownedStringSlice>& outSplit)
{
    StringUtil::split(line, ':', outSplit);

    // Handle Windows drive letters (C:, D:, etc.)
    // Combine drive letter with path: ["C", "path", ...] -> ["C:path", ...]
    if (outSplit.getCount() > 1 && outSplit[0].getLength() == 1)
    {
        const char c = outSplit[0][0];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))
        {
            UnownedStringSlice path(outSplit[0].begin(), outSplit[1].end());
            outSplit.removeAt(0);
            outSplit[0] = path;
        }
    }
}

/// Parses `line`, whose fields are `split`, with the first pattern of `s_gccPatterns` that
/// recognizes it.
static void _parseWithPatterns(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    const List<UnownedStringSlice>& split,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    // Try each pattern matcher in priority order until one succeeds
    for (const auto& pattern : s_gccPatterns)
    {
        if (SLANG_SUCCEEDED(
                pattern.tryParse(allocator, line, split, outLineParseResult, outDiagnostic)))
        {
            return;
        }
    }

    // No pattern matched - should not happen as _parseContinuation always succeeds
    outLineParseResult = LineParseResult::Continuation;
}

/// Returns whether `program` names the linker `ld`, which writes its name before its messages.
static bool _isLinkerProgram(const UnownedStringSlice& program)
{
    // The name can have a directory (`/usr/bin/ld`), the target of a cross linker
    // (`x86_64-linux-gnu-ld`), the flavor of GNU ld (`ld.bfd`, `ld.gold`) and the extension of
    // an executable of Windows (`ld.exe`).
    UnownedStringSlice name = program;
    const Index separatorIndex = Path::findLastSeparatorIndex(name);
    if (separatorIndex >= 0)
        name = name.tail(separatorIndex + 1);
    for (const auto& suffix : {toSlice(".exe"), toSlice(".bfd"), toSlice(".gold")})
    {
        if (name.endsWith(suffix))
            name = name.head(name.getLength() - suffix.getLength());
    }
    return name == UnownedStringSlice(GCCPatternStrings::LD) || name.endsWith("-ld");
}

/// Parses `message`, which the linker wrote after its own name, into a diagnostic of the link
/// stage.
static void _parseLinkerMessage(
    SliceAllocator& allocator,
    const UnownedStringSlice& message,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    // Consider a link that fails because a member of a static library refers to a function
    // that nothing defines, and because a library is missing:
    //
    //     /usr/bin/ld: libuser.a(user.o):(.data.rel+0x0): undefined reference to `missing'
    //     /usr/bin/ld: cannot find -lother: No such file or directory
    //     collect2: error: ld returned 1 exit status
    //
    // The first message locates an error in the form that a linker without the name before
    // its messages uses as well, so one of the patterns recognizes it.
    List<UnownedStringSlice> split;
    _splitFields(message, split);
    _parseWithPatterns(allocator, message, split, outLineParseResult, outDiagnostic);

    if (outLineParseResult == LineParseResult::Continuation)
    {
        // No pattern recognizes the second message. The linker does not say whether such a
        // message is an error, so it is a note: the compiler driver reports in the line after
        // the messages of the linker that the link failed.
        outDiagnostic = ArtifactDiagnostic();
        outDiagnostic.severity = ArtifactDiagnostic::Severity::Info;
        UnownedStringSlice text = message;

        // A message that does state its severity has it at the start, or after the file that
        // the message is about:
        //
        //     error: user.o: multiple definition of 'thing'
        //     /tmp/main.o: warning: relocation against `thing' in read-only section `.text'
        for (Index i = 0; i < 2 && i + 1 < split.getCount(); ++i)
        {
            if (SLANG_FAILED(_parseSeverity(split[i].trim(), outDiagnostic.severity)))
                continue;
            if (i > 0)
                outDiagnostic.filePath = allocator.allocate(split[0].trim());
            text = UnownedStringSlice(split[i + 1].begin(), message.end()).trim();
            break;
        }

        outDiagnostic.text = allocator.allocate(text);
        outLineParseResult = LineParseResult::Start;
    }

    outDiagnostic.stage = ArtifactDiagnostic::Stage::Link;
}

static SlangResult _parseGCCFamilyLine(
    SliceAllocator& allocator,
    const UnownedStringSlice& line,
    LineParseResult& outLineParseResult,
    ArtifactDiagnostic& outDiagnostic)
{
    // Set to default case
    outLineParseResult = LineParseResult::Ignore;

    /* Example error output patterns handled by pattern matchers:

    Standard compile error (file:line:column:severity:message):
        tests/cpp-compiler/c-compile-error.c:8:13: error: 'b' was not declared in this scope
        int a = b + c;
        ^

    Link errors with ld prefix:
        /tmp/ccS0JCWe.o:c-compile-link-error.c:(.rdata$.refptr.thing[.refptr.thing]+0x0): undefined
        reference to `thing' collect2: error: ld returned 1 exit status

    Messages that GNU ld writes after its own name:
        /usr/bin/ld: cannot find -luser: No such file or directory
        /usr/bin/ld: libuser.a(user.o):(.data.rel+0x0): undefined reference to `thing'
        /usr/bin/ld: /tmp/ccvGdERe.o: in function `main':
        c-compile-link-error.c:(.text+0xf): undefined reference to `thing'
        collect2: error: ld returned 1 exit status

    Clang/GCC command errors:
        clang: warning: treating 'c' input as 'c++' when in C++ mode, this behavior is deprecated
        [-Wdeprecated] Undefined symbols for architecture x86_64:
        "_thing", referenced from:
        _main in c-compile-link-error-a83ace.o
        ld: symbol(s) not found for architecture x86_64
        clang: error: linker command failed with exit code 1 (use -v to see invocation)

    Link errors with file:line:section:message format:
        /tmp/c-compile-link-error-ccf151.o: In function `main':
        c-compile-link-error.c:(.text+0x19): undefined reference to `thing'
        clang: error: linker command failed with exit code 1 (use -v to see invocation)

    GCC 13.x link errors:
        gcc 13.3: filename: link error : undefined reference to `thing'

    Fatal errors (missing headers):
        /path/slang-cpp-prelude.h:4:10: fatal error: ../slang.h: No such file or directory
        #include "slang.h"
        ^~~~~~~~~~~~
        compilation terminated.

    Command-line errors:
        g++: error: unrecognized command line option '-std=c++14'

    See pattern matcher functions above for detailed parsing logic.
    */

    /* /tmp/c-compile-link-error-301c8c.o: In function `main':
       /home/travis/build/shader-slang/slang/tests/cpp-compiler/c-compile-link-error.c:10: undefined
       reference to `thing' clang-7: error: linker command failed with exit code 1 (use -v to see
       invocation)*/

    outDiagnostic.stage = ArtifactDiagnostic::Stage::Compile;

    // Split by colons to extract diagnostic components
    List<UnownedStringSlice> split;
    _splitFields(line, split);

    if (split.getCount() > 1 && _isLinkerProgram(split[0].trim()))
    {
        const UnownedStringSlice message(split[1].begin(), line.end());
        _parseLinkerMessage(allocator, message.trim(), outLineParseResult, outDiagnostic);
        return SLANG_OK;
    }

    _parseWithPatterns(allocator, line, split, outLineParseResult, outDiagnostic);
    return SLANG_OK;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::parseOutput(
    const ExecuteResult& exeRes,
    IArtifactDiagnostics* diagnostics)
{
    LineParseResult prevLineResult = LineParseResult::Ignore;

    SliceAllocator allocator;

    diagnostics->reset();
    diagnostics->setRaw(SliceUtil::asCharSlice(exeRes.standardError));

    // Debug output for downstream compiler diagnostics
    // Set environment variable: SLANG_GCC_PARSER_DEBUG=1
    // This will print:
    //   1. Raw compiler stderr output
    //   2. Each parsed diagnostic with file:line:column and message
    // Useful for debugging compiler integration and error parsing issues
    // Thread-safe initialization using std::call_once
    static std::once_flag s_debugInitFlag;
    static bool s_debugEnabled = false;

    std::call_once(
        s_debugInitFlag,
        []()
        {
            StringBuilder envValue;
            if (SLANG_SUCCEEDED(PlatformUtil::getEnvironmentVariable(
                    UnownedStringSlice("SLANG_GCC_PARSER_DEBUG"),
                    envValue)))
            {
                UnownedStringSlice value = envValue.getUnownedSlice();
                if (value == "1" || value == "true" || value == "TRUE")
                {
                    s_debugEnabled = true;
                }
            }
        });

    if (s_debugEnabled)
    {
        // Debug output: show raw compiler output
        fprintf(stderr, "\n=== GCC/Clang Compiler Output (stderr) ===\n");
        fprintf(
            stderr,
            "%.*s",
            int(exeRes.standardError.getLength()),
            exeRes.standardError.begin());
        fprintf(stderr, "=== End Compiler Output ===\n\n");
        fprintf(stderr, "=== Parsing Diagnostics ===\n");
    }

    // We hold in workDiagnostics so as it is more convenient to append to the last with a
    // continuation also means we don't hold the allocations of building up continuations, just the
    // results when finally allocated at the end
    List<ArtifactDiagnostic> workDiagnostics;

    for (auto line : LineParser(exeRes.standardError.getUnownedSlice()))
    {
        ArtifactDiagnostic diagnostic;

        LineParseResult lineRes;

        SLANG_RETURN_ON_FAIL(_parseGCCFamilyLine(allocator, line, lineRes, diagnostic));

        switch (lineRes)
        {
        case LineParseResult::Start:
            {
                // It's start of a new message
                workDiagnostics.add(diagnostic);
                prevLineResult = LineParseResult::Start;
                break;
            }
        case LineParseResult::Single:
            {
                // It's a single message, without anything following
                workDiagnostics.add(diagnostic);
                prevLineResult = LineParseResult::Ignore;
                break;
            }
        case LineParseResult::Continuation:
            {
                if (prevLineResult == LineParseResult::Start ||
                    prevLineResult == LineParseResult::Continuation)
                {
                    if (workDiagnostics.getCount() > 0)
                    {
                        auto& last = workDiagnostics.getLast();

                        // TODO(JS): Note that this is somewhat wasteful as every time we append we
                        // just allocate more memory to hold the result. If we had an allocator
                        // dedicated to 'text' we could perhaps just append to the end of the last
                        // allocation
                        //
                        // We are now in a continuation, add to the last
                        StringBuilder buf;
                        buf.append(asStringSlice(last.text));
                        buf.append("\n");
                        buf.append(line);

                        last.text = allocator.allocate(buf);
                    }
                    prevLineResult = LineParseResult::Continuation;
                }
                break;
            }
        case LineParseResult::Ignore:
            {
                prevLineResult = lineRes;
                break;
            }
        default:
            return SLANG_FAIL;
        }
    }

    for (const auto& diagnostic : workDiagnostics)
    {
        diagnostics->add(diagnostic);
    }

    if (s_debugEnabled)
    {
        // Debug output: show parsed diagnostics
        fprintf(stderr, "=== Parsed Diagnostics Summary ===\n");
        fprintf(stderr, "Total diagnostics: %d\n", int(workDiagnostics.getCount()));
        for (Index i = 0; i < workDiagnostics.getCount(); ++i)
        {
            const auto& diag = workDiagnostics[i];
            const char* severityStr = "Unknown";
            switch (diag.severity)
            {
            case ArtifactDiagnostic::Severity::Error:
                severityStr = "Error";
                break;
            case ArtifactDiagnostic::Severity::Warning:
                severityStr = "Warning";
                break;
            case ArtifactDiagnostic::Severity::Info:
                severityStr = "Info";
                break;
            }
            const char* stageStr =
                diag.stage == ArtifactDiagnostic::Stage::Compile ? "Compile" : "Link";

            fprintf(stderr, "[%d] %s %s: ", int(i), stageStr, severityStr);

            if (asStringSlice(diag.filePath).getLength() > 0)
            {
                fprintf(
                    stderr,
                    "%.*s",
                    int(asStringSlice(diag.filePath).getLength()),
                    asStringSlice(diag.filePath).begin());
            }

            if (diag.location.line > 0)
            {
                fprintf(stderr, ":%d", int(diag.location.line));
                if (diag.location.column > 0)
                {
                    fprintf(stderr, ":%d", int(diag.location.column));
                }
            }

            fprintf(
                stderr,
                ": %.*s\n",
                int(asStringSlice(diag.text).getLength()),
                asStringSlice(diag.text).begin());
        }
        fprintf(stderr, "=== End Parsed Diagnostics ===\n\n");
    }

    if (exeRes.resultCode != 0)
    {
        // The patterns do not know every line that a compiler or a linker writes, so a compiler
        // can fail without a line that they take for an error, as
        // `clang: error: no such file or directory: 'missing.o'` shows. A caller reports the
        // failure from the error diagnostics, so the whole output becomes one when the lines
        // gave none.
        diagnostics->requireErrorDiagnostic();
    }

    if (diagnostics->hasOfAtLeastSeverity(ArtifactDiagnostic::Severity::Error))
    {
        diagnostics->setResult(SLANG_FAIL);
    }

    return SLANG_OK;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::calcCompileProducts(
    const CompileOptions& options,
    ProductFlags flags,
    IOSFileArtifactRepresentation* lockFile,
    List<ComPtr<IArtifact>>& outArtifacts)
{
    SLANG_ASSERT(options.modulePath.count);

    outArtifacts.clear();

    if (flags & ProductFlag::Execution)
    {
        StringBuilder builder;
        const auto desc = ArtifactDescUtil::makeDescForCompileTarget(options.targetType);
        SLANG_RETURN_ON_FAIL(
            ArtifactDescUtil::calcPathForDesc(desc, asStringSlice(options.modulePath), builder));

        auto fileRep = OSFileArtifactRepresentation::create(
            IOSFileArtifactRepresentation::Kind::Owned,
            builder.getUnownedSlice(),
            lockFile);
        auto artifact = ArtifactUtil::createArtifact(desc);
        artifact->addRepresentation(fileRep);

        outArtifacts.add(artifact);
    }

    return SLANG_OK;
}

/// Adds to `outArgs` the argument that links each library of `libraries` that is a binary for the
/// CPU.
static SlangResult _calcLibraryArgs(const Slice<IArtifact*>& libraries, List<String>& outArgs)
{
    for (IArtifact* artifact : libraries)
    {
        const auto artifactDesc = artifact->getDesc();
        if (ArtifactDescUtil::isCpuBinary(artifactDesc) &&
            artifactDesc.kind == ArtifactKind::Library)
        {
            ComPtr<IOSFileArtifactRepresentation> fileRep;
            SLANG_RETURN_ON_FAIL(artifact->requireFile(ArtifactKeep::Yes, fileRep.writeRef()));

            const UnownedStringSlice path(fileRep->getPath());
            if (fileRep->getKind() == IOSFileArtifactRepresentation::Kind::NameOnly)
            {
                // A library that has only a name, such as `slang-rt`, is one that the linker
                // finds in its library paths.
                outArgs.add(
                    String("-l") + ArtifactDescUtil::getBaseNameFromPath(artifactDesc, path));
            }
            else
            {
                // Consider `slangc main.slang -target exe -o main -r libuser.a`. The library is
                // a file, so the linker gets its path, as it gets the path of an object file.
                // With `-luser` the linker would search its library paths for a library of that
                // name instead: the current directory is not one of them, a file without the
                // `lib` prefix has no such name, and a shared library `libuser.so` of a library
                // path comes before the file that the user named.
                //
                // The compiler driver reads an argument that starts with a dash as an option, so
                // the relative path `-dir/libuser.a` is written as `./-dir/libuser.a`.
                StringBuilder arg;
                if (path.startsWith("-"))
                    arg << "./";
                arg << path;
                outArgs.add(arg.produceString());
            }
        }
    }
    return SLANG_OK;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::calcArgs(
    const CompileOptions& options,
    CommandLine& cmdLine)
{
    SLANG_ASSERT(options.modulePath.count);

    // Only the Visual Studio toolchain links an image without a C runtime library or with an
    // entry point of its own. On the platforms of this compiler family, the C library of the
    // system starts an image and provides its functions.
    if (options.disableCRT || options.entryPointName.count)
        return SLANG_E_NOT_IMPLEMENTED;

    PlatformKind platformKind = (options.platform == PlatformKind::Unknown)
                                    ? PlatformUtil::getPlatformKind()
                                    : options.platform;

    const auto targetDesc = ArtifactDescUtil::makeDescForCompileTarget(options.targetType);

    if (options.sourceLanguage == SLANG_SOURCE_LANGUAGE_CPP)
    {
        cmdLine.addArg("-fvisibility=hidden");

        // C++17 since we share headers with slang itself (which uses c++17)
        cmdLine.addArg("-std=c++17");
    }

    if (targetDesc.payload == ArtifactDesc::Payload::MetalAIR)
    {
        // The Metal language standard must be at least as high as the highest Metal feature the
        // emitter used, otherwise the metal compiler rejects version-gated syntax (e.g. the
        // `[[required_threads_per_threadgroup]]` attribute is metal4.0-only). Slang decides the
        // version from the target's metallib capability and passes it here; when it is left unset
        // we keep the historical default so no existing Metal compile changes behavior.
        if (options.metalLanguageVersion.isSet())
        {
            StringBuilder std;
            std << "-std=metal" << Int32(options.metalLanguageVersion.m_major) << "."
                << Int32(options.metalLanguageVersion.m_minor);
            cmdLine.addArg(std.produceString());
        }
        else
        {
            cmdLine.addArg("-std=metal3.1");
        }

        if (options.flags & CompileOptions::Flag::EnableLogging)
        {
            cmdLine.addArg("-fmetal-enable-logging");
        }
    }

    // Our generated code very often casts between dissimilar types with the
    // knowledge that they have the same representation. This is strictly
    // speaking UB, and GCC 10+ is happy to take advantage of this, stop it.
    cmdLine.addArg("-fno-strict-aliasing");

    // TODO(JS): Here we always set -m32 on x86. It could be argued it is only necessary when
    // creating a shared library but if we create an object file, we don't know what to choose
    // because we don't know what final usage is. It could also be argued that the platformKind
    // could define the actual desired target - but as it stands we only have a target of 'Linux'
    // (as opposed to Win32/64). Really it implies we need an arch enumeration too.
    //
    // For now we just make X86 binaries try and produce x86 compatible binaries as fixes the
    // immediate problems.
#if SLANG_PROCESSOR_X86
    /* Used to specify the processor more broadly. For a x86 binary we need to make sure we build
    x86 builds even when on an x64 system. -m32 -m64*/
    cmdLine.addArg("-m32");
#endif

    switch (options.optimizationLevel)
    {
    case OptimizationLevel::None:
        {
            // No optimization
            cmdLine.addArg("-O0");
            break;
        }
    case OptimizationLevel::Default:
        {
            cmdLine.addArg("-Os");
            break;
        }
    case OptimizationLevel::High:
        {
            cmdLine.addArg("-O2");
            break;
        }
    case OptimizationLevel::Maximal:
        {
            cmdLine.addArg("-O3");
            break;
        }
    default:
        break;
    }

    switch (options.debugInfoType)
    {
    case DebugInfoType::None:
        // gcc accepts -g0, but it is effectively the same as not passing -g at all.
        //  No debug info is generated.
        cmdLine.addArg("-g0");
        break;

    case DebugInfoType::Minimal:
        // Minimal: Line numbers only for stack traces
        // Use -g1 for minimal debug info or -gline-tables-only if available
        cmdLine.addArg("-g1");
        break;

    case DebugInfoType::Standard:
        // Standard: Full debug information (GCC default level)
        cmdLine.addArg("-g2");
        break;

    case DebugInfoType::Maximal:
        // Maximal: Maximum debug information including macro definitions
        cmdLine.addArg("-g3");
        break;
    }

    if (options.flags & CompileOptions::Flag::Verbose)
    {
        cmdLine.addArg("-v");
    }

    switch (options.floatingPointMode)
    {
    case FloatingPointMode::Default:
        break;
    case FloatingPointMode::Precise:
        {
            // `a*b+c` is not fused, matching `-fp-mode precise` on SPIR-V and CUDA.
            cmdLine.addArg("-ffp-contract=off");

            // Metal defaults to fast math (`-fmetal-math-mode=fast`), which assumes no NaN or
            // Inf: it folds `x != x` to false and `x * 0.0` to 0.0, and selects the `metal::fast`
            // math functions. We turn it off explicitly, which also selects the `metal::precise`
            // functions. For GCC and Clang this is a no-op.
            cmdLine.addArg("-fno-fast-math");
            break;
        }
    case FloatingPointMode::Fast:
        {
            // We could enable SSE with -mfpmath=sse
            // But that would only make sense on a x64/x86 type processor and only if that feature
            // is present (it is on all x64)
            cmdLine.addArg("-ffast-math");
            break;
        }
    }

    StringBuilder moduleFilePath;
    SLANG_RETURN_ON_FAIL(ArtifactDescUtil::calcPathForDesc(
        targetDesc,
        asStringSlice(options.modulePath),
        moduleFilePath));

    cmdLine.addArg("-o");
    cmdLine.addArg(moduleFilePath);

    switch (options.targetType)
    {
    case SLANG_SHADER_SHARED_LIBRARY:
    case SLANG_HOST_SHARED_LIBRARY:
        {
            // Shared library
            cmdLine.addArg("-shared");

            if (PlatformUtil::isFamily(PlatformFamily::Unix, platformKind))
            {
                // Position independent
                cmdLine.addArg("-fPIC");
            }
            break;
        }
    case SLANG_HOST_EXECUTABLE:
        {
            cmdLine.addArg("-rdynamic");
            break;
        }
    case SLANG_OBJECT_CODE:
        {
            // Don't link, just produce object file
            cmdLine.addArg("-c");
            break;
        }
    default:
        break;
    }

    // Add defines
    for (const auto& define : options.defines)
    {
        StringBuilder builder;

        builder << "-D";
        builder << define.nameWithSig;
        if (define.value.count)
        {
            builder << "=" << asStringSlice(define.value);
        }

        cmdLine.addArg(builder);
    }

    // Add includes
    for (const auto& include : options.includePaths)
    {
        cmdLine.addArg("-I");
        cmdLine.addArg(asString(include));
    }

    // Link options
    if (0) // && options.targetType != TargetType::Object)
    {
        // linkOptions << "-Wl,";
        // cmdLine.addArg(linkOptions);
    }

    if (options.targetType == SLANG_SHADER_SHARED_LIBRARY)
    {
        if (!PlatformUtil::isFamily(PlatformFamily::Apple, platformKind))
        {
            // On MacOS, this linker option is not supported. That's ok though in
            // so far as on MacOS it does report any unfound symbols without the option.

            // Linker flag to report any undefined symbols as a link error
            cmdLine.addArg("-Wl,--no-undefined");
        }
    }

    // Files to compile, need to be on the file system.
    for (IArtifact* sourceArtifact : options.sourceArtifacts)
    {
        ComPtr<IOSFileArtifactRepresentation> fileRep;

        // TODO(JS):
        // Do we want to keep the file on the file system? It's probably reasonable to do so.
        SLANG_RETURN_ON_FAIL(sourceArtifact->requireFile(ArtifactKeep::Yes, fileRep.writeRef()));
        cmdLine.addArg(fileRep->getPath());
    }

    // Add the library paths

    if (options.libraryPaths.count && (options.targetType == SLANG_HOST_EXECUTABLE))
    {
        if (PlatformUtil::isFamily(PlatformFamily::Apple, platformKind))
            cmdLine.addArg("-Wl,-rpath,@loader_path,-rpath,@loader_path/../lib");
        else
            cmdLine.addArg("-Wl,-rpath,$ORIGIN,-rpath,$ORIGIN/../lib");
    }

    // Unless the compiler driver passes this option itself, as the gcc of Ubuntu does, the
    // linkers of this compiler family record every library of the command line as a dependency
    // of the image, whether or not the image uses it. The option applies to the libraries that
    // follow it.
    if (options.flags & CompileOptions::Flag::LinkOnlyUsedLibraries)
    {
        if (PlatformUtil::isFamily(PlatformFamily::Apple, platformKind))
            cmdLine.addArg("-Wl,-dead_strip_dylibs");
        else
            cmdLine.addArg("-Wl,--as-needed");
    }

    StringSlicePool libPathPool(StringSlicePool::Style::Default);

    for (const auto& libPath : options.libraryPaths)
    {
        libPathPool.add(libPath);
    }

    // The linkers of this compiler family resolve symbols in the order of the command line: an
    // input can use a library only if the library follows it. The libraries and the arguments of
    // the user can use the runtime libraries, so the runtime libraries follow both.
    List<String> libraryArgs;
    SLANG_RETURN_ON_FAIL(_calcLibraryArgs(options.libraries, libraryArgs));
    cmdLine.addArgs(libraryArgs.getBuffer(), libraryArgs.getCount());

    if (options.sourceLanguage == SLANG_SOURCE_LANGUAGE_CPP &&
        !PlatformUtil::isFamily(PlatformFamily::Windows, platformKind))
    {
        // Make STD libs available
        cmdLine.addArg("-lstdc++");
        // Make maths lib available
        cmdLine.addArg("-lm");
    }

    for (const auto& libPath : libPathPool.getAdded())
    {
        // Note that any escaping of the path is handled in the ProcessUtil::
        cmdLine.addArg("-L");
        cmdLine.addArg(libPath);
        cmdLine.addArg("-F");
        cmdLine.addArg(libPath);
    }

    // Add compiler specific options from user.
    for (auto compilerSpecificArg : options.compilerSpecificArguments)
    {
        const char* const arg = compilerSpecificArg;
        cmdLine.addArg(arg);
    }

    List<String> runtimeLibraryArgs;
    SLANG_RETURN_ON_FAIL(_calcLibraryArgs(options.runtimeLibraries, runtimeLibraryArgs));
    cmdLine.addArgs(runtimeLibraryArgs.getBuffer(), runtimeLibraryArgs.getCount());

    return SLANG_OK;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::createCompiler(
    const ExecutableLocation& exe,
    ComPtr<IDownstreamCompiler>& outCompiler)
{
    DownstreamCompilerDesc desc;
    SLANG_RETURN_ON_FAIL(GCCDownstreamCompilerUtil::calcVersion(exe, desc));

    auto compiler = new GCCDownstreamCompiler(desc);
    ComPtr<IDownstreamCompiler> compilerIntf(compiler);
    compiler->m_cmdLine.setExecutableLocation(exe);

    outCompiler.swap(compilerIntf);
    return SLANG_OK;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::locateGCCCompilers(
    const String& path,
    ISlangSharedLibraryLoader* loader,
    DownstreamCompilerSet* set)
{
    SLANG_UNUSED(loader);

    ComPtr<IDownstreamCompiler> compiler;
    if (SLANG_SUCCEEDED(createCompiler(ExecutableLocation(path, "g++"), compiler)))
    {
        // A downstream compiler for Slang must currently support C++17 - such that
        // the prelude and generated code works.
        //
        // The first version of gcc that supports stable `-std=c++17` is 9.0
        // https://gcc.gnu.org/projects/cxx-status.html

        auto desc = compiler->getDesc();
        if (desc.version.m_major < 9)
        {
            // If the version isn't 9 or higher, we don't add this version of the compiler.
            return SLANG_OK;
        }

        set->addCompiler(compiler);
    }
    return SLANG_OK;
}

/* static */ SlangResult GCCDownstreamCompilerUtil::locateClangCompilers(
    const String& path,
    ISlangSharedLibraryLoader* loader,
    DownstreamCompilerSet* set)
{
    SLANG_UNUSED(loader);

    ComPtr<IDownstreamCompiler> compiler;
    if (SLANG_SUCCEEDED(createCompiler(ExecutableLocation(path, "clang++"), compiler)))
    {
        set->addCompiler(compiler);
    }
    return SLANG_OK;
}

} // namespace Slang
