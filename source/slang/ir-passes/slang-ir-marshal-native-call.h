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

struct IRWitnessTable;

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

/// Decides which types the signatures that `signatureDecl` declares can use, and converts the
/// arguments and the result of their calls: the signature of a function, or those of the
/// methods of a `[COM]` interface. The passes for `[DllImport]`, `[DllExport]` and `[COM]`
/// interfaces share it, so that a type crosses every native boundary in one form.
class NativeCallMarshallingContext
{
public:
    DiagnosticSink* diagnosticSink = nullptr;

    /// What declares the signature: the function of a `[DllImport]` or `[DllExport]`, or the
    /// `[COM]` interface whose method is called or implemented. It names the `__INativeMarshal`
    /// conformance of each type that the signature converts (`NativeMarshalWitnessDecoration`).
    IRInst* signatureDecl = nullptr;

    /// Whether `marshalNativeCall` marks what each argument that it converts needs alive, such
    /// as a `String`, with `keepPinnedUntilHere` behind the call. A pass sets it when the
    /// target counts references, because only such a target runs the ownership pass, which
    /// reads the markers and removes them.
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
    /// A `String`, and a type that conforms to `__INativeMarshal`, is additionally accepted
    /// where the call converts it, and crosses as a `NativeString` or as the `NativeType` of the
    /// conformance. A by-value input parameter is converted in both directions of `direction`:
    /// an import borrows the bytes of a `String` as a `const char*`, and an export builds a new
    /// `String` of them. A result and a by-reference parameter are converted only in a call of
    /// native code, which copies what native code gives back while that is still valid. Native
    /// code that calls Slang code would get a native value that can point into a managed value
    /// that is released when the Slang function returns, so those positions are rejected there.
    /// A `ref` parameter of such a type is rejected in both directions, because a conversion
    /// gives native code a copy and not the variable of the caller.
    /// Any other `String` or such type, and any class, resource, ordinary interface, or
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

    /// Returns whether a call through a `[COM]` interface can pass the parameters and the result
    /// of `methodType`, the declared type of the method with the requirement key `method`, and
    /// diagnoses each one that it cannot. The rules are those of a call of native code, because
    /// native code can implement the interface.
    bool isComMethodDeclValidForNativeCall(IRInst* method, IRFuncType* methodType);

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

    /// Marshal a managed value to a native value for input into a native function, and return
    /// the value that has to stay alive while native code uses the native value, or null if
    /// the native value is `originalArg` itself.
    IRInst* marshalManagedValueToNativeValue(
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

        /// The owner of the native value that `nativeVar` holds before the call (see
        /// `marshalManagedValueToNativeValue`), or null for an `out` parameter, whose memory has
        /// no value then.
        IRInst* nativeOwner = nullptr;

        /// Whether native code can write the value. A `__constref` parameter is only read.
        bool isWritable = false;

        /// The value that the call stores to `managedAddress` when the native function has
        /// returned, or null for a parameter that is not writable.
        IRInst* managedValueAfterCall = nullptr;
    };

    /// Returns whether the parameters of `funcType` from `firstCheckedParamIndex` on, and its
    /// result, can cross a native boundary in `direction`, and diagnoses each one that cannot.
    /// `func` is what declares the signature; the diagnostics name it and point at it.
    bool areParamsAndResultValidForNativeCall(
        IRInst* func,
        IRFuncType* funcType,
        UInt firstCheckedParamIndex,
        NativeCallDirection direction);

    /// Emits the variable that native code gets in place of `originalArg`, the address of a
    /// value that the call converts, and returns what `marshalNativeCall` needs to convert the
    /// value back.
    ConvertedReferenceArg marshalManagedAddressToNativeAddress(
        IRBuilder& builder,
        IRType* originalParamType,
        IRInst* originalArg);

    /// Returns whether `paramType` is the type of a `ref` parameter whose value a call converts.
    bool isRefParamOfConvertedType(IRBuilder& builder, IRType* paramType);

    /// Returns the witness table of the `__INativeMarshal` conformance of `type`, or null if
    /// the signature converts no value of `type` by such a conformance.
    IRWitnessTable* findNativeMarshalWitnessTable(IRType* type);

    /// Returns the type that native code sees for a value of `type` that crosses by a
    /// conversion: `NativeString` for `String`, and `NativeType` for a type that conforms to
    /// `__INativeMarshal`. Returns null for every other type, whose values cross as they are.
    IRType* findConvertedNativeType(IRBuilder& builder, IRType* type);

    /// Returns whether a value of `type` is plain old data for a native call; see the
    /// definition for what qualifies and for `visitedAggregates`.
    bool isPlainOldDataForNativeCall(IRType* type, HashSet<IRType*>& visitedAggregates);

    /// Returns whether a value of `type` crosses a native boundary as it is, which makes it
    /// valid in any position of a signature: it is plain old data, or a `[COM]` interface,
    /// whose ownership COM reference counting defines.
    bool isValueTypeValidForNativeCall(IRType* type);
};

/// Remove from every function and `[COM]` interface of `module` the decorations that name the
/// witness tables of the `__INativeMarshal` conformances in its signature. A target that
/// marshals no native call runs the pass right after linking, so that a witness table that only
/// such a decoration refers to is removed as dead code.
void removeNativeMarshalDecorations(IRModule* module);

/// Report each `Optional` of a type that conforms to `__INativeMarshal` in a signature that
/// native code sees. The pass runs before `lowerOptionalType`, which makes `Optional<C>` of a
/// class `C` the same type as `C`.
void checkOptionalsInNativeSignatures(IRModule* module, DiagnosticSink* sink);
} // namespace Slang
