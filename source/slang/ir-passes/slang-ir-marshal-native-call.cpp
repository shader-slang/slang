// slang-ir-marshal-native-call.cpp
//
// A call crosses a native boundary in a `[DllImport]` function, in a `[DllExport]` function and
// in a method of a `[COM]` interface. `NativeCallMarshallingContext` gives the passes for the
// three one answer to the two questions that such a call raises.
//
// The first question is which types the signature can use. A plain-old-data type and a `[COM]`
// interface cross as they are. A converted type, which is `String` or a struct that conforms to
// `__INativeMarshal`, crosses as its native type in the positions where a call can convert it,
// and those depend on the direction of the call (`NativeCallDirection`).
//
// The second question is what the call does. For Slang code that calls native code,
// `marshalNativeCall` emits, in this order:
//
// 1. the native value of each argument, where a by-reference parameter of a converted type gets
//    the address of a variable that holds the native value;
// 2. the call of the native function;
// 3. the conversion of the result and of each such variable that native code can have written;
// 4. the markers that keep the converted arguments alive, which follow step 3 because what
//    native code gives back can point into the memory of an argument;
// 5. the stores of the values of step 3 to the by-reference arguments.
//
// For native code that calls Slang code, `generateDLLExportWrapperFunc` converts the parameters
// that native code passes by value, and the result crosses as it is.
#include "slang-ir-marshal-native-call.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

/// Returns the witness table of the `__INativeMarshal` conformance of `type`, or null if `type`
/// does not conform. Lowering records the table on the struct that declares the conformance.
static IRWitnessTable* findNativeMarshalWitness(IRType* type)
{
    auto decoration = type->findDecoration<IRNativeMarshalWitnessDecoration>();
    if (!decoration)
        return nullptr;
    return cast<IRWitnessTable>(decoration->getWitnessTable());
}

/// Returns what `witness`, a witness table of `__INativeMarshal`, gives for the requirement
/// `kind`. The requirements of the interface are found by their role, not by their position.
static IRInst* getNativeMarshalRequirement(IRWitnessTable* witness, BuiltinRequirementKind kind)
{
    IRBuilder builder(witness->getModule());
    builder.setInsertInto(witness->getModule());
    auto satisfyingValue =
        findWitnessTableEntry(witness, builder.getBuiltinRequirementKey(IRIntegerValue(kind)));
    SLANG_RELEASE_ASSERT(satisfyingValue);
    return satisfyingValue;
}

/// Returns the type that native code sees for a value of `type` that crosses a native boundary
/// by conversion: `NativeString` for `String`, and `NativeType` for a struct that conforms to
/// `__INativeMarshal`. Returns null for every other type, whose values cross as they are.
static IRType* findConvertedNativeType(IRBuilder& builder, IRType* type)
{
    if (type->getOp() == kIROp_StringType)
        return builder.getNativeStringType();
    if (auto witness = findNativeMarshalWitness(type))
    {
        return (IRType*)getNativeMarshalRequirement(
            witness,
            BuiltinRequirementKind::NativeMarshalNativeType);
    }
    return nullptr;
}

IRType* NativeCallMarshallingContext::getNativeType(IRBuilder& builder, IRType* type)
{
    if (auto convertedNativeType = findConvertedNativeType(builder, type))
        return convertedNativeType;

    switch (type->getOp())
    {
    case kIROp_ArrayType:
    case kIROp_UnsizedArrayType:
        {
            auto arrayType = as<IRArrayType>(type);
            auto elementType = arrayType->getElementType();
            auto nativeElementType = getNativeType(builder, elementType);
            return builder.getArrayTypeBase(
                elementType->getOp(),
                nativeElementType,
                arrayType->getElementCount());
        }
    case kIROp_BorrowInOutParamType:
    case kIROp_RefParamType:
    case kIROp_BorrowInParamType:
        return builder.getPtrType(getNativeType(builder, (IRType*)type->getOperand(0)));
    case kIROp_OutParamType:
        {
            // An `out` parameter keeps its direction in a native signature, because the
            // direction says that the callee gets memory without a value in it, which decides
            // who releases a reference there (see slang-ir-explicit-ownership.h). The other
            // directions pass the address of a value, which a pointer type describes fully.
            auto outParamType = cast<IROutParamType>(type);
            return builder.getPtrTypeWithAddressSpace(
                getNativeType(builder, outParamType->getValueType()),
                outParamType);
        }
    default:
        return type;
    }
}

/// Returns whether a value of `type` is plain old data for a native call: its bytes mean the
/// same thing to native code, and copying them neither creates nor ends any ownership.
///
/// For example, `float3`, `NativeString`, `int*`, `Tuple<int, float>`,
/// `struct { int a; float b[4]; }`, and `NativeRef<I>` for a `[COM]` interface `I` qualify, while
/// `String`, a class, a resource, a reference-counted COM pointer, an unsized array, and any
/// struct, tuple, or array containing one of them do not.
///
/// `visitedAggregates` holds every struct and tuple this classification has reached, and a
/// revisit returns `true` without recursing. If the aggregate is still being classified, as
/// `Node` is when `struct Node { int value; Node* next; }` reaches it again through `next`, the
/// revisit adds no new element types. If its classification has finished, it was plain data,
/// because the first non-plain element type ends the whole classification with `false`. Each
/// aggregate is therefore classified once, even when several fields share it, as in
/// `struct Pair { Node* a; Node* b; }`.
static bool isPlainOldDataForNativeCall(IRType* type, HashSet<IRType*>& visitedAggregates)
{
    if (as<IRBasicType>(type))
        return true;
    switch (type->getOp())
    {
    case kIROp_NativeStringType:
        return true;
    case kIROp_NativePtrType:
        // `NativeRef<I>` is a raw `I*` that holds no reference, such as
        // `SlangDesc::slangGlobalSession` in `gfx.slang`. `lowerComInterfaces` also rewrites a
        // `[COM]` interface to it for targets that do not count references, such as
        // `-target cpp`.
        return isComInterfaceType(type);
    case kIROp_VectorType:
    case kIROp_MatrixType:
        return isPlainOldDataForNativeCall((IRType*)type->getOperand(0), visitedAggregates);
    case kIROp_PtrType:
        {
            // A raw pointer is plain data only if native code can use what it points to.
            auto valueType = as<IRPtrTypeBase>(type)->getValueType();
            return as<IRVoidType>(valueType) ||
                   isPlainOldDataForNativeCall(valueType, visitedAggregates);
        }
    case kIROp_ArrayType:
        return isPlainOldDataForNativeCall(
            as<IRArrayType>(type)->getElementType(),
            visitedAggregates);
    case kIROp_UnsizedArrayType:
        // An unsized array has no size that native code could agree on. A trailing unsized
        // member could later map to a C flexible array member, but no form is supported yet.
        return false;
    case kIROp_StructType:
        // The native form of a struct that conforms to `__INativeMarshal` is its `NativeType`,
        // so the bytes of the struct mean nothing to native code.
        if (findNativeMarshalWitness(type))
            return false;
        if (!visitedAggregates.add(type))
            return true;
        for (auto field : as<IRStructType>(type)->getFields())
        {
            if (!isPlainOldDataForNativeCall(field->getFieldType(), visitedAggregates))
                return false;
        }
        return true;
    case kIROp_TupleType:
        // The native-call checks run before `lowerTuples`, so a tuple is still a tuple here; its
        // operands are its element types.
        if (!visitedAggregates.add(type))
            return true;
        for (UInt i = 0; i < type->getOperandCount(); ++i)
        {
            if (!isPlainOldDataForNativeCall((IRType*)type->getOperand(i), visitedAggregates))
                return false;
        }
        return true;
    default:
        return false;
    }
}

/// Returns whether a value of `type` is plain old data for a native call.
static bool isPlainOldDataForNativeCall(IRType* type)
{
    HashSet<IRType*> visitedAggregates;
    return isPlainOldDataForNativeCall(type, visitedAggregates);
}

/// Returns whether a parameter or result of `type` can cross a native boundary as a whole
/// value: either it is plain old data, or it is a `[COM]` interface, whose ownership COM
/// reference counting defines. `lowerComInterfaces` has rewritten a `[COM]` interface to
/// `ComPtr<I>` or `NativeRef<I>` by the time a signature is checked.
/// `isComInterfaceType` accepts only interfaces with `IRComInterfaceDecoration`, so an ordinary
/// interface such as `interface IValue { int getValue(); }` is rejected as the managed
/// existential it is.
static bool isValueTypeValidForNativeCall(IRType* type)
{
    return isPlainOldDataForNativeCall(type) || isComInterfaceType(type);
}

/// Returns the type of the value that a parameter of `paramType` refers to if the parameter is
/// passed by reference (`out`, `inout`, `ref` or `__constref`), and null if it is passed by
/// value. A parameter that is declared as a pointer, such as `int*`, is passed by value.
static IRType* getValueTypeOfReferenceParam(IRType* paramType)
{
    auto ptrType = as<IRPtrTypeBase>(paramType);
    if (!ptrType || paramType->getOp() == kIROp_PtrType)
        return nullptr;
    return ptrType->getValueType();
}

/// The name of a `ref` parameter in the diagnostic of a signature.
static const char* const kRefParamPosition = "'ref' parameter";

/// Returns whether `paramType` is the type of a `ref` parameter whose value a call converts.
static bool isRefParamOfConvertedType(IRBuilder& builder, IRType* paramType)
{
    // A `ref` parameter is the address of its argument, so that the function and its caller
    // work on one variable. A call that converts gives native code the address of a variable of
    // the native type, which is a copy. A copy is what `out`, `inout` and `__constref` are
    // defined to be, and it is not what `ref` asks for. Consider:
    //
    //     [DllImport("station")]
    //     void swapNames(__ref String first, __ref String second);
    //
    // In `swapNames(name, name)` native code would get two variables for the one `name`.
    return paramType->getOp() == kIROp_RefParamType &&
           findConvertedNativeType(builder, getValueTypeOfReferenceParam(paramType)) != nullptr;
}

bool NativeCallMarshallingContext::areParamsAndResultValidForNativeCall(
    IRFunc* func,
    UInt firstCheckedParamIndex,
    NativeCallDirection direction)
{
    bool isSupported = true;
    auto funcType = func->getDataType();
    IRBuilder builder(func->getModule());

    // Reports that `type` cannot be used in `position` of the signature.
    auto reject = [&](IRType* type, const char* position)
    {
        diagnosticSink->diagnose(Diagnostics::TypeNotSupportedInNativeSignature{
            .func = func,
            .type = type,
            .position = position,
            .location = func->sourceLoc});
        isSupported = false;
    };

    // Checks a value of `type` in `position` of the signature. Native code sees the native type
    // of a value that the call converts, so that is the type that has to be valid.
    auto check = [&](IRType* type, const char* position, bool isConverted)
    {
        if (isConverted)
        {
            if (auto convertedNativeType = findConvertedNativeType(builder, type))
                type = convertedNativeType;
        }
        if (!isValueTypeValidForNativeCall(type))
            reject(type, position);
    };

    // A call of native code converts what native code gives back while that is still valid.
    // Slang code that native code calls has returned by the time native code reads what it got,
    // and the native value of a `String` points into the string that the function has released.
    const bool convertsOutputs = (direction == NativeCallDirection::SlangToNative);

    for (UInt i = firstCheckedParamIndex; i < funcType->getParamCount(); ++i)
    {
        auto paramType = funcType->getParamType(i);
        if (isRefParamOfConvertedType(builder, paramType))
            reject(getValueTypeOfReferenceParam(paramType), kRefParamPosition);
        else if (auto valueType = getValueTypeOfReferenceParam(paramType))
            check(valueType, "by-reference parameter", convertsOutputs);
        else
            check(paramType, "parameter", true);
    }
    check(funcType->getResultType(), "result", convertsOutputs);
    return isSupported;
}

void NativeCallMarshallingContext::diagnoseRefParamsOfConvertedType(
    IRFuncType* calleeType,
    IRInst* callee,
    IRCall* call)
{
    IRBuilder builder(calleeType->getModule());
    for (UInt i = 0; i < calleeType->getParamCount(); ++i)
    {
        auto paramType = calleeType->getParamType(i);
        if (!isRefParamOfConvertedType(builder, paramType))
            continue;
        diagnosticSink->diagnose(Diagnostics::TypeNotSupportedInNativeSignature{
            .func = callee,
            .type = getValueTypeOfReferenceParam(paramType),
            .position = kRefParamPosition,
            .location = call->sourceLoc});
    }
}

bool NativeCallMarshallingContext::isFunctionSignatureValidForNativeCall(
    IRFunc* func,
    NativeCallDirection direction)
{
    return areParamsAndResultValidForNativeCall(func, 0, direction);
}

bool NativeCallMarshallingContext::isComMethodSignatureValidForNativeCall(IRFunc* implFunc)
{
    // A `[COM]` method's implementation takes its receiver as the first parameter.
    SLANG_ASSERT(implFunc->getParamCount() >= 1);
    return areParamsAndResultValidForNativeCall(implFunc, 1, NativeCallDirection::NativeToSlang);
}

IRFuncType* NativeCallMarshallingContext::getNativeFuncType(
    IRBuilder& builder,
    IRFuncType* declaredFuncType)
{
    List<IRInst*> nativeParamTypes;
    SLANG_ASSERT(declaredFuncType->getOp() == kIROp_FuncType);
    for (UInt i = 0; i < declaredFuncType->getParamCount(); ++i)
    {
        auto paramType = declaredFuncType->getParamType(i);
        nativeParamTypes.add(getNativeType(builder, (IRType*)(paramType)));
    }
    IRType* returnType = declaredFuncType->getResultType();
    if (auto resultType = as<IRResultType>(declaredFuncType->getResultType()))
    {
        auto nativeResultType = getNativeType(builder, resultType->getValueType());
        auto nativeErrorType = getNativeType(builder, resultType->getErrorType());
        nativeParamTypes.add(builder.getPtrType(nativeResultType));
        nativeParamTypes.add(builder.getPtrType(nativeErrorType));
        returnType = builder.getIntType();
    }
    else
    {
        returnType = getNativeType(builder, returnType);
    }
    auto funcType = builder.getFuncType(
        nativeParamTypes.getCount(),
        (IRType**)nativeParamTypes.getBuffer(),
        returnType);

    return funcType;
}

void NativeCallMarshallingContext::marshalManagedValueToNativeValue(
    IRBuilder& builder,
    IRType* originalParamType,
    IRInst* originalArg,
    List<IRInst*>& args)
{
    if (originalParamType->getOp() == kIROp_StringType)
    {
        args.add(builder.emitGetNativeString(originalArg));
    }
    else if (auto witness = findNativeMarshalWitness(originalParamType))
    {
        // The native value may refer to memory that `originalArg` owns, as the pointer of a
        // `NativeString` does, so the caller keeps `originalArg` alive until the native call
        // has returned (see `marshalNativeCall`).
        auto nativeType = (IRType*)getNativeMarshalRequirement(
            witness,
            BuiltinRequirementKind::NativeMarshalNativeType);
        auto getNativeValue = getNativeMarshalRequirement(
            witness,
            BuiltinRequirementKind::NativeMarshalGetNativeValue);
        args.add(builder.emitCallInst(nativeType, getNativeValue, 1, &originalArg));
    }
    else
    {
        args.add(originalArg);
    }
}

IRInst* NativeCallMarshallingContext::marshalNativeValueToManagedValue(
    IRBuilder& builder,
    IRType* managedType,
    IRInst* nativeVal)
{
    if (managedType->getOp() == kIROp_StringType)
    {
        // Native code passes a `String` as a `NativeString`, and the managed side gets a string
        // of its own with the same bytes. A value that is declared as `NativeString` stays the
        // pointer that it is.
        SLANG_ASSERT(nativeVal->getDataType()->getOp() == kIROp_NativeStringType);
        return builder.emitMakeString(nativeVal);
    }
    if (auto witness = findNativeMarshalWitness(managedType))
    {
        // `fromNativeValue` of the conformance returns a value that owns what it needs, because
        // native code may free what `nativeVal` refers to once the call has returned.
        auto fromNativeValue = getNativeMarshalRequirement(
            witness,
            BuiltinRequirementKind::NativeMarshalFromNativeValue);
        return builder.emitCallInst(managedType, fromNativeValue, 1, &nativeVal);
    }
    return nativeVal;
}

void NativeCallMarshallingContext::marshalManagedValueToNativeResultValue(
    IRInst* originalArg,
    List<IRInst*>& args)
{
    // `isFunctionSignatureValidForNativeCall` and `isComMethodSignatureValidForNativeCall` accept
    // a result of Slang code that native code calls only if native code can use it as it is, so
    // no such result needs a conversion: a `String`, a class and a struct that conforms to
    // `__INativeMarshal` never get here.
    SLANG_RELEASE_ASSERT(isValueTypeValidForNativeCall(originalArg->getDataType()));
    args.add(originalArg);
}

IRInst* NativeCallMarshallingContext::marshalNativeArgToManagedArg(
    IRBuilder& builder,
    const List<IRInst*>& args,
    Index& consumeIndex,
    IRType* expectedManagedType)
{
    // For now, all managed values maps to one native value, so we just call
    // `marshalNativeValueToManagedValue`. This function can be extended in the future to support
    // things like `List` that maps to more than one native args.
    auto managedVal =
        marshalNativeValueToManagedValue(builder, expectedManagedType, args[consumeIndex]);
    consumeIndex++;
    return managedVal;
}

IRFunc* NativeCallMarshallingContext::generateDLLExportWrapperFunc(
    IRBuilder& builder,
    IRFunc* originalFunc)
{
    builder.setInsertBefore(originalFunc);
    auto funcType = getNativeFuncType(builder, originalFunc->getDataType());
    auto newFunc = builder.createFunc();
    newFunc->setFullType(funcType);
    builder.setInsertInto(newFunc);
    builder.emitBlock();
    List<IRInst*> params;
    for (UInt i = 0; i < funcType->getParamCount(); i++)
    {
        auto paramType = funcType->getParamType(i);
        params.add(builder.emitParam(paramType));
    }
    List<IRInst*> args;
    Index nativeParamConsumeIndex = 0;
    for (UInt i = 0; i < originalFunc->getParamCount(); i++)
    {
        auto managedParamType = originalFunc->getParamType(i);
        auto managedArg = marshalNativeArgToManagedArg(
            builder,
            params,
            nativeParamConsumeIndex,
            managedParamType);
        args.add(managedArg);
    }
    auto originalReturnType = originalFunc->getResultType();
    auto callInst = builder.emitCallInst(originalReturnType, originalFunc, args);
    if (const auto resultType = as<IRResultType>(originalReturnType); resultType)
    {
        auto isResultError = builder.emitIsResultError(callInst);
        IRBlock* trueBlock = nullptr;
        IRBlock* falseBlock = nullptr;
        IRBlock* afterBlock = nullptr;

        builder.emitIfElseWithBlocks(isResultError, trueBlock, falseBlock, afterBlock);

        builder.setInsertInto(falseBlock);
        auto resultVal = builder.emitGetResultValue(callInst);
        List<IRInst*> nativeVals;
        marshalManagedValueToNativeResultValue(resultVal, nativeVals);
        for (Index i = 0; i < nativeVals.getCount(); i++)
        {
            SLANG_RELEASE_ASSERT(nativeParamConsumeIndex < params.getCount());
            builder.emitStore(params[nativeParamConsumeIndex], nativeVals[i]);
            nativeParamConsumeIndex++;
        }
        // S_OK
        builder.emitReturn(builder.getIntValue(builder.getIntType(), 0));

        builder.setInsertInto(trueBlock);
        nativeVals.clear();
        auto errorVal = builder.emitGetResultError(callInst);
        marshalManagedValueToNativeResultValue(errorVal, nativeVals);
        for (Index i = 0; i < nativeVals.getCount(); i++)
        {
            SLANG_RELEASE_ASSERT(nativeParamConsumeIndex < params.getCount());
            builder.emitStore(params[nativeParamConsumeIndex], nativeVals[i]);
            nativeParamConsumeIndex++;
        }
        // E_FAIL
        builder.emitReturn(builder.getIntValue(builder.getIntType(), 0x80004005));

        builder.setInsertInto(afterBlock);
        builder.emitUnreachable();
    }
    else
    {
        List<IRInst*> nativeVals;
        marshalManagedValueToNativeResultValue(callInst, nativeVals);
        for (Index i = 1; i < nativeVals.getCount(); i++)
        {
            SLANG_RELEASE_ASSERT(nativeParamConsumeIndex < params.getCount());
            builder.emitStore(params[nativeParamConsumeIndex], nativeVals[i]);
            nativeParamConsumeIndex++;
        }
        builder.emitReturn(nativeVals[0]);
    }
    return newFunc;
}

NativeCallMarshallingContext::ConvertedReferenceArg NativeCallMarshallingContext::
    marshalManagedAddressToNativeAddress(
        IRBuilder& builder,
        IRType* originalParamType,
        IRInst* originalArg)
{
    ConvertedReferenceArg convertedArg;
    convertedArg.managedAddress = originalArg;
    convertedArg.managedType = getValueTypeOfReferenceParam(originalParamType);
    convertedArg.isWritable =
        cast<IRPtrTypeBase>(originalParamType)->getAccessQualifier() != AccessQualifier::Read;

    auto nativeType = findConvertedNativeType(builder, convertedArg.managedType);
    SLANG_RELEASE_ASSERT(nativeType);
    convertedArg.nativeVar = builder.emitVar(nativeType);

    if (originalParamType->getOp() == kIROp_OutParamType)
    {
        // The memory of an `out` parameter has no value for native code to read. A native
        // function can return without writing the parameter, as one that fails does, so the
        // variable starts with the default value of the native type, which is then the value
        // that is converted back.
        builder.emitStore(convertedArg.nativeVar, builder.emitDefaultConstruct(nativeType));
    }
    else
    {
        convertedArg.managedValueBeforeCall = builder.emitLoad(originalArg);
        List<IRInst*> nativeValues;
        marshalManagedValueToNativeValue(
            builder,
            convertedArg.managedType,
            convertedArg.managedValueBeforeCall,
            nativeValues);
        SLANG_ASSERT(nativeValues.getCount() == 1);
        builder.emitStore(convertedArg.nativeVar, nativeValues[0]);
    }
    return convertedArg;
}

IRInst* NativeCallMarshallingContext::marshalNativeCall(
    IRBuilder& builder,
    IRFuncType* originalFuncType,
    IRFuncType* nativeFuncType,
    IRInst* nativeFunc,
    Int argCount,
    IRInst* const* originalArgs)
{
    // Marshal parameters to arguments into native func.
    //
    // A by-reference parameter whose value is converted cannot pass the address of the managed
    // value, which means nothing to native code. Consider:
    //
    //     [DllImport("station")]
    //     void readName(inout String name);
    //
    // The native function takes a `const char**`. The call puts the `NativeString` of `name`
    // into a variable, passes the address of the variable, and stores the `String` that it
    // makes of the variable's value to `name` when the native function has returned.
    List<IRInst*> args;
    List<ConvertedReferenceArg> convertedReferenceArgs;
    for (Int i = 0; i < argCount; i++)
    {
        auto paramType = originalFuncType->getParamType(i);
        if (auto valueType = getValueTypeOfReferenceParam(paramType);
            valueType && findConvertedNativeType(builder, valueType))
        {
            auto convertedArg =
                marshalManagedAddressToNativeAddress(builder, paramType, originalArgs[i]);
            args.add(convertedArg.nativeVar);
            convertedReferenceArgs.add(convertedArg);
            continue;
        }
        marshalManagedValueToNativeValue(builder, paramType, originalArgs[i], args);
    }
    // `lowerErrorHandling` runs during lower-to-IR, so a `throws` function reaches this pass
    // returning its lowered result struct rather than an `IRResultType`.
    SLANG_ASSERT(!as<IRResultType>(originalFuncType->getResultType()));

    // Insert call.
    IRInst* call = builder.emitCallInst(nativeFuncType->getResultType(), nativeFunc, args);

    // Convert what native code gave back.
    auto result =
        marshalNativeValueToManagedValue(builder, originalFuncType->getResultType(), call);
    for (auto& convertedArg : convertedReferenceArgs)
    {
        if (!convertedArg.isWritable)
            continue;
        convertedArg.managedValueAfterCall = marshalNativeValueToManagedValue(
            builder,
            convertedArg.managedType,
            builder.emitLoad(convertedArg.nativeVar));
    }

    if (pinsConvertedArguments)
    {
        // Consider `logger.write(makeMessage())`, where `write` is a method of a `[COM]`
        // interface that takes a `String`. The native method gets a pointer into the bytes of
        // the string, and the conversion to that pointer is the last use of the string, so the
        // ownership pass would release the string before the call. A caller keeps its arguments
        // alive until the call has returned, so we mark each argument that was converted, whose
        // native value can point into the argument's memory, as in use until here.
        //
        // What native code gives back can point into the same memory, as the result of a
        // function that returns its parameter does, so the markers follow the conversions above,
        // which copy what they need.
        for (Int i = 0; i < argCount; i++)
        {
            if (findConvertedNativeType(builder, originalFuncType->getParamType(i)))
                builder.emitKeepPinnedUntilHere(originalArgs[i]);
        }
        for (auto& convertedArg : convertedReferenceArgs)
        {
            if (convertedArg.managedValueBeforeCall)
                builder.emitKeepPinnedUntilHere(convertedArg.managedValueBeforeCall);
        }
    }

    for (auto& convertedArg : convertedReferenceArgs)
    {
        if (convertedArg.managedValueAfterCall)
            builder.emitStore(convertedArg.managedAddress, convertedArg.managedValueAfterCall);
    }
    return result;
}

void removeNativeMarshalDecorations(IRModule* module)
{
    // Semantic checking accepts the conformance only in the declaration of a struct that is
    // not generic, so every decorated struct is a child of the module.
    for (auto inst : module->getGlobalInsts())
    {
        if (auto decoration = inst->findDecoration<IRNativeMarshalWitnessDecoration>())
            decoration->removeAndDeallocate();
    }
}

} // namespace Slang
