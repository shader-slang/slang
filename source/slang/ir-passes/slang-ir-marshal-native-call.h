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

/// Marshals native calls for the signatures that `signatureDecl` declares: the one of a
/// function, or those of the methods of a `[COM]` interface.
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
    /// `AddRef`/`Release`. A `String` is additionally accepted as a by-value input parameter,
    /// because the call only borrows its bytes (an import passes `const char*`) or copies them (an
    /// export builds a new `String`). So is a type that conforms to `__INativeMarshal`, which
    /// crosses as its `NativeType`. A `String` or such a type in any other position, and any
    /// class, resource, ordinary interface, or aggregate containing one, is rejected.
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
    /// Returns whether the parameters of `func` from `firstCheckedParamIndex` on, and its result,
    /// can cross a native boundary, and diagnoses each one that cannot.
    bool areParamsAndResultValidForNativeCall(IRFunc* func, UInt firstCheckedParamIndex);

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
