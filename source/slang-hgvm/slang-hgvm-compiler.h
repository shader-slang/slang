// hgbc-compiler.h
#pragma once

#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"


namespace Slang::HGVM
{

/// Caches Slang sessions by compiler options and ordered search paths for HGBC hosts.
/// A null entryPointName selects all concrete [host] entry points in the source module.
/// A compiler instance represents a source snapshot; create a new instance to reload changed files.
class HGBCCompiler : public Slang::RefObject
{
public:
    /// Uses the supplied filesystem for source paths and imports. The filesystem and its contents
    /// belong to this compiler's source snapshot; a null filesystem uses the native filesystem.
    explicit HGBCCompiler(
        slang::IGlobalSession* globalSession,
        ISlangFileSystemExt* fileSystem = nullptr);
    ~HGBCCompiler();
    HGBCCompiler(const HGBCCompiler&) = delete;
    HGBCCompiler& operator=(const HGBCCompiler&) = delete;

    /// Reflection from the same compiler session that emitted the bytecode.
    /// A compile without a named entry point returns just the source module.
    struct Reflection
    {
        Slang::ComPtr<slang::IModule> module;
        Slang::ComPtr<slang::IEntryPoint> entryPoint;
    };

    /// Compiles the source to HGBC and optionally returns the checked declarations.
    ///
    /// `richDiagnostics` selects the rich diagnostic layout, which quotes the source line under an
    /// `error[E…]` header and points at it with ` --> path:line:column`. Without it, diagnostics
    /// that have no rich form use the one-line `path(line): error N: message` layout, which test
    /// expectations match.
    SlangResult compile(
        const char* sourcePath,
        const char* entryPointName,
        const char* const* additionalSearchPaths,
        SlangInt additionalSearchPathCount,
        SlangDebugInfoLevel debugInfoLevel,
        SlangDiagnosticColor diagnosticColor,
        Slang::ComPtr<slang::IBlob>& outCode,
        Slang::String& outDiagnostics,
        bool reportCheckpointIntermediates = false,
        bool richDiagnostics = false,
        Reflection* outReflection = nullptr);

private:
    struct Impl;
    RefPtr<Impl> m_impl;
};

/// Compiles selected host entry points to HGBC using a temporary compiler instance.
SlangResult compileHGBCProgram(
    const char* sourcePath,
    const char* entryPointName,
    const char* const* additionalSearchPaths,
    SlangInt additionalSearchPathCount,
    SlangDebugInfoLevel debugInfoLevel,
    SlangDiagnosticColor diagnosticColor,
    Slang::ComPtr<slang::IBlob>& outCode,
    Slang::String& outDiagnostics,
    bool reportCheckpointIntermediates = false);

} // namespace Slang::HGVM
