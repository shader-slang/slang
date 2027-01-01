// slang-serialize-ast.h
#ifndef SLANG_SERIALIZE_AST_H
#define SLANG_SERIALIZE_AST_H

#include "core/slang-riff.h"
#include "slang-serialize-source-loc.h"
#include "slang-serialize.h"
#include "slang/ast/slang-ast-all.h"
#include "slang/ast/slang-ast-builder.h"
#include "slang/ast/slang-ast-support-types.h"

namespace Slang
{
class Linkage;

void writeSerializedModuleAST(
    RIFF::BuildCursor& cursor,
    ModuleDecl* moduleDecl,
    SerialSourceLocWriter* sourceLocWriter);

/// Read a module AST from a chunk in `blobHoldingSerializedData`.
/// The reader retains the blob and source location reader. The caller must keep
/// the linkage, AST builder and any diagnostic sink alive for subsequent reads.
///
/// When `deferCoreLookups` is enabled, we use the address of each serialized
/// declaration to look up its extensions and associated declarations. This works
/// for the core module because it has no imports, so every declaration used as
/// a key is defined in the same file.
///
/// The maps start out incomplete. Use `ModuleDecl::findCandidateExtensions` and
/// `ModuleDecl::findDeclAssociations` to load entries as needed.
ModuleDecl* readSerializedModuleAST(
    Linkage* linkage,
    ASTBuilder* astBuilder,
    DiagnosticSink* sink,
    ISlangBlob* blobHoldingSerializedData,
    RIFF::Chunk const* chunk,
    SerialSourceLocReader* sourceLocReader,
    SourceLoc requestingSourceLoc,
    bool deferCoreLookups = false);

} // namespace Slang

#endif
