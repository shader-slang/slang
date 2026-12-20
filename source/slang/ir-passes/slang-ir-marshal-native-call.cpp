// slang-ir-marshal-native-call.h
#include "slang-ir-marshal-native-call.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

IRWitnessTable* NativeCallMarshallingContext::findNativeMarshalWitnessTable(IRType* type)
{
    // Each pass that makes a context names what declares the signature.
    SLANG_RELEASE_ASSERT(signatureDecl);

    // The passes that marshal native calls run on a specialized program, in which the witness
    // of a conformance is its witness table, also for a generic type and for an extension.
    auto witness = findNativeMarshalWitness(signatureDecl, type);
    return witness ? cast<IRWitnessTable>(witness) : nullptr;
}

/// Returns what `witness`, a witness table of `__INativeMarshal`, gives for the requirement
/// `kind`. The requirements of the interface are found by their role, not by their position.
static IRInst* getNativeMarshalRequirement(IRWitnessTable* witness, BuiltinRequirementKind kind)
{
    IRBuilder builder(witness->getModule());
    builder.setInsertInto(witness->getModule());
    auto satisfyingValue =
        findWitnessTableEntry(witness, builder.getBuiltinRequirementKey(IRIntegerValue(kind)));

    // A conformance that the checker accepted satisfies every requirement, and the linker
    // clones the entries of builtin requirements together with their table.
    SLANG_RELEASE_ASSERT(satisfyingValue);
    return satisfyingValue;
}

IRType* NativeCallMarshallingContext::findConvertedNativeType(IRBuilder& builder, IRType* type)
{
    if (type->getOp() == kIROp_StringType)
        return builder.getNativeStringType();
    if (auto witness = findNativeMarshalWitnessTable(type))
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

    // A value of a converted type crosses as a parameter that is passed by value, or as the
    // result of a call of a method of a `[COM]` interface. A type that holds a converted type,
    // such as an array of `Celsius`, is no valid type of a signature (see
    // `isPlainOldDataForNativeCall`), so every other type is its own native type.
    switch (type->getOp())
    {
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
/// `String`, a class, a resource, a reference-counted COM pointer, an unsized array, a type that
/// the signature converts, and any struct, tuple, or array containing one of them do not.
///
/// `visitedAggregates` holds every struct and tuple this classification has reached, and a
/// revisit returns `true` without recursing. If the aggregate is still being classified, as
/// `Node` is when `struct Node { int value; Node* next; }` reaches it again through `next`, the
/// revisit adds no new element types. If its classification has finished, it was plain data,
/// because the first non-plain element type ends the whole classification with `false`. Each
/// aggregate is therefore classified once, even when several fields share it, as in
/// `struct Pair { Node* a; Node* b; }`.
bool NativeCallMarshallingContext::isPlainOldDataForNativeCall(
    IRType* type,
    HashSet<IRType*>& visitedAggregates)
{
    // A type that the signature converts has a native form that is not its bytes, also when
    // its bytes are plain data, as those of `struct Celsius : __INativeMarshal { float degrees; }`
    // are. The signature names the conformance of every such type that a parameter or the
    // result holds, so a `Celsius` in a field or in an array element is found here as well.
    if (findNativeMarshalWitnessTable(type))
        return false;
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

bool NativeCallMarshallingContext::isValueTypeValidForNativeCall(IRType* type)
{
    // `lowerComInterfaces` has rewritten a `[COM]` interface to `ComPtr<I>` or `NativeRef<I>`
    // by the time a signature is checked. `isComInterfaceType` accepts only interfaces with
    // `IRComInterfaceDecoration`, so an ordinary interface such as
    // `interface IValue { int getValue(); }` is rejected as the managed existential it is.
    HashSet<IRType*> visitedAggregates;
    return isPlainOldDataForNativeCall(type, visitedAggregates) || isComInterfaceType(type);
}

bool NativeCallMarshallingContext::areParamsAndResultValidForNativeCall(
    IRFunc* func,
    UInt firstCheckedParamIndex)
{
    bool isSupported = true;
    auto funcType = func->getDataType();
    IRBuilder builder(func->getModule());
    auto diagnose = [&](IRType* type, const char* position)
    {
        diagnosticSink->diagnose(Diagnostics::TypeNotSupportedInNativeSignature{
            .func = func,
            .type = type,
            .position = position,
            .location = func->sourceLoc});
        isSupported = false;
    };

    for (UInt i = firstCheckedParamIndex; i < funcType->getParamCount(); ++i)
    {
        auto paramType = funcType->getParamType(i);
        if (auto ptrType = as<IRPtrTypeBase>(paramType);
            ptrType && paramType->getOp() != kIROp_PtrType)
        {
            // `out`, `inout`, `ref`, and `__constref` pass the address of the caller's storage,
            // so native code reads and writes the pointee directly.
            auto valueType = ptrType->getValueType();
            if (!isValueTypeValidForNativeCall(valueType))
                diagnose(valueType, "by-reference parameter");
        }
        else if (auto convertedNativeType = findConvertedNativeType(builder, paramType))
        {
            // The call borrows or copies an input parameter that is passed by value, so such a
            // parameter may have a type that is converted. Native code sees its native type,
            // which is the type that has to be valid.
            if (!isValueTypeValidForNativeCall(convertedNativeType))
                diagnose(convertedNativeType, "native type of a parameter");
        }
        else if (!isValueTypeValidForNativeCall(paramType))
        {
            diagnose(paramType, "parameter");
        }
    }

    auto resultType = funcType->getResultType();
    if (!isValueTypeValidForNativeCall(resultType))
        diagnose(resultType, "result");
    return isSupported;
}

bool NativeCallMarshallingContext::isFunctionSignatureValidForNativeCall(IRFunc* func)
{
    return areParamsAndResultValidForNativeCall(func, 0);
}

bool NativeCallMarshallingContext::isComMethodSignatureValidForNativeCall(IRFunc* implFunc)
{
    // A `[COM]` method's implementation takes its receiver as the first parameter.
    SLANG_ASSERT(implFunc->getParamCount() >= 1);
    return areParamsAndResultValidForNativeCall(implFunc, 1);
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

IRInst* NativeCallMarshallingContext::marshalManagedValueToNativeValue(
    IRBuilder& builder,
    IRType* originalParamType,
    IRInst* originalArg,
    List<IRInst*>& args)
{
    if (originalParamType->getOp() == kIROp_StringType)
    {
        // The pointer points into the bytes of the string, which is its own owner.
        args.add(builder.emitGetNativeString(originalArg));
        return originalArg;
    }
    if (auto witness = findNativeMarshalWitnessTable(originalParamType))
    {
        // The conformance converts in two steps: `getNativeOwner` returns a value that holds
        // all the memory that the native value points to, and `getNativeValue` returns the
        // native value of that owner. The owner can hold memory that `originalArg` does not
        // have, such as the array of pointers that a list of strings crosses as, so the owner
        // is what the caller keeps alive (see `marshalNativeCall`).
        auto getRequirement = [&](BuiltinRequirementKind kind)
        { return getNativeMarshalRequirement(witness, kind); };
        IRInst* nativeOwner = builder.emitCallInst(
            (IRType*)getRequirement(BuiltinRequirementKind::NativeMarshalNativeOwner),
            getRequirement(BuiltinRequirementKind::NativeMarshalGetNativeOwner),
            1,
            &originalArg);
        args.add(builder.emitCallInst(
            (IRType*)getRequirement(BuiltinRequirementKind::NativeMarshalNativeType),
            getRequirement(BuiltinRequirementKind::NativeMarshalGetNativeValue),
            1,
            &nativeOwner));
        return nativeOwner;
    }
    args.add(originalArg);
    return nullptr;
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
    if (auto witness = findNativeMarshalWitnessTable(managedType))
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
    // a result only if native code can use it as it is, so no result needs a conversion: a
    // `String`, a class and a type that conforms to `__INativeMarshal` never get here.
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

IRInst* NativeCallMarshallingContext::marshalNativeCall(
    IRBuilder& builder,
    IRFuncType* originalFuncType,
    IRFuncType* nativeFuncType,
    IRInst* nativeFunc,
    Int argCount,
    IRInst* const* originalArgs)
{
    // Marshal parameters to arguments into native func.
    List<IRInst*> args;
    List<IRInst*> nativeOwners;
    for (Int i = 0; i < argCount; i++)
    {
        auto paramType = originalFuncType->getParamType(i);
        if (auto nativeOwner =
                marshalManagedValueToNativeValue(builder, paramType, originalArgs[i], args))
            nativeOwners.add(nativeOwner);
    }
    // `lowerErrorHandling` runs during lower-to-IR, so a `throws` function reaches this pass
    // returning its lowered result struct rather than an `IRResultType`.
    SLANG_ASSERT(!as<IRResultType>(originalFuncType->getResultType()));

    // Insert call.
    IRInst* call = builder.emitCallInst(nativeFuncType->getResultType(), nativeFunc, args);

    // Convert what native code gave back.
    auto result =
        marshalNativeValueToManagedValue(builder, originalFuncType->getResultType(), call);

    if (pinsConvertedArguments)
    {
        // Consider `logger.write(makeMessage())`, where `write` is a method of a `[COM]`
        // interface that takes a `String`. The native method gets a pointer into the bytes of
        // the string, and the conversion to that pointer is the last use of the string, so the
        // ownership pass would release the string before the call. A native value can point
        // into the memory of its owner, so we mark the owner of each argument that was
        // converted as in use until here.
        //
        // What native code gives back can point into the same memory, as the result of a
        // function that returns its parameter does, so the markers follow the conversion above,
        // which copies what it needs.
        for (auto nativeOwner : nativeOwners)
            builder.emitKeepPinnedUntilHere(nativeOwner);
    }

    // TODO: marshal output/ref args back to original args.

    return result;
}

/// Remove the `NativeMarshalWitnessDecoration`s of `inst`, and of what `inst` declares if it is
/// a generic.
static void removeNativeMarshalDecorationsOf(IRInst* inst)
{
    while (auto decoration = inst->findDecoration<IRNativeMarshalWitnessDecoration>())
        decoration->removeAndDeallocate();

    // A target that marshals no native call runs the pass before specialization. Consider
    // `struct Scaled<T> { [DllExport] static int idOf(Label label, T factor); }`: the function
    // `idOf` is then still a child of the generic that the parameter `T` makes, and each
    // specialization of that generic would copy its decoration.
    if (auto generic = as<IRGeneric>(inst))
    {
        for (auto child : generic->getFirstBlock()->getChildren())
            removeNativeMarshalDecorationsOf(child);
    }
}

void removeNativeMarshalDecorations(IRModule* module)
{
    for (auto inst : module->getGlobalInsts())
        removeNativeMarshalDecorationsOf(inst);
}

/// Report each parameter and the result of `funcType` that is an `Optional` of a type whose
/// conversion `signatureDecl` names. `funcType` is the signature of `func`.
static void checkOptionalsOfConvertedTypes(
    IRInst* signatureDecl,
    IRInst* func,
    IRFuncType* funcType,
    DiagnosticSink* sink)
{
    auto check = [&](IRType* type, const char* position)
    {
        auto optionalType = as<IROptionalType>(type);
        if (!optionalType)
            return;
        if (!findNativeMarshalWitness(signatureDecl, optionalType->getValueType()))
            return;
        sink->diagnose(Diagnostics::TypeNotSupportedInNativeSignature{
            .func = func,
            .type = type,
            .position = position,
            .location = func->sourceLoc});
    };

    for (UInt i = 0; i < funcType->getParamCount(); ++i)
    {
        // `out`, `inout`, `ref`, and `__constref` pass the address of a value of the type that
        // the parameter declares.
        auto paramType = funcType->getParamType(i);
        if (auto ptrType = as<IRPtrTypeBase>(paramType);
            ptrType && paramType->getOp() != kIROp_PtrType)
        {
            check(ptrType->getValueType(), "by-reference parameter");
        }
        else
        {
            check(paramType, "parameter");
        }
    }
    check(funcType->getResultType(), "result");
}

void checkOptionalsInNativeSignatures(IRModule* module, DiagnosticSink* sink)
{
    // Consider `[DllImport] void close(Optional<Handle> handle)` for a class `Handle` that
    // conforms to `__INativeMarshal`. The conversion of a `Handle` has no native value for
    // `none`. `lowerOptionalType` makes `Optional<Handle>` the reference type of `Handle`, with
    // a null reference for `none`, so the passes that marshal native calls would convert the
    // parameter as a `Handle` and call `getNativeOwner` on a null reference.
    //
    // What names a conversion is a function with a native signature, or a `[COM]` interface
    // for the signatures of its methods.
    for (auto inst : module->getGlobalInsts())
    {
        if (!inst->findDecoration<IRNativeMarshalWitnessDecoration>())
            continue;
        if (auto func = as<IRFunc>(inst))
        {
            checkOptionalsOfConvertedTypes(func, func, func->getDataType(), sink);
        }
        else if (auto interfaceType = as<IRInterfaceType>(inst))
        {
            for (UInt i = 0; i < interfaceType->getOperandCount(); ++i)
            {
                auto entry = cast<IRInterfaceRequirementEntry>(interfaceType->getOperand(i));
                if (auto funcType = as<IRFuncType>(entry->getRequirementVal()))
                {
                    checkOptionalsOfConvertedTypes(
                        interfaceType,
                        entry->getRequirementKey(),
                        funcType,
                        sink);
                }
            }
        }
    }
}

} // namespace Slang
