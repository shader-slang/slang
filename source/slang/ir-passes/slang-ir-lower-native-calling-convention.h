// slang-ir-lower-native-calling-convention.h
#pragma once

namespace Slang
{
struct IRInst;
struct IRModule;
class DiagnosticSink;
class TargetProgram;

/// Returns whether native code can refer to `inst`, a function or a global variable, by its
/// symbol: one that is `__extern_cpp`, `[DllExport]` or exported from the module.
bool isVisibleToNativeCode(IRInst* inst);

/// Returns whether `inst` is a function that native code calls or defines with the C calling
/// convention: one that `isVisibleToNativeCode` and is not an entry point.
///
/// Native code reaches an entry point through the dispatching functions that the back end
/// generates for it, so an entry point keeps the convention for Slang functions.
bool isNativeBoundaryFunc(IRInst* inst);

/// Rewrite the functions that native code calls or defines to the C calling convention of the
/// target, so that the back end can emit their signatures without knowing a convention.
///
/// A function type that follows the C calling convention carries an
/// `IRNativeCallingConventionAttr`. A function that the module defines keeps its body under
/// the convention for Slang functions, and a new function with the attribute takes over its
/// symbol and calls it. A function that the module only declares gets the attribute itself,
/// and every call to it converts its arguments and its result.
///
/// The pass runs on the targets that emit LLVM IR, after every pass that creates or changes a
/// function, and reports an error for a signature that it cannot pass on the target.
void lowerNativeCallingConvention(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink);

} // namespace Slang
