// slang-serialize-container.h
#ifndef SLANG_SERIALIZE_CONTAINER_H
#define SLANG_SERIALIZE_CONTAINER_H

#include "core/slang-riff.h"
#include "slang-serialize-types.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/slang-profile.h"

namespace Slang
{

class EndToEndCompileRequest;


struct SerialContainerUtil
{
    struct WriteOptions
    {
        /// The source manager that is used by `SourceLoc`s in the input.
        ///
        /// If null, source location information will not be serialized
        /// as part of the output.
        ///
        /// If non-null, it must be the `SourceManager` that was used to
        /// create any `SourceLoc`s that appear in the module(s) that get
        /// written.
        ///
        SourceManager* sourceManagerToUseWhenSerializingSourceLocs =
            nullptr; ///< The source manager used for the SourceLoc in the input
    };

    struct ReadOptions
    {
        Session* session = nullptr;
        SourceManager* sourceManager = nullptr;
        NamePool* namePool = nullptr;
        SharedASTBuilder* sharedASTBuilder = nullptr;
        ASTBuilder* astBuilder =
            nullptr; // Optional. If not provided will create one in SerialContainerData.
        Linkage* linkage = nullptr;
        DiagnosticSink* sink = nullptr;
        bool readHeaderOnly = false;
        String modulePath;
    };

    /// Verify IR serialization
    static SlangResult verifyIRSerialize(
        IRModule* module,
        Session* session,
        const WriteOptions& options);

    /// Write the request to the stream
    static SlangResult write(
        FrontEndCompileRequest* frontEndReq,
        const WriteOptions& options,
        Stream* stream);
    static SlangResult write(
        EndToEndCompileRequest* request,
        const WriteOptions& options,
        Stream* stream);
    static SlangResult write(Module* module, const WriteOptions& options, Stream* stream);
};

struct StringChunk : RIFF::DataChunk
{
public:
    String getValue() const;
};

struct IRModuleChunk : RIFF::ListChunk
{
};

struct ASTModuleChunk : RIFF::ListChunk
{
};

struct ModuleChunk : RIFF::ListChunk
{
public:
    static ModuleChunk const* find(RIFF::ListChunk const* baseChunk);

    String getName() const;

    IRModuleChunk const* findIR() const;
    ASTModuleChunk const* findAST() const;

    SHA1::Digest getDigest() const;

    RIFF::ChunkList<StringChunk> getFileDependencies() const;

    /// Append the dependency kinds recorded parallel to `getFileDependencies()` to `outKinds`.
    /// Modules serialized before dependency-kind tracking have no such chunk and contribute
    /// nothing, so a fresh list stays empty.
    void getFileDependencyKinds(List<slang::DependencyKind>& outKinds) const;
};

struct EntryPointChunk : RIFF::ListChunk
{
public:
    String getMangledName() const;
    String getName() const;
    Profile getProfile() const;
};

struct ContainerChunk : RIFF::ListChunk
{
public:
    static ContainerChunk const* find(RIFF::ListChunk const* baseChunk);

    RIFF::ChunkList<ModuleChunk> getModules() const;

    RIFF::ChunkList<EntryPointChunk> getEntryPoints() const;
};

struct DebugChunk : RIFF::ListChunk
{
public:
    /// Search for a debug information chunk.
    static DebugChunk const* find(RIFF::ListChunk const* baseChunk);

    /// Search for a debug information chunk.
    ///
    /// The search will initially look in `baseChunk`, but
    /// if that fails, it will fall back to the `containerChunk`
    /// if that is non-null.
    ///
    static DebugChunk const* find(
        RIFF::ListChunk const* baseChunk,
        RIFF::ListChunk const* containerChunk);
};

SlangResult readSourceLocationsFromDebugChunk(
    DebugChunk const* debugChunk,
    SourceManager* sourceManager,
    RefPtr<SerialSourceLocReader>& outReader);

} // namespace Slang

#endif
