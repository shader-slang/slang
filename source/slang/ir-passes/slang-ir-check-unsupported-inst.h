#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;
class TargetRequest;

/// Diagnose instructions and types that the target cannot represent. The checks run at the end of
/// `linkAndOptimizeIR`, after address-space specialization, so they see the IR that the emitter
/// receives. They only reject input: a shader that passes them compiles the same way when they are
/// skipped, as they are under `-minimum-slang-optimization`.
void checkUnsupportedInst(IRModule* module, TargetRequest* target, DiagnosticSink* sink);

/// Diagnose resource types that cannot be represented in mutable local storage for compiled D3D
/// or Metal output.
///
/// Call after resource specialization and target lowering, including passes that create locals.
/// This validation is required regardless of the selected optimization mode. Other targets,
/// including HLSL source output, are not checked by this operation.
void checkUnsupportedResourceLocals(IRModule* module, TargetRequest* target, DiagnosticSink* sink);

/// BACKSTOP: reports host-only HGBC bytecode (`hgbc_asm`) that reached device code generation.
///
/// The capability system should reject these uses before linking, but it currently misses them in
/// two cases, so this check exists only until those are fixed:
/// - a `[require(hgbc)]` static method of a generic type, such as `RWStructuredBuffer<T>::alloc`,
///   does not contribute its requirement to the caller;
/// - a generic entry point does not take on the requirements of the conforming methods it is
///   specialized with, such as a `Grid.dispatch` lambda's `operator()`.
/// Without this check the emitter crashes or reports an internal error. Remove it once the
/// capability system reports these uses itself.
void checkHostOnlyInstsInDeviceCode(IRModule* module, TargetRequest* target, DiagnosticSink* sink);
} // namespace Slang
