// slang-ir-marshal-native-call.h
#include "slang-ir-marshal-native-call.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

IRType* NativeCallMarshallingContext::getNativeType(IRBuilder& builder, IRType* type)
{
    switch (type->getOp())
    {
    case kIROp_StringType:
        return builder.getNativeStringType();
    case kIROp_ArrayType:
    case kIROp_UnsizedArrayType:
        {
            // The native type of an array is an array of the same kind that holds the native
            // type of the elements.
            auto arrayType = cast<IRArrayTypeBase>(type);
            return builder.getArrayTypeBase(
                arrayType->getOp(),
                getNativeType(builder, arrayType->getElementType()),
                arrayType->getElementCount(),
                arrayType->getArrayStride());
        }
    case kIROp_RefParamType:
        // A `ref` parameter is the address of the argument itself, which a copy cannot stand
        // for, so a pointer type describes it fully.
        return builder.getPtrType(getNativeType(builder, (IRType*)type->getOperand(0)));
    case kIROp_OutParamType:
    case kIROp_BorrowInOutParamType:
    case kIROp_BorrowInParamType:
        {
            // An `out`, `inout` or `__borrow` parameter keeps its direction in a native
            // signature. The direction says that native code uses the memory of the argument,
            // so a back end that follows the C calling convention checks that this memory
            // holds what C expects (see slang-ir-lower-native-calling-convention.h). The
            // direction of an `out` parameter also says that the callee gets memory without a
            // value in it, which decides who releases a reference there (see
            // slang-ir-explicit-ownership.h).
            auto paramPtrType = cast<IRPtrTypeBase>(type);
            return builder.getPtrTypeWithAddressSpace(
                getNativeType(builder, paramPtrType->getValueType()),
                paramPtrType);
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

bool NativeCallMarshallingContext::areParamsAndResultValidForNativeCall(
    IRFunc* func,
    UInt firstCheckedParamIndex)
{
    bool isSupported = true;
    auto funcType = func->getDataType();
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
        else if (
            !isValueTypeValidForNativeCall(paramType) && paramType->getOp() != kIROp_StringType)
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

IRFuncType* NativeCallMarshallingContext::getNativeFuncPtrType(
    IRBuilder& builder,
    IRFuncType* declaredFuncType)
{
    auto nativeFuncType = getNativeFuncType(builder, declaredFuncType);
    List<IRType*> paramTypes;
    for (UInt i = 0; i < nativeFuncType->getParamCount(); ++i)
        paramTypes.add(nativeFuncType->getParamType(i));
    return builder.getFuncType(
        paramTypes.getCount(),
        paramTypes.getBuffer(),
        nativeFuncType->getResultType(),
        builder.getAttr(kIROp_NativeFuncAttr));
}

void NativeCallMarshallingContext::marshalManagedValueToNativeValue(
    IRBuilder& builder,
    IRType* originalParamType,
    IRInst* originalArg,
    List<IRInst*>& args)
{
    switch (originalParamType->getOp())
    {
    case kIROp_StringType:
        {
            auto nativeStr = builder.emitGetNativeString(originalArg);
            args.add(nativeStr);
        }
        break;
    default:
        args.add(originalArg);
        break;
    }
}

IRInst* NativeCallMarshallingContext::marshalNativeValueToManagedValue(
    IRBuilder& builder,
    IRType* managedType,
    IRInst* nativeVal)
{
    switch (managedType->getOp())
    {
    case kIROp_StringType:
        // Native code passes a `String` as a `NativeString`, and the managed side gets a string
        // of its own with the same bytes. A value that is declared as `NativeString` stays the
        // pointer that it is.
        SLANG_ASSERT(nativeVal->getDataType()->getOp() == kIROp_NativeStringType);
        return builder.emitMakeString(nativeVal);
    default:
        return nativeVal;
    }
}

void NativeCallMarshallingContext::marshalManagedValueToNativeResultValue(
    IRInst* originalArg,
    List<IRInst*>& args)
{
    switch (originalArg->getDataType()->getOp())
    {
    case kIROp_BorrowInOutParamType:
    case kIROp_RefParamType:
    case kIROp_BorrowInParamType:
        SLANG_UNREACHABLE("out and ref types should be handled before reaching here.");
        break;
    case kIROp_StringType:
    case kIROp_ClassRefType:
        SLANG_UNREACHABLE(
            "isFunctionSignatureValidForNativeCall and isComMethodSignatureValidForNativeCall "
            "reject managed native results.");
        break;
    default:
        args.add(originalArg);
        break;
    }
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
    // The wrapper is what native code sees of `originalFunc`, so a later pass that cannot give
    // the wrapper its native signature reports the error at `originalFunc`.
    newFunc->sourceLoc = originalFunc->sourceLoc;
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
    for (Int i = 0; i < argCount; i++)
    {
        auto paramType = originalFuncType->getParamType(i);
        marshalManagedValueToNativeValue(builder, paramType, originalArgs[i], args);
    }
    // `lowerErrorHandling` runs during lower-to-IR, so a `throws` function reaches this pass
    // returning its lowered result struct rather than an `IRResultType`.
    SLANG_ASSERT(!as<IRResultType>(originalFuncType->getResultType()));

    // Insert call.
    IRInst* call = builder.emitCallInst(nativeFuncType->getResultType(), nativeFunc, args);

    if (pinsStringArguments)
    {
        // Consider `logger.write(makeMessage())`, where `write` is a method of a `[COM]`
        // interface that takes a `String`. The native method gets a pointer into the bytes of
        // the string, and the conversion to that pointer is the last use of the string, so the
        // ownership pass would release the string before the call. A caller keeps its arguments
        // alive until the call has returned, so we mark each `String` argument as in use until
        // here.
        for (Int i = 0; i < argCount; i++)
        {
            if (originalFuncType->getParamType(i)->getOp() == kIROp_StringType)
                builder.emitKeepPinnedUntilHere(originalArgs[i]);
        }
    }

    // TODO: marshal output/ref args back to original args.

    return marshalNativeValueToManagedValue(builder, originalFuncType->getResultType(), call);
}

} // namespace Slang
