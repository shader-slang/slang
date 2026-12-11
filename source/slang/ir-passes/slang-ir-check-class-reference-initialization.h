#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Report an error wherever a constructor, an `out` parameter or a local variable lets a class
/// reference be observed before it is assigned. `module` must be the IR right after lowering,
/// before SSA construction turns local variables into values.
void checkClassReferenceInitialization(IRModule* module, DiagnosticSink* sink);

/// Report an error wherever specialized code could observe a class reference before it is
/// assigned, in storage whose type depends on a type parameter. `module` must be specialized
/// and must still have its `Optional` types.
void checkSpecializedClassReferenceInitialization(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
