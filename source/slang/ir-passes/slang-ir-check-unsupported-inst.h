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
///
/// The check concerns run-time operations that a target rejects. `checkUnevaluableConstExprInsts`
/// concerns target-defined values where the language requires a compile-time constant, on every
/// target.
void checkTargetDefinedConstantIntOps(
    IRModule* module,
    TargetRequest* target,
    DiagnosticSink* sink);

/// Diagnose each `constexpr*TargetDefined` instruction as an expression that is not a compile-time
/// constant (E40012). Such an instruction represents a constant expression, such as the array size
/// in `int data[N << S]` with `N = 1` and `S = 32`, whose value is target-defined and can never be
/// evaluated.
///
/// `linkAndOptimizeIR` runs the check after SCCP and before passes that need the value, such as
/// the buffer element type lowering, which reads array sizes. The check runs in every optimization
/// mode, because those passes run in every mode. `checkUnsupportedInst` reports the other
/// unevaluated constant expressions later.
///
/// The check concerns compile-time constants on every target. `checkTargetDefinedConstantIntOps`
/// concerns run-time operations with a target-defined result, which only some targets reject.
void checkUnevaluableConstExprInsts(IRModule* module, DiagnosticSink* sink);

/// Diagnose every class in `module` if `target` cannot represent class instances; see
/// `doesTargetSupportClassInstances`.
///
/// The check runs after linking, specialization and dead-code elimination, when the classes that
/// remain are the ones that the generated code uses. A class that nothing uses is gone by then,
/// together with the destroy function that the front end generated for it.
///
/// The check is a backstop. The front end already rejects a class used on an unsupported target,
/// because every class requires the capability `cpu_host_cpp`. This check reports a class only
/// when that capability check is turned off (`-ignore-capabilities`) or lets the use through,
/// so that no target receives a class that it cannot represent.
void checkUnsupportedClassTypes(IRModule* module, TargetRequest* target, DiagnosticSink* sink);

/// Diagnose every pointer type that the code in `module` uses and whose pointed-to data holds a
/// resource, such as a texture, a sampler or a buffer. A use by debug information does not count,
/// because the debug information of a program is not a reason to reject it. The check is for a
/// target that runs resource type legalization; any other target keeps a resource in memory, where
/// a pointer can point to it.
void checkUnsupportedPointersToResources(
    IRModule* module,
    TargetRequest* target,
    DiagnosticSink* sink);

/// Remove every debug variable whose type is a pointer type that
/// `checkUnsupportedPointersToResources` rejects, or a pointer to or an array of such pointers, and
/// return true if there was one. The pass runs before that check, because the values of such a
/// variable are pointers that the check reports unless dead-code elimination removes them first.
bool removeDebugVarsOfPointersToResources(IRModule* module);

/// Report E41048 for every `isUniquelyReferenced` whose operand is not the address of a counted
/// reference, in the functions and in the initializers of the global variables of `module`.
///
/// A target that supports class instances runs the check once `lowerOptionalType` and
/// `lowerComInterfaces` are done, which is when the code is specialized and every counted
/// reference has a type for which `isCountedReferenceType` holds.
void checkIsUniquelyReferencedOperands(IRModule* module, DiagnosticSink* sink);
} // namespace Slang
