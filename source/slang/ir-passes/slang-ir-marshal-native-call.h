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

/// The direction of a call that crosses a native boundary.
enum class NativeCallDirection
{
    /// Slang code calls native code: a `[DllImport]` function, or a method of a `[COM]`
    /// interface.
    SlangToNative,

    /// Native code calls Slang code: a `[DllExport]` function, or a method of a `[COM]`
    /// interface that a Slang class implements.
    NativeToSlang,
};

/// Decides which types the signature of a call across a native boundary can use, and converts
/// the arguments and the result of such a call. The passes for `[DllImport]`, `[DllExport]` and
/// `[COM]` interfaces share it, so that a type crosses every native boundary in one form.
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
    /// `AddRef`/`Release`.
    ///
    /// A `String`, and a struct that conforms to `__INativeMarshal`, is additionally accepted
    /// where the call converts it, and crosses as a `NativeString` or as the `NativeType` of the
    /// struct. A by-value input parameter is converted in both directions of `direction`: an
    /// import borrows the bytes of a `String` as a `const char*`, and an export builds a new
    /// `String` of them. A result and a by-reference parameter are converted only in a call of
    /// native code, which copies what native code gives back while that is still valid. Native
    /// code that calls Slang code would get a native value that can point into a managed value
    /// that is released when the Slang function returns, so those positions are rejected there.
    /// A `ref` parameter of such a type is rejected in both directions, because a conversion
    /// gives native code a copy and not the variable of the caller.
    /// Any other `String` or such struct, and any class, resource, ordinary interface, or
    /// aggregate containing one, is rejected.
    bool isFunctionSignatureValidForNativeCall(IRFunc* func, NativeCallDirection direction);

    /// Returns whether `implFunc`, which implements a `[COM]` interface method, can be called
    /// from native code through the interface, and diagnoses each parameter or result that cannot
    /// cross that boundary. The rules are those of `isFunctionSignatureValidForNativeCall` for
    /// native code that calls Slang code, because native code calling the method faces the same
    /// ownership questions as one calling a `[DllExport]` function. The receiver, which
    /// `implFunc` takes as its first parameter, is not checked, because native code passes it as
    /// the interface pointer.
    bool isComMethodSignatureValidForNativeCall(IRFunc* implFunc);

    /// Diagnoses at `call` each `ref` parameter of `calleeType` whose value a call converts.
    /// `calleeType` is the type of the `[COM]` interface method that `call` calls, and `callee`
    /// names the method in the diagnostic.
    void diagnoseRefParamsOfConvertedType(IRFuncType* calleeType, IRInst* callee, IRCall* call);

    // Insert a call at builder's current position into a native func with original arguments.
    // `originalArgs` will be marshalled to native args before the actual call.
    // returns the managed result value of the call.
    // Note: additional insts are inserted after the call inst to marshal the native result and
    // the native values of by-reference arguments back to managed values.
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
    /// A by-reference argument of a native call whose value the call converts, such as the
    /// argument of an `out String` parameter. Native code gets the address of `nativeVar` in
    /// place of `managedAddress`.
    struct ConvertedReferenceArg
    {
        /// The address that the caller passes, and the type of the value there.
        IRInst* managedAddress = nullptr;
        IRType* managedType = nullptr;

        /// The variable that holds the native value while the native function runs.
        IRInst* nativeVar = nullptr;

        /// The value at `managedAddress` before the call, or null for an `out` parameter, whose
        /// memory has no value then.
        IRInst* managedValueBeforeCall = nullptr;

        /// Whether native code can write the value. A `__constref` parameter is only read.
        bool isWritable = false;

        /// The value that the call stores to `managedAddress` when the native function has
        /// returned, or null for a parameter that is not writable.
        IRInst* managedValueAfterCall = nullptr;
    };

    /// Returns whether the parameters of `func` from `firstCheckedParamIndex` on, and its result,
    /// can cross a native boundary in `direction`, and diagnoses each one that cannot.
    bool areParamsAndResultValidForNativeCall(
        IRFunc* func,
        UInt firstCheckedParamIndex,
        NativeCallDirection direction);

    /// Emits the variable that native code gets in place of `originalArg`, the address of a
    /// value that the call converts, and returns what `marshalNativeCall` needs to convert the
    /// value back.
    ConvertedReferenceArg marshalManagedAddressToNativeAddress(
        IRBuilder& builder,
        IRType* originalParamType,
        IRInst* originalArg);
};

/// Remove from every struct of `module` the decoration that names the witness table of its
/// `__INativeMarshal` conformance. A target runs the pass once nothing marshals a native call
/// any more, so that a witness table that only the decoration refers to is removed as dead code.
void removeNativeMarshalDecorations(IRModule* module);
} // namespace Slang
