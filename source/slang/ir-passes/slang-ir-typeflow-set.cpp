#include "slang-ir-typeflow-set.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{

template<typename F>
IRInst* openOptional(IRModule* module, IRInst* arg, F innerFunc)
{
    auto argOptionalType = as<IROptionalType>(arg->getDataType());
    SLANG_ASSERT(argOptionalType);

    // Create a helper function that performs the reinterpretation
    IRBuilder builder(module);

    auto func = builder.createFunc();
    builder.addNameHintDecoration(func, UnownedStringSlice("openOptional"));

    builder.setInsertInto(func);

    // Entry block
    auto entryBlock = builder.emitBlock();
    auto param = builder.emitParam(argOptionalType);

    // Check if the source optional has a value
    auto hasValue = builder.emitOptionalHasValue(param);

    // Create the if-else control flow blocks
    auto trueBlock = builder.emitBlock();
    auto falseBlock = builder.emitBlock();
    auto unreachableBlock = builder.emitBlock();

    // Go back to entry block to emit the branch
    builder.setInsertInto(entryBlock);
    builder.emitIfElse(hasValue, trueBlock, falseBlock, unreachableBlock);

    // True branch: extract, apply F, and wrap
    builder.setInsertInto(trueBlock);
    auto extractedValue = builder.emitGetOptionalValue(param);

    // Call the template function F.
    IRInst* resultInst = innerFunc(&builder, extractedValue);

    auto destOptionalType = builder.getOptionalType(resultInst->getDataType());

    IRType* funcParamTypes[] = {argOptionalType};
    auto funcType = builder.getFuncType(1, funcParamTypes, destOptionalType);
    func->setFullType(funcType);

    auto wrappedValue = builder.emitMakeOptionalValue(destOptionalType, resultInst);
    builder.emitReturn(wrappedValue);

    // False branch: create none and return
    builder.setInsertInto(falseBlock);
    auto noneValue = builder.emitMakeOptionalNone(destOptionalType);
    builder.emitReturn(noneValue);

    // Unreachable block (both branches return, so this is never reached)
    builder.setInsertInto(unreachableBlock);
    builder.emitUnreachable();

    // Replace the ReinterpretOptional instruction with a call to the helper function
    builder.setInsertAfter(arg);
    auto callResult = builder.emitCallInst(destOptionalType, func, 1, &arg);

    return callResult;
}

// Returns `arg`, a `Result`, converted to `destResultType` by upcasting the value or the error
// that it holds.
static IRInst* upcastResult(IRBuilder* builder, IRInst* arg, IRResultType* destResultType)
{
    auto argResultType = cast<IRResultType>(arg->getDataType());

    // A `Result` holds only one of the value and the error, so the conversion branches on which
    // one it is. We put the branch in a helper function, as `openOptional` does, so that the
    // control flow of the caller stays as it is.
    IRBuilder funcBuilder(builder->getModule());

    auto func = funcBuilder.createFunc();
    funcBuilder.addNameHintDecoration(func, UnownedStringSlice("upcastResult"));

    IRType* funcParamTypes[] = {argResultType};
    func->setFullType(funcBuilder.getFuncType(1, funcParamTypes, destResultType));

    funcBuilder.setInsertInto(func);

    auto entryBlock = funcBuilder.emitBlock();
    auto param = funcBuilder.emitParam(argResultType);
    auto isError = funcBuilder.emitIsResultError(param);

    auto errorBlock = funcBuilder.emitBlock();
    auto valueBlock = funcBuilder.emitBlock();
    auto unreachableBlock = funcBuilder.emitBlock();

    funcBuilder.setInsertInto(entryBlock);
    funcBuilder.emitIfElse(isError, errorBlock, valueBlock, unreachableBlock);

    funcBuilder.setInsertInto(errorBlock);
    auto error = funcBuilder.emitGetResultError(param);
    funcBuilder.emitReturn(funcBuilder.emitMakeResultError(
        destResultType,
        upcastSet(&funcBuilder, error, destResultType->getErrorType())));

    // A `Result<void, E>` has no value to read.
    funcBuilder.setInsertInto(valueBlock);
    auto value = as<IRVoidType>(argResultType->getValueType())
                     ? funcBuilder.getVoidValue()
                     : funcBuilder.emitGetResultValue(param);
    funcBuilder.emitReturn(funcBuilder.emitMakeResultValue(
        destResultType,
        upcastSet(&funcBuilder, value, destResultType->getValueType())));

    // Both branches return, so the block after them is never reached.
    funcBuilder.setInsertInto(unreachableBlock);
    funcBuilder.emitUnreachable();

    return builder->emitCallInst(destResultType, func, 1, &arg);
}

// Upcast the value in 'arg' to match the destInfo type. This method inserts
// any necessary reinterprets or tag translation instructions.
//
IRInst* upcastSet(IRBuilder* builder, IRInst* arg, IRType* destInfo)
{
    // The upcasting process inserts the appropriate instructions
    // to make arg's type match the type provided by destInfo.
    //
    // This process depends on the structure of arg and destInfo.
    //
    // We only deal with the type-flow data-types that are created in
    // our pass (SetBase/TaggedUnionType/SetTagType/any other
    // composites of these insts)
    //

    // If either side has attributes, we drop them for now.
    if (as<IRAttributedType>(destInfo))
    {
        // Unwrap and upcast.
        auto destBase = (IRType*)unwrapAttributedType(destInfo);
        return upcastSet(builder, arg, destBase);
    }

    auto argInfo = arg->getDataType();
    if (!argInfo || !destInfo)
        return arg;

    // If we are upcasting a default-constructed value and the destination type differs,
    // we should materialize a default value of the destination type instead of trying to
    // reinterpret/cast the old default value.
    //
    // This is important when earlier specialization/lowering changes the effective type of
    // a phi/block-parameter, but a predecessor edge still passes a `defaultConstruct` of the
    // pre-specialization type.
    if (argInfo != destInfo)
    {
        if (as<IRDefaultConstruct>(arg))
        {
            if (auto newDefault =
                    builder->emitDefaultConstruct((IRType*)destInfo, /*fallback*/ true))
                return newDefault;
        }
    }

    if (as<IRTaggedUnionType>(argInfo) && as<IRTaggedUnionType>(destInfo))
    {
        // A tagged union is essentially a tuple(TagType(tableSet),
        // typeSet) We simply extract the two components, upcast each one, and put it
        // back together.
        //

        auto argTUType = as<IRTaggedUnionType>(argInfo);
        auto destTUType = as<IRTaggedUnionType>(destInfo);

        if (argTUType != destTUType)
        {
            auto argTableTag = builder->emitGetTagFromTaggedUnion(arg);
            auto reinterpretedTableTag = upcastSet(
                builder,
                argTableTag,
                builder->getSetTagType(destTUType->getWitnessTableSet()));

            auto argTypeTag = builder->emitGetTypeTagFromTaggedUnion(arg);
            auto reinterpretedTypeTag =
                upcastSet(builder, argTypeTag, builder->getSetTagType(destTUType->getTypeSet()));

            auto argVal = builder->emitGetValueFromTaggedUnion(arg);
            auto reinterpretedVal =
                upcastSet(builder, argVal, builder->getUntaggedUnionType(destTUType->getTypeSet()));
            return builder->emitMakeTaggedUnion(
                destTUType,
                reinterpretedTypeTag,
                reinterpretedTableTag,
                reinterpretedVal);
        }
    }
    else if (as<IRSetTagType>(argInfo) && as<IRSetTagType>(destInfo))
    {
        // If the arg represents a tag of a set, but the dest is a _different_
        // set, then we need to emit a tag operation to reinterpret the
        // tag.
        //
        // Note that, by the invariant provided by the typeflow analysis, the target
        // set must necessarily be a super-set.
        //
        if (argInfo != destInfo)
        {
            return builder->emitIntrinsicInst((IRType*)destInfo, kIROp_GetTagForSuperSet, 1, &arg);
        }
    }
    else if (as<IRUntaggedUnionType>(argInfo) && as<IRUntaggedUnionType>(destInfo))
    {
        // If the arg has a untagged union type, but the dest is a _different_ untagged union,
        // we need to perform a reinterpret.
        //
        // e.g. TypeSet({T1, T2}) may lower to AnyValueType(N), while
        // TypeSet({T1, T2, T3}) may lower to AnyValueType(M). Since the target
        // is necessarily a super-set, the target any-value-type is always larger (M >= N),
        // so we only need a simple reinterpret.
        //
        if (argInfo != destInfo)
        {
            auto argSet = as<IRUntaggedUnionType>(argInfo)->getSet();
            if (argSet->isSingleton() && as<IRNoneTypeElement>(argSet->getElement(0)))
            {
                // There's a specific case where we're trying to reinterpret a value of 'none'
                // type. We'll avoid emitting a reinterpret in this case, and emit a
                // default-construct instead.
                //
                return builder->emitDefaultConstruct((IRType*)destInfo);
            }

            // General case:
            //
            // If the sets of witness tables are not equal, reinterpret to the
            // parameter type
            //
            return builder->emitReinterpret((IRType*)destInfo, arg);
        }
    }
    else if (!as<IRUntaggedUnionType>(argInfo) && as<IRUntaggedUnionType>(destInfo))
    {
        // If the arg is not a collection-type, but the dest is a collection,
        // we need to perform a pack operation.
        //
        // This case only arises when passing a value of type T to a parameter
        // of a type-set that contains T.
        //
        return builder->emitPackAnyValue((IRType*)destInfo, arg);
    }
    else if (as<IRArrayType>(argInfo) && as<IRArrayType>(destInfo))
    {
        // If both arg and dest are arrays, we need to upcast each element.
        //
        auto argArrayType = as<IRArrayType>(argInfo);
        auto destArrayType = as<IRArrayType>(destInfo);
        auto argElementType = argArrayType->getElementType();
        auto destElementType = destArrayType->getElementType();

        if (argElementType != destElementType)
        {
            auto arraySize = getIntVal(argArrayType->getElementCount());

            List<IRInst*> upcastedElements;
            upcastedElements.setCount((Index)arraySize);
            for (IRIntegerValue i = 0; i < arraySize; i++)
            {
                auto argElement = builder->emitGetElement(argElementType, arg, i);
                auto upcastedElement = upcastSet(builder, argElement, destElementType);
                upcastedElements[(Index)i] = upcastedElement;
            }

            return builder->emitMakeArray(
                destArrayType,
                upcastedElements.getCount(),
                upcastedElements.getBuffer());
        }
    }
    else if (as<IRTupleType>(argInfo) && as<IRTupleType>(destInfo))
    {
        // If both arg and dest are tuples, we need to upcast each element.
        //
        auto argTupleType = as<IRTupleType>(argInfo);
        auto destTupleType = as<IRTupleType>(destInfo);

        if (argTupleType != destTupleType)
        {
            // The name sentinel of a named tuple is not an element, so it gets a poison operand, as
            // in `convertStructToNamedTuple`.
            //
            auto nameSentinel = findTupleNameSentinel(argTupleType);
            SLANG_RELEASE_ASSERT(nameSentinel == findTupleNameSentinel(destTupleType));
            UInt argElementCount = argTupleType->getOperandCount() - (nameSentinel ? 1 : 0);

            List<IRInst*> upcastedElements;
            upcastedElements.reserve((Index)argTupleType->getOperandCount());
            for (UInt i = 0; i < argElementCount; i++)
            {
                auto argElementType = (IRType*)argTupleType->getOperand(i);
                auto destElementType = (IRType*)destTupleType->getOperand(i);
                auto argElement = builder->emitGetTupleElement(argElementType, arg, i);
                upcastedElements.add(upcastSet(builder, argElement, destElementType));
            }
            if (nameSentinel)
                upcastedElements.add(builder->getPoison(nameSentinel));

            return builder->emitMakeTuple(destTupleType, upcastedElements);
        }
    }
    else if (as<IROptionalType>(argInfo) && as<IROptionalType>(destInfo))
    {
        // If both arg and dest are optionals, we need to upcast the value type.
        //
        auto argOptionalType = as<IROptionalType>(argInfo);
        auto destOptionalType = as<IROptionalType>(destInfo);
        auto argValueType = (IRType*)argOptionalType->getValueType();
        auto destValueType = (IRType*)destOptionalType->getValueType();

        if (argValueType != destValueType)
        {
            // We emit a ReinterpretOptional instruction that will be lowered
            // later in lowerReinterpret to an if-else block with proper control flow.
            //
            return openOptional(
                builder->getModule(),
                arg,
                [destValueType](IRBuilder* b, IRInst* extractedValue)
                { return (IRInst*)upcastSet(b, extractedValue, destValueType); });
        }
    }
    else if (as<IRTaggedUnionType>(argInfo) && as<IRInterfaceType>(destInfo))
    {
        // If the arg is a tagged union, but the dest is an interface type, then the dest is
        // storage whose contents the typeflow pass does not track, such as a global variable,
        // and that keeps its interface type. We convert the tagged union to a value of that
        // interface type.
        //
        auto argTUType = as<IRTaggedUnionType>(argInfo);
        IRInst* castArgs[] = {arg, argTUType->getWitnessTableSet()};
        return builder
            ->emitIntrinsicInst((IRType*)destInfo, kIROp_CastTaggedUnionToInterface, 2, castArgs);
    }
    else if (as<IROptionalNoneType>(argInfo) && as<IROptionalType>(destInfo))
    {
        // Special case: upcasting from `none_t` to `optional<T>` means
        // creating a `none` value.
        return builder->emitMakeOptionalNone((IRType*)destInfo);
    }
    else if (as<IRResultType>(argInfo) && as<IRResultType>(destInfo))
    {
        // If both arg and dest are results, we need to upcast the value and the error.
        //
        if (argInfo != destInfo)
        {
            auto destResultType = as<IRResultType>(destInfo);

            // An instruction that makes a result says which of the two the result holds, so we
            // make the result again in the destination type instead of branching on it.
            //
            if (auto makeValue = as<IRMakeResultValue>(arg))
            {
                return builder->emitMakeResultValue(
                    destResultType,
                    upcastSet(builder, makeValue->getValue(), destResultType->getValueType()));
            }
            if (auto makeError = as<IRMakeResultError>(arg))
            {
                return builder->emitMakeResultError(
                    destResultType,
                    upcastSet(builder, makeError->getErrorValue(), destResultType->getErrorType()));
            }

            return upcastResult(builder, arg, destResultType);
        }
    }

    return arg; // Can use as-is.
}

} // namespace Slang
