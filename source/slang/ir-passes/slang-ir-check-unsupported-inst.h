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

/// Diagnose every class in `module` if `target` cannot represent class instances; see
/// `doesTargetSupportClassInstances`.
///
/// The check runs after linking, specialization and dead-code elimination, when the classes that
/// remain are the ones that the generated code uses. A class that nothing uses is gone by then,
/// together with the destroy function that the front end generated for it.
///
/// Capability checking rejects most uses of a class earlier, because every class requires the
/// capability `cpu_host_cpp`. This check reports the uses that capability checking accepts or
/// does not see, so that no target receives a class that it cannot represent.
void checkUnsupportedClassTypes(IRModule* module, TargetRequest* target, DiagnosticSink* sink);
} // namespace Slang
