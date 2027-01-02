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
/// A function whose signature is the same under both conventions keeps its type, and one that
/// differs only in the extension of a narrow integer gets an `IRNativeCallingConventionAttr`
/// on its type, which tells the back end how the convention passes each value. A function
/// with a value that C passes in another form gets a second function. For a definition, a
/// new function that follows the C convention takes over the symbol and calls the definition.
/// For a declaration, a new function with the Slang signature takes over every use and calls
/// the declaration, whose type now follows the C convention.
///
/// A native function that the module only has the address of is a value whose type has an
/// `IRNativeFuncAttr`. The pass converts the arguments and the result of each call through
/// such a value where the call is, and replaces the type by the one that follows the C
/// convention.
///
/// A function of the virtual table of a COM interface is a value whose type has an
/// `IRNativeMemberFuncAttr`. Such a function follows the convention of a C++ member function,
/// which on Windows returns every aggregate through memory whose address follows `this`. The
/// pass converts the calls through such a value, and gives each function that the module stores
/// in a virtual table a function with that convention in its place.
///
/// The pass runs on the targets that emit LLVM IR, after every pass that creates or changes a
/// function, and reports an error for a signature that it cannot pass on the target.
void lowerNativeCallingConvention(
    IRModule* module,
    TargetProgram* targetProgram,
    DiagnosticSink* sink);

} // namespace Slang
