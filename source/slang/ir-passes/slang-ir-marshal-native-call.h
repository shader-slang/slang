// slang-ir-marshal-native-call.h
#pragma once

#include "core/slang-basic.h"

namespace Slang
{
class DiagnosticSink;
struct IRModule;
struct IRBuilder;
struct IRType;
struct IRFunc;
struct IRFuncType;
struct IRCall;
struct IRInst;

class NativeCallMarshallingContext
{
public:
    DiagnosticSink* diagnosticSink = nullptr;

    /// Whether `marshalNativeCall` marks each argument that it converts, such as a `String`,
    /// with `keepPinnedUntilHere` behind the call. A pass sets it when the target counts
    /// references, because only such a target runs the ownership pass, which reads the markers
    /// and removes them.
    bool pinsConvertedArguments = false;

public:
    /// Return the type that a value of `type` has in a native function signature. A reference
    /// to a `[COM]` interface is its own native type, because COM and the ownership pass agree
    /// on who owns the references of a call (see slang-ir-explicit-ownership.h).
    IRType* getNativeType(IRBuilder& builder, IRType* type);

    // Get a native function type of `func`.
    IRFuncType* getNativeFuncType(IRBuilder& builder, IRFuncType* declaredFuncType);

    /// Returns whether every parameter and the result of `func` can cross a native `[DllImport]`
    /// or `[DllExport]` boundary, and diagnoses each one that cannot. The function only validates;
    /// it generates no marshalling code.
    ///
    /// Only types without managed elements have a lifetime that native code can honor, so a
    /// signature may use plain-old-data types (scalars, vectors, matrices, `NativeString`, raw
    /// pointers to such types, `NativeRef<I>` for a `[COM]` interface `I`, and structs and
    /// fixed-size arrays of them) and `[COM]` interfaces, whose ownership follows
    /// `AddRef`/`Release`. A `String` is additionally accepted as a by-value input parameter,
    /// because the call only borrows its bytes (an import passes `const char*`) or copies them (an
    /// export builds a new `String`). So is a struct that conforms to `__INativeMarshal`, which
    /// crosses as its `NativeType`. Any other `String` or such struct, and any class, resource,
    /// ordinary interface, or aggregate containing one, is rejected.
    bool isFunctionSignatureValidForNativeCall(IRFunc* func);

    /// Returns whether `implFunc`, which implements a `[COM]` interface method, can be called
    /// from native code through the interface, and diagnoses each parameter or result that cannot
    /// cross that boundary. The rules are those of `isFunctionSignatureValidForNativeCall`,
    /// because native code calling the method faces the same ownership questions as one calling
    /// a `[DllExport]` function. The receiver, which `implFunc` takes as its first parameter, is
    /// not checked, because native code passes it as the interface pointer.
    bool isComMethodSignatureValidForNativeCall(IRFunc* implFunc);

    // Insert a call at builder's current position into a native func with original arguments.
    // `originalArgs` will be marshalled to native args before the actual call.
    // returns the managed result value of the call.
    // Note: additional insts maybe inserted after the call inst to marshal the native output values
    // back to non-native arguments/return values.
    IRInst* marshalNativeCall(
        IRBuilder& builder,
        IRFuncType* originalFuncType,
        IRFuncType* nativeFuncType,
        IRInst* nativeFunc,
        Int argCount,
        IRInst* const* originalArgs);

    // Marshal a managed value to a native value for input into a native functions.
    void marshalManagedValueToNativeValue(
        IRBuilder& builder,
        IRType* originalParamType,
        IRInst* originalArg,
        List<IRInst*>& args);

    // Marshal a managed value to a native value for the return value of a native function.
    void marshalManagedValueToNativeResultValue(IRInst* originalArg, List<IRInst*>& args);

    /// Convert `nativeValue`, which native code passed or returned, to the value of
    /// `managedType` that the declaration of the parameter or result asks for.
    IRInst* marshalNativeValueToManagedValue(
        IRBuilder& builder,
        IRType* managedType,
        IRInst* nativeValue);

    IRInst* marshalNativeArgToManagedArg(
        IRBuilder& builder,
        const List<IRInst*>& args,
        Index& consumeIndex,
        IRType* expectedManagedType);

    IRFunc* generateDLLExportWrapperFunc(IRBuilder& builder, IRFunc* originalFunc);

private:
    /// Returns whether the parameters of `func` from `firstCheckedParamIndex` on, and its result,
    /// can cross a native boundary, and diagnoses each one that cannot.
    bool areParamsAndResultValidForNativeCall(IRFunc* func, UInt firstCheckedParamIndex);
};

/// Remove from every struct of `module` the decoration that names the witness table of its
/// `__INativeMarshal` conformance. A target runs the pass once nothing marshals a native call
/// any more, so that a witness table that only the decoration refers to is removed as dead code.
void removeNativeMarshalDecorations(IRModule* module);
} // namespace Slang
