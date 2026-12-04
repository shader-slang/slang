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

/// Diagnose integer divisions, remainders and shifts that have constant operands and a
/// target-defined result, such as `INT_MIN / -1` or `1 << 32`, on targets that reject them: WGSL
/// rejects all of them, and D3D rejects the divisions and remainders. SCCP leaves such an operation
/// unfolded with a warning, and other targets compute a target-defined value for it.
///
/// `linkAndOptimizeIR` runs the check after specialization, inlining and simplification, and before
/// target legalization, because WGSL legalization wraps a constant shift count in a cast. The check
/// runs in every optimization mode, because the downstream compiler rejects the operation either
/// way.
void checkTargetDefinedConstantIntOps(
    IRModule* module,
    TargetRequest* target,
    DiagnosticSink* sink);
} // namespace Slang
