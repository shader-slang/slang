#include "slang-ir-lower-dynamic-dispatch-insts.h"

#include "slang-ir-any-value-marshalling.h"
#include "slang-ir-inst-pass-base.h"
#include "slang-ir-specialize.h"
#include "slang-ir-typeflow-set.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"
#include "slang/slang-target.h"

#include <atomic>

namespace Slang
{

// Represents a work item for packing `inout` or `out` arguments after a concrete call.
struct ArgumentPackWorkItem
{
    enum Kind
    {
        Pack,
        UpCast,
    } kind = Pack;

    // A `AnyValue` typed destination.
    IRInst* dstArg = nullptr;
    // A concrete value to be packed.
    IRInst* concreteArg = nullptr;
};

bool isAnyValueType(IRType* type)
{
    if (as<IRAnyValueType>(type) || as<IRUntaggedUnionType>(type))
        return true;
    return false;
}

// Unpack an `arg` of `IRAnyValue` into concrete type if necessary, to make it feedable into the
// parameter. If `arg` represents a AnyValue typed variable passed in to a concrete `out`
// parameter, this function indicates that it needs to be packed after the call by setting
// `packAfterCall`.
IRInst* maybeUnpackArg(
    IRBuilder* builder,
    IRType* paramType,
    IRInst* arg,
    ArgumentPackWorkItem& packAfterCall)
{
    packAfterCall.dstArg = nullptr;
    packAfterCall.concreteArg = nullptr;

    // If either paramType or argType is a pointer type
    // (because of `inout` or `out` modifiers), we extract
    // the underlying value type first.
    IRType* paramValType = paramType;
    IRType* argValType = arg->getDataType();
    IRInst* argVal = arg;
    if (auto ptrType = as<IRPtrTypeBase>(paramType))
    {
        paramValType = ptrType->getValueType();
    }
    auto argType = arg->getDataType();
    if (auto argPtrType = as<IRPtrTypeBase>(argType))
    {
        argValType = argPtrType->getValueType();
    }


    // Unpack `arg` if the parameter expects concrete type but
    // `arg` is an AnyValue.
    if (!isAnyValueType(paramValType) && isAnyValueType(argValType))
    {
        // if parameter expects an `out` pointer, store the unpacked val into a
        // variable and pass in a pointer to that variable.
        if (as<IRPtrTypeBase>(paramType))
        {
            auto tempVar = builder->emitVar(paramValType);
            if (as<IRBorrowInOutParamType>(paramType))
                builder->emitStore(
                    tempVar,
                    builder->emitUnpackAnyValue(paramValType, builder->emitLoad(arg)));

            // tempVar needs to be unpacked into original var after the call.
            packAfterCall.kind = ArgumentPackWorkItem::Kind::Pack;
            packAfterCall.dstArg = arg;
            packAfterCall.concreteArg = tempVar;
            return tempVar;
        }
        else
        {
            return builder->emitUnpackAnyValue(paramValType, argVal);
        }
    }

    // Reinterpret 'arg' if it is being passed to a parameter with
    // a different type collection. For now, we'll approximate this
    // by checking if the types are different, but this should be
    // encoded in the types.
    //
    if (as<IRTaggedUnionType>(paramValType) && as<IRTaggedUnionType>(argValType) &&
        paramValType != argValType)
    {
        // if parameter expects an `out` pointer, store the unpacked val into a
        // variable and pass in a pointer to that variable.
        if (as<IROutParamType>(paramType))
        {
            auto tempVar = builder->emitVar(paramValType);

            // tempVar needs to be unpacked into original var after the call.
            packAfterCall.kind = ArgumentPackWorkItem::Kind::UpCast;
            packAfterCall.dstArg = arg;
            packAfterCall.concreteArg = tempVar;
            return tempVar;
        }
        else
        {
            SLANG_UNEXPECTED("Unexpected upcast for non-out parameter");
        }
    }
    return arg;
}

IRStringLit* _getWitnessTableWrapperFuncName(IRModule* module, IRFunc* func)
{
    IRBuilder builderStorage(module);
    auto builder = &builderStorage;
    builder->setInsertBefore(func);
    if (auto linkageDecoration = func->findDecoration<IRLinkageDecoration>())
    {
        return builder->getStringValue(
            (String(linkageDecoration->getMangledName()) + "_wtwrapper").getUnownedSlice());
    }
    if (auto namehintDecoration = func->findDecoration<IRNameHintDecoration>())
    {
        return builder->getStringValue(
            (String(namehintDecoration->getName()) + "_wtwrapper").getUnownedSlice());
    }
    return nullptr;
}

// Create a wrapper function that makes a specific function's signature match it's type in the
// interface requirement.
//
// e.g. the signature of the function from the caller's side might look like: ((ThisType, float) ->
// ThisType) while the actual implementation function might be ((FooImpl, float) -> FooImpl).
//
// The witness table wrapper will marshal from the union-types (ThisType) to the concrete types
// (FooImpl) expected by the implementation.
//
IRFunc* emitWitnessTableWrapper(
    IRModule* module,
    IRInst* funcInst,
    IRFuncType* effectiveFuncType,
    IRFuncType* interfaceRequirementVal,
    TargetRequest* targetReq)
{
    auto funcTypeInInterface = interfaceRequirementVal;
    auto targetFuncType = effectiveFuncType;

    IRBuilder builderStorage(module);
    auto builder = &builderStorage;
    builder->setInsertBefore(funcInst);

    auto wrapperFunc = builder->createFunc();
    wrapperFunc->setFullType(interfaceRequirementVal);
    if (auto func = as<IRFunc>(funcInst))
        if (auto name = _getWitnessTableWrapperFuncName(module, func))
            builder->addNameHintDecoration(wrapperFunc, name);

    // This wrapper only marshals arguments between the interface's `AnyValue`-based
    // signature and the concrete implementation's signature -- it is compiler-synthesized
    // glue, not a call the downstream target compiler has any reason to keep as a distinct
    // function. Every other synthesized marshalling helper in the compiler (e.g. the
    // pack/unpack storage helpers in slang-ir-lower-buffer-element-type.cpp) is force-inlined
    // the same way for the same reason. Without this, whether the wrapper (and, transitively,
    // the switch-based dispatch function built around it in `createDispatchFunc`) survives to
    // the final target output is left entirely to the downstream compiler's own heuristic
    // inliner, which can decline once the wrapped method body is non-trivial (observed on the
    // CUDA/NVRTC backend specifically).
    //
    // Excluded on the CPU/LLVM-JIT target: force-inlining a wrapper that declares a local
    // (the pack-after-call temp `maybeUnpackArg` creates for by-reference/setter-style
    // parameters) into a caller that also force-inlines a sibling wrapper from a different
    // concrete-type case corrupts that target's own debug-info generation -- confirmed via a
    // real crash (LLVM's DwarfDebug::finalizeModuleInfo, on conflicting IRLocalVariable
    // metadata for the two inlined instances) in
    // tests/language-feature/dynamic-dispatch/special-members-setter.slang's property/subscript
    // setter case. This is a latent bug in that target's own debug-info emission
    // (source/slang-llvm/slang-llvm-builder.cpp), not something this pass can fix -- skipping
    // force-inline here is a target-specific carve-out, not a claim that force-inlining itself
    // is wrong.
    if (!isCPUTargetViaLLVM(targetReq))
        builder->addForceInlineDecoration(wrapperFunc);

    builder->setInsertInto(wrapperFunc);
    auto block = builder->emitBlock();
    builder->setInsertInto(block);

    ShortList<IRParam*> params;
    for (UInt i = 0; i < funcTypeInInterface->getParamCount(); i++)
    {
        params.add(builder->emitParam(funcTypeInInterface->getParamType(i)));
    }

    List<IRInst*> args;
    List<ArgumentPackWorkItem> argsToPack;

    SLANG_ASSERT(params.getCount() == (Index)targetFuncType->getParamCount());
    for (UInt i = 0; i < targetFuncType->getParamCount(); i++)
    {
        auto wrapperParam = params[i];
        // Type of the parameter in the callee.
        auto funcParamType = targetFuncType->getParamType(i);

        // If the implementation expects a concrete type
        // (either in the form of a pointer for `out`/`inout` parameters,
        // or in the form a value for `in` parameters, while
        // the interface exposes an AnyValue type,
        // we need to unpack the AnyValue argument to the appropriate
        // concerete type.
        ArgumentPackWorkItem packWorkItem;
        auto newArg = maybeUnpackArg(builder, funcParamType, wrapperParam, packWorkItem);
        args.add(newArg);
        if (packWorkItem.concreteArg)
            argsToPack.add(packWorkItem);
    }
    auto call = builder->emitCallInst(targetFuncType->getResultType(), funcInst, args);

    // Pack all `out` arguments.
    for (auto item : argsToPack)
    {
        auto anyValType = cast<IRPtrTypeBase>(item.dstArg->getDataType())->getValueType();
        auto concreteVal = builder->emitLoad(item.concreteArg);
        auto packedVal = (item.kind == ArgumentPackWorkItem::Kind::Pack)
                             ? builder->emitPackAnyValue(anyValType, concreteVal)
                             : upcastSet(builder, concreteVal, anyValType);
        builder->emitStore(item.dstArg, packedVal);
    }

    // Pack return value if necessary.
    if (!isAnyValueType(call->getDataType()) &&
        isAnyValueType(funcTypeInInterface->getResultType()))
    {
        auto pack = builder->emitPackAnyValue(funcTypeInInterface->getResultType(), call);
        builder->emitReturn(pack);
    }
    else if (call->getDataType() != funcTypeInInterface->getResultType())
    {
        auto reinterpret = upcastSet(builder, call, funcTypeInInterface->getResultType());
        builder->emitReturn(reinterpret);
    }
    else
    {
        if (call->getDataType()->getOp() == kIROp_VoidType)
            builder->emitReturn();
        else
            builder->emitReturn(call);
    }
    return wrapperFunc;
}

UInt getUniqueID(IRBuilder* builder, IRInst* inst)
{
    // Fallback.
    return builder->getUniqueID(inst);
}

// Generate a single function that dispatches to each function in the collection.
// The resulting function will have one additional parameter to accept the tag
// indicating which function to call.
//
IRFunc* createDispatchFunc(
    IRFuncType* dispatchFuncType,
    Dictionary<IRInst*, std::pair<IRInst*, IRFuncType*>>& mapping,
    TargetRequest* targetReq)
{
    // Create a dispatch function with switch-case for each function
    IRBuilder builder(dispatchFuncType->getModule());

    // Consume the first parameter of the expected function type
    List<IRType*> innerParamTypes;
    for (auto paramType : dispatchFuncType->getParamTypes())
        innerParamTypes.add(paramType);
    innerParamTypes.removeAt(0); // Remove the first parameter (ID)

    auto resultType = dispatchFuncType->getResultType();
    auto innerDispatchFuncType = builder.getFuncType(innerParamTypes, resultType);

    auto func = builder.createFunc();
    builder.setInsertInto(func);
    func->setFullType(dispatchFuncType);

    // Same reasoning as `emitWitnessTableWrapper`'s force-inline decoration above: this
    // function only exists because `mapping` is a closed, statically-enumerable set of
    // concrete-type implementations (that's the only case this pass runs for), so the
    // `switch` built below is itself the already-resolved dispatch. Leaving it as a separate,
    // non-force-inlined function defeats that resolution by handing the decision back to a
    // downstream heuristic inliner. Same CPU/LLVM-JIT exclusion as `emitWitnessTableWrapper`
    // -- see the comment there.
    if (!isCPUTargetViaLLVM(targetReq))
        builder.addForceInlineDecoration(func);

    auto entryBlock = builder.emitBlock();
    builder.setInsertInto(entryBlock);

    auto idParam = builder.emitParam(builder.getUIntType());

    // Create parameters for the original function arguments
    List<IRInst*> originalParams;
    for (Index i = 0; i < innerParamTypes.getCount(); i++)
    {
        originalParams.add(builder.emitParam(innerParamTypes[i]));
    }

    // Create default block
    auto defaultBlock = builder.emitBlock();
    builder.setInsertInto(defaultBlock);
    if (resultType->getOp() == kIROp_VoidType)
    {
        builder.emitReturn();
    }
    else
    {
        // Return a default-constructed value
        auto defaultValue = builder.emitDefaultConstruct(resultType);
        builder.emitReturn(defaultValue);
    }

    // Go back to entry block and create switch
    builder.setInsertInto(entryBlock);

    // Create case blocks for each function
    List<IRInst*> caseValues;
    List<IRBlock*> caseBlocks;

    for (auto kvPair : mapping)
    {
        auto funcInst = kvPair.second.first;
        auto effectiveFuncType = kvPair.second.second;
        auto funcTag = kvPair.first;

        // The different functions in the mapping may have different signatures,
        // so we need to emit a wrapper that marshals the parameters to the expected types for
        // each function.
        //
        auto wrapperFunc = emitWitnessTableWrapper(
            funcInst->getModule(),
            funcInst,
            effectiveFuncType,
            innerDispatchFuncType,
            targetReq);

        // Create case block
        auto caseBlock = builder.emitBlock();
        builder.setInsertInto(caseBlock);

        List<IRInst*> callArgs;
        auto wrappedFuncType = as<IRFuncType>(wrapperFunc->getDataType());
        for (Index ii = 0; ii < originalParams.getCount(); ii++)
        {
            callArgs.add(originalParams[ii]);
        }

        // Call the specific function
        auto callResult =
            builder.emitCallInst(wrappedFuncType->getResultType(), wrapperFunc, callArgs);

        if (resultType->getOp() == kIROp_VoidType)
        {
            builder.emitReturn();
        }
        else
        {
            builder.emitReturn(callResult);
        }

        caseValues.add(funcTag);
        caseBlocks.add(caseBlock);
    }

    // Create flattened case arguments array
    List<IRInst*> flattenedCaseArgs;
    for (Index i = 0; i < caseValues.getCount(); i++)
    {
        flattenedCaseArgs.add(caseValues[i]);
        flattenedCaseArgs.add(caseBlocks[i]);
    }

    // Create an unreachable block for the break block.
    auto unreachableBlock = builder.emitBlock();
    builder.setInsertInto(unreachableBlock);
    builder.emitUnreachable();

    // Go back to entry and emit switch
    builder.setInsertInto(entryBlock);
    builder.emitSwitch(
        idParam,
        unreachableBlock,
        defaultBlock,
        flattenedCaseArgs.getCount(),
        flattenedCaseArgs.getBuffer());

    return func;
}

// Create a function that maps input integers to output integers based on the provided mapping.
IRFunc* createIntegerMappingFunc(IRModule* module, Dictionary<UInt, UInt>& mapping, UInt defaultVal)
{
    // Emit a switch statement with the inputs as case labels and outputs as return values.

    IRBuilder builder(module);

    auto funcType =
        builder.getFuncType(List<IRType*>({builder.getUIntType()}), builder.getUIntType());
    auto func = builder.createFunc();
    builder.setInsertInto(func);
    func->setFullType(funcType);

    auto entryBlock = builder.emitBlock();
    builder.setInsertInto(entryBlock);

    auto param = builder.emitParam(builder.getUIntType());

    // Create default block that returns defaultVal
    auto defaultBlock = builder.emitBlock();
    builder.setInsertInto(defaultBlock);
    builder.emitReturn(builder.getIntValue(builder.getUIntType(), defaultVal));

    // Go back to entry block and create switch
    builder.setInsertInto(entryBlock);

    // Create case blocks for each input table
    List<IRInst*> caseValues;
    List<IRBlock*> caseBlocks;

    for (auto item : mapping)
    {
        // Create case block
        auto caseBlock = builder.emitBlock();
        builder.setInsertInto(caseBlock);
        builder.emitReturn(builder.getIntValue(builder.getUIntType(), item.second));

        caseValues.add(builder.getIntValue(builder.getUIntType(), item.first));
        caseBlocks.add(caseBlock);
    }

    // Create flattened case arguments array
    List<IRInst*> flattenedCaseArgs;
    for (Index i = 0; i < caseValues.getCount(); i++)
    {
        flattenedCaseArgs.add(caseValues[i]);
        flattenedCaseArgs.add(caseBlocks[i]);
    }

    // Emit an unreachable block for the break block.
    auto unreachableBlock = builder.emitBlock();
    builder.setInsertInto(unreachableBlock);
    builder.emitUnreachable();

    // Go back to entry and emit switch
    builder.setInsertInto(entryBlock);
    builder.emitSwitch(
        param,
        unreachableBlock,
        defaultBlock,
        flattenedCaseArgs.getCount(),
        flattenedCaseArgs.getBuffer());

    return func;
}

// This context lowers `GetTagOfElementInSet`,
// `GetTagForSuperSet`, and `GetTagForMappedSet` instructions,
//
struct TagOpsLoweringContext : public InstPassBase
{
    // Our strategy for lowering tag operations is to
    // assign each element to a unique integer ID that is stable
    // across the same module. This is acheived via `getUniqueID`,
    // on the IRBuilder, which uses a dicionary on the module inst
    // to keep track of assignments.
    //
    // Then, tag operations can be lowered to mapping functions that
    // take an integer in and return an integer out, based on the
    // input and output sets (and any other operands)
    //
    TagOpsLoweringContext(IRModule* module)
        : InstPassBase(module)
    {
    }

    void lowerGetTagForSuperSet(IRGetTagForSuperSet* inst)
    {
        // `GetTagForSuperSet` is a no-op since we want to translate the tag
        // for an element in the sub-set to a tag for the same element in the super-set.
        //
        // Since all elements have a unique ID across the module, this is the identity operation.
        //

        IRBuilder builder(inst->getModule());
        builder.setInsertAfter(inst);
        inst->replaceUsesWith(builder.emitCast(inst->getDataType(), inst->getOperand(0), true));
        inst->removeAndDeallocate();
    }

    void lowerGetTagForSubSet(IRGetTagForSubSet* inst)
    {
        // `GetTagForSubSet` is a no-op since we want to translate the tag
        // for an element in the sub-set to a tag for the same element in a sub-set.
        // It is assumed that this operation has already been confirmed as safe.
        //
        // Since all elements have a unique ID across the module, this is the identity operation.
        //

        IRBuilder builder(inst->getModule());
        builder.setInsertAfter(inst);
        inst->replaceUsesWith(builder.emitCast(inst->getDataType(), inst->getOperand(0), true));
        inst->removeAndDeallocate();
    }

    void lowerGetTagForMappedSet(IRGetTagForMappedSet* inst)
    {
        // `GetTagForMappedSet` turns into a integer mapping from
        // the unique ID of each input set element to the unique ID of the
        // corresponding element (as determined by witness table lookup) in the destination set.
        //
        auto srcSet = cast<IRWitnessTableSet>(
            cast<IRSetTagType>(inst->getOperand(0)->getDataType())->getOperand(0));
        auto destSet = cast<IRSetBase>(cast<IRSetTagType>(inst->getDataType())->getOperand(0));
        // The requirement key; `IRInst*` rather than `IRStructKey*` because a
        // built-in interface requirement uses the hoistable `IRBuiltinRequirementKey`.
        // Used only as a witness-table lookup key below.
        IRInst* key = inst->getOperand(1);

        IRBuilder builder(inst->getModule());
        builder.setInsertAfter(inst);

        Dictionary<UInt, UInt> mapping;
        for (UInt i = 0; i < srcSet->getCount(); i++)
        {
            // Find in destSet
            bool found = false;
            auto srcMappedElement =
                findWitnessTableEntry(cast<IRWitnessTable>(srcSet->getElement(i)), key);
            for (UInt j = 0; j < destSet->getCount(); j++)
            {
                auto destElement = destSet->getElement(j);
                if (srcMappedElement == destElement)
                {
                    found = true;
                    // We rely on the fact that if the element ever appeared in a collection,
                    // it must have been assigned a unique ID.
                    //
                    mapping.add(
                        getUniqueID(&builder, srcSet->getElement(i)),
                        getUniqueID(&builder, destElement));
                    break; // Found the index
                }
            }

            if (!found)
            {
                // destSet must be a super-set
                SLANG_UNEXPECTED("Element not found in destination collection");
            }
        }

        // Create an index mapping func and call that.
        auto mappingFunc = createIntegerMappingFunc(inst->getModule(), mapping, 0);

        auto resultID = builder.emitCallInst(
            inst->getDataType(),
            mappingFunc,
            List<IRInst*>({inst->getOperand(0)}));
        inst->replaceUsesWith(resultID);
        inst->removeAndDeallocate();
    }

    void lowerGetTagOfElementInSet(IRGetTagOfElementInSet* inst)
    {
        // `GetTagOfElementInSet` simply gets replaced by the element's
        //  unique ID (as an integer literal value)
        //
        // Note: the element must be a concrete global inst (cannot by a
        // dynamic value)
        //
        IRBuilder builder(inst->getModule());
        builder.setInsertAfter(inst);

        auto uniqueId = getUniqueID(&builder, inst->getOperand(0));
        auto resultValue = builder.getIntValue(inst->getDataType(), uniqueId);
        inst->replaceUsesWith(resultValue);
        inst->removeAndDeallocate();
    }

    void processInst(IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_GetTagForSuperSet:
            lowerGetTagForSuperSet(as<IRGetTagForSuperSet>(inst));
            break;
        case kIROp_GetTagForSubSet:
            lowerGetTagForSubSet(as<IRGetTagForSubSet>(inst));
            break;
        case kIROp_GetTagForMappedSet:
            lowerGetTagForMappedSet(as<IRGetTagForMappedSet>(inst));
            break;
        case kIROp_GetTagOfElementInSet:
            lowerGetTagOfElementInSet(as<IRGetTagOfElementInSet>(inst));
            break;
        default:
            break;
        }
    }

    void processModule()
    {
        processAllInsts([&](IRInst* inst) { return processInst(inst); });
    }
};

/// Returns the only payload-bearing type in `typeSet`, ignoring the zero-sized `none` element.
///
/// For example, `{Foo, none}` and `{Foo}` return `Foo`, while `{Foo, Bar, none}` and `{none}`
/// return `nullptr`.
///
/// Untagged-union lowering uses this classification to store a single concrete payload directly;
/// the surrounding tagged union continues to carry the `uint` tag that distinguishes `Foo` from
/// `none` and participates in the existing subset/superset tag conversions.
static IRType* tryGetSinglePayloadType(IRTypeSet* typeSet)
{
    IRType* payloadType = nullptr;
    for (UInt i = 0; i < typeSet->getCount(); ++i)
    {
        auto element = typeSet->getElement(i);
        if (as<IRNoneTypeElement>(element))
            continue;

        auto elementType = as<IRType>(element);
        SLANG_RELEASE_ASSERT(elementType);
        if (payloadType)
            return nullptr;
        payloadType = elementType;
    }
    return payloadType;
}

/// Returns whether every payload-bearing type in `typeSet` is a `ClassRef`, ignoring `none`.
///
/// A value that is a reference to an instance of one of several classes needs no `AnyValue`
/// container: every such reference is a pointer to an object that records its own class, so
/// untagged-union lowering stores it as an `ObjectRef`.
static bool isSetOfClassRefs(IRTypeSet* typeSet)
{
    bool hasClassRef = false;
    for (UInt i = 0; i < typeSet->getCount(); ++i)
    {
        auto element = typeSet->getElement(i);
        if (as<IRNoneTypeElement>(element))
            continue;
        if (!as<IRClassRefType>(element))
            return false;
        hasClassRef = true;
    }
    return hasClassRef;
}

// This context lowers `TypeSet` instructions.
struct UntaggedUnionLoweringContext : public InstPassBase
{
    UntaggedUnionLoweringContext(
        IRModule* module,
        TargetProgram* targetProgram,
        DiagnosticSink* sink = nullptr)
        : InstPassBase(module), targetProgram(targetProgram), sink(sink)
    {
    }

    SlangInt tryCalculateAnyValueSize(const HashSet<IRType*>& types)
    {
        SlangInt maxSize = 0;
        for (auto type : types)
        {
            auto size = getAnyValueSize(type, targetProgram->getTargetReq());
            if (size > maxSize)
                maxSize = size;

            // We need to consider whether the concrete type can be stored in an `AnyValue`.
            //
            // For example, resource types that are not bindless on the target cannot be marshalled
            // and we need to diagnose that.
            //
            if (sink && !canTypeBeStored(type))
            {
                sink->diagnose(Diagnostics::TypeCannotBePackedIntoAnyValue{
                    .type = type,
                    .location = type->sourceLoc,
                });
            }
        }

        // Defaults to 0 if any type could not be sized.
        return maxSize;
    }

    IRAnyValueType* createAnyValueType(IRBuilder* builder, const HashSet<IRType*>& types)
    {
        auto size = tryCalculateAnyValueSize(types);
        return builder->getAnyValueType(size);
    }

    // Check whether a type (or any of its nested fields) contains types that
    // cannot be marshalled to/from an AnyValue. Rejects types that would crash
    // in emitMarshallingCode or produce invalid output for the current target.
    bool containsUnmarshalableType(IRType* type)
    {
        if (getResolvedInstForDecorations(type)->findDecoration<IRNonCopyableTypeDecoration>())
            return true;

        switch (type->getOp())
        {
        case kIROp_AtomicType:
        case kIROp_UnsizedArrayType:
            return true;

        case kIROp_StructType:
            {
                auto structType = cast<IRStructType>(type);
                for (auto field : structType->getFields())
                {
                    if (containsUnmarshalableType(field->getFieldType()))
                        return true;
                }
                return false;
            }

        case kIROp_ArrayType:
            {
                auto arrayType = cast<IRArrayType>(type);
                return containsUnmarshalableType((IRType*)arrayType->getElementType());
            }

        case kIROp_VectorType:
            {
                auto vectorType = cast<IRVectorType>(type);
                return containsUnmarshalableType((IRType*)vectorType->getElementType());
            }

        case kIROp_MatrixType:
            {
                auto matrixType = cast<IRMatrixType>(type);
                return containsUnmarshalableType((IRType*)matrixType->getElementType());
            }

        case kIROp_TupleType:
            {
                for (UInt i = 0; i < type->getOperandCount(); i++)
                {
                    if (containsUnmarshalableType((IRType*)type->getOperand(i)))
                        return true;
                }
                return false;
            }

        default:
            return false;
        }
    }

    bool canTypeBeStored(IRType* concreteType)
    {
        if (!areResourceTypesBindlessOnTarget(targetProgram->getTargetReq()))
        {
            IRType* opaqueType = nullptr;
            if (isOpaqueType(concreteType, &opaqueType))
            {
                return false;
            }
        }

        IRSizeAndAlignment sizeAndAlignment;
        Result result = getNaturalSizeAndAlignment(
            targetProgram->getTargetReq(),
            concreteType,
            &sizeAndAlignment);

        if (SLANG_FAILED(result))
            return false;

        if (containsUnmarshalableType(concreteType))
            return false;

        return true;
    }

    void lowerUntaggedUnionType(IRUntaggedUnionType* untaggedUnionType)
    {
        // `none` has no payload, so a set with one real type needs no AnyValue container. For
        // example, `UntaggedUnion({Foo, none})` can store `Foo` directly while the tagged union's
        // separate witness-table tag continues to record whether the value is `Foo` or `none`.
        if (auto payloadType =
                tryGetSinglePayloadType(cast<IRTypeSet>(untaggedUnionType->getSet())))
        {
            List<IRPackAnyValue*> packsToInspect;
            for (auto use = untaggedUnionType->firstUse; use; use = use->nextUse)
            {
                if (auto pack = as<IRPackAnyValue>(use->getUser()))
                {
                    if (pack->getDataType() == untaggedUnionType)
                        packsToInspect.add(pack);
                }
            }

            untaggedUnionType->replaceUsesWith(payloadType);

            // A pack into `{Foo, none}` either carries a `Foo` or supplies the irrelevant payload
            // for the `none` tag. The first case is now `PackAnyValue<Foo>(foo)`; leave that
            // identity for ordinary AnyValue marshalling to remove. In the second case, replace
            // the old zero-sized placeholder with a well-formed default `Foo`, matching the
            // representation expected by the now-direct payload field.
            for (auto pack : packsToInspect)
            {
                auto value = pack->getValue();
                auto valueStorageType = value->getDataType();
                if (auto valueUnionType = as<IRUntaggedUnionType>(valueStorageType))
                {
                    if (auto valuePayloadType =
                            tryGetSinglePayloadType(cast<IRTypeSet>(valueUnionType->getSet())))
                        valueStorageType = valuePayloadType;
                }
                if (valueStorageType == payloadType)
                    continue;

                IRBuilder builder(pack);
                builder.setInsertBefore(pack);
                auto replacement = builder.emitDefaultConstruct(payloadType);
                pack->replaceUsesWith(replacement);
                pack->removeAndDeallocate();
            }

            return;
        }

        // A union of references to instances of different classes is an `ObjectRef`. For
        // example, `UntaggedUnion({ClassRef(Circle), ClassRef(Rect), none})` holds a `Circle`,
        // a `Rect`, or the null reference that stands for `none`.
        if (isSetOfClassRefs(cast<IRTypeSet>(untaggedUnionType->getSet())))
        {
            IRBuilder builder(module);
            untaggedUnionType->replaceUsesWith(builder.getObjectRefType());
            hasLoweredToObjectRef = true;
            return;
        }

        // Type collections are replaced with `AnyValueType` large enough to hold
        // any of the types in the collection.
        //

        HashSet<IRType*> types;
        for (UInt i = 0; i < untaggedUnionType->getSet()->getCount(); i++)
        {
            if (auto type = as<IRType>(untaggedUnionType->getSet()->getElement(i)))
            {
                types.add(type);
            }
            else if (as<IRNoneTypeElement>(untaggedUnionType->getSet()->getElement(i)))
            {
                // Can safely skip. (effectively 0 size)
            }
            else
            {
                // Should either be a type or NoneTypeElement (if other cases are okay, need to
                // handle them here)
                //
                SLANG_UNEXPECTED("Expected type element in UntaggedUnionType set");
            }
        }

        IRBuilder builder(module);
        auto anyValueType = createAnyValueType(&builder, types);
        untaggedUnionType->replaceUsesWith(anyValueType);
    }

    // Rewrite the `PackAnyValue` and `UnpackAnyValue` instructions that convert to and from a
    // union that was lowered to `ObjectRef`. For example, `PackAnyValue<ObjectRef>(circle)`
    // becomes `castObjectRef(circle)`, and `UnpackAnyValue<ClassRef(Circle)>(object)` becomes
    // `castObjectRef(object)`. A pack of the placeholder payload of `none` becomes the null
    // reference. We do this once all unions are lowered, so that every operand has its final
    // type.
    void lowerPacksOfObjectRefs()
    {
        processInstsOfType<IRPackAnyValue>(
            kIROp_PackAnyValue,
            [&](IRPackAnyValue* pack)
            {
                auto objectRefType = as<IRObjectRefType>(pack->getDataType());
                if (!objectRefType)
                    return;

                IRBuilder builder(pack);
                builder.setInsertBefore(pack);
                auto value = pack->getValue();
                IRInst* replacement = nullptr;
                // Every payload of the union is a reference, except for the placeholder that
                // stands for the payload of `none`, which holds nothing.
                if (isObjectReferenceType(value->getDataType()))
                    replacement = builder.emitCastObjectRef(objectRefType, value);
                else
                    replacement = builder.getNullPtrValue(objectRefType);
                pack->replaceUsesWith(replacement);
                pack->removeAndDeallocate();
            });
        processInstsOfType<IRUnpackAnyValue>(
            kIROp_UnpackAnyValue,
            [&](IRUnpackAnyValue* unpack)
            {
                auto value = unpack->getValue();
                if (!as<IRObjectRefType>(value->getDataType()))
                    return;

                SLANG_RELEASE_ASSERT(isObjectReferenceType(unpack->getDataType()));
                IRBuilder builder(unpack);
                builder.setInsertBefore(unpack);
                unpack->replaceUsesWith(builder.emitCastObjectRef(unpack->getDataType(), value));
                unpack->removeAndDeallocate();
            });
    }

    // Replace any uses of `NoneTypeElement` with `VoidType`.
    void replaceNoneTypeElementWithVoidType()
    {
        IRBuilder builder(module);
        auto noneTypeElement = builder.getNoneTypeElement();
        noneTypeElement->replaceUsesWith(builder.getVoidType());
        noneTypeElement->removeAndDeallocate();
    }

    // Return whether `untaggedUnionType` can be lowered now. A union with only one payload type is
    // replaced by that type, so it always can. Any other union is replaced by an `AnyValueType`
    // sized from its payload types, and a payload type that holds another union cannot be sized
    // until that union is lowered.
    bool isReadyToLower(IRUntaggedUnionType* untaggedUnionType)
    {
        auto typeSet = cast<IRTypeSet>(untaggedUnionType->getSet());
        if (tryGetSinglePayloadType(typeSet) || isSetOfClassRefs(typeSet))
            return true;

        for (UInt i = 0; i < typeSet->getCount(); i++)
        {
            auto payloadType = as<IRType>(typeSet->getElement(i));
            if (payloadType && getAnyValueSize(payloadType, targetProgram->getTargetReq()) < 0)
                return false;
        }
        return true;
    }

    void processModule()
    {
        List<IRUntaggedUnionType*> pendingUnions;
        processInstsOfType<IRUntaggedUnionType>(
            kIROp_UntaggedUnionType,
            [&](IRUntaggedUnionType* inst) { pendingUnions.add(inst); });

        // We lower the unions that are ready and repeat until no more become ready, because the
        // module does not always place a union after the unions that its payload types hold.
        bool madeProgress = true;
        while (madeProgress)
        {
            madeProgress = false;

            List<IRUntaggedUnionType*> blockedUnions;
            for (auto untaggedUnionType : pendingUnions)
            {
                // A union loses its uses when lowering another union makes the two identical.
                if (!untaggedUnionType->hasUses())
                    continue;

                if (isReadyToLower(untaggedUnionType))
                {
                    lowerUntaggedUnionType(untaggedUnionType);
                    madeProgress = true;
                }
                else
                {
                    blockedUnions.add(untaggedUnionType);
                }
            }
            pendingUnions = _Move(blockedUnions);
        }

        // Each remaining union has a payload type that cannot be sized, which lowering diagnoses.
        for (auto untaggedUnionType : pendingUnions)
        {
            if (untaggedUnionType->hasUses())
                lowerUntaggedUnionType(untaggedUnionType);
        }

        if (hasLoweredToObjectRef)
            lowerPacksOfObjectRefs();

        replaceNoneTypeElementWithVoidType();
    }

private:
    DiagnosticSink* sink;
    TargetProgram* targetProgram;

    // Whether some union was lowered to `ObjectRef`, which leaves packs and unpacks to rewrite.
    bool hasLoweredToObjectRef = false;
};

// Lower `UntaggedUnionType(TypeSet(...))` instructions by replacing them with
// appropriate `AnyValueType` instructions.
//
void lowerUntaggedUnionTypes(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
{
    SLANG_UNUSED(sink);
    UntaggedUnionLoweringContext context(module, targetProgram, sink);
    context.processModule();
}

// This context lowers `IRGetTagFromSequentialID` and `IRGetSequentialIDFromTag` instructions.
// Note: This pass requires that sequential ID decorations have been created for all witness
// tables.
//
struct SequentialIDTagLoweringContext : public InstPassBase
{
    SequentialIDTagLoweringContext(Linkage* linkage, IRModule* module, DiagnosticSink* sink)
        : InstPassBase(module), m_linkage(linkage), m_sink(sink)
    {
        SLANG_ASSERT(sink);
    }

    // Reports that `firstTable` and `secondTable`, two different conformances to the interface
    // that `inst` dispatches over, carry the same sequential ID. The ID-to-tag mapping can route
    // that ID to only one of them, so the other would be unreachable.
    void diagnoseDuplicateSequentialID(
        IRGetTagFromSequentialID* inst,
        IRInst* firstTable,
        IRInst* secondTable,
        UInt sequentialID)
    {
        StringBuilder firstTypeStr, secondTypeStr, interfaceTypeStr;
        printDiagnosticArg(firstTypeStr, cast<IRWitnessTable>(firstTable)->getConcreteType());
        printDiagnosticArg(secondTypeStr, cast<IRWitnessTable>(secondTable)->getConcreteType());
        printDiagnosticArg(interfaceTypeStr, inst->getOperand(0));
        m_sink->diagnose(Diagnostics::DuplicateTypeConformanceSequentialId{
            .id = (int64_t)sequentialID,
            .firstType = firstTypeStr.produceString(),
            .secondType = secondTypeStr.produceString(),
            .interfaceType = interfaceTypeStr.produceString(),
            .location = inst->sourceLoc});
    }

    void lowerGetTagFromSequentialID(IRGetTagFromSequentialID* inst)
    {
        // We use the result type to figure out the destination collection
        // for which we need to generate the tag.
        //
        // We then replace this with call into an integer mapping function,
        // which takes the sequential ID and returns the local ID (i.e. tag).
        //
        // To construct, the mapping, we lookup the sequential ID decorator on
        // each element of the destination collection, and map it to the table's
        // operand index in the collection.
        //

        // We use the result type and the type of the operand
        auto srcSeqID = inst->getOperand(1);

        Dictionary<UInt, UInt> mapping;

        // The witness table that each sequential ID maps to, used to report two different
        // tables that share one ID instead of silently keeping only one of them.
        Dictionary<UInt, IRInst*> tableForSequentialID;

        // Map from sequential ID to unique ID
        auto destSet = cast<IRSetTagType>(inst->getDataType())->getSet();

        IRBuilder builder(inst);
        builder.setInsertAfter(inst);

        forEachInSet(
            module,
            destSet,
            [&](IRInst* table)
            {
                // Get unique ID for the witness table
                auto outputId = builder.getUniqueID(table);
                auto seqDecoration = table->findDecoration<IRSequentialIDDecoration>();
                if (seqDecoration)
                {
                    UInt inputId = (UInt)seqDecoration->getSequentialID();
                    if (auto firstTable = tableForSequentialID.tryGetValue(inputId))
                    {
                        diagnoseDuplicateSequentialID(inst, *firstTable, table, inputId);
                        return;
                    }
                    tableForSequentialID.add(inputId, table);
                    mapping[inputId] = outputId;
                }
            });

        // By default, use the tag for the largest available sequential ID.
        UInt defaultSeqID = 0;
        for (auto [inputId, outputId] : mapping)
        {
            if (inputId > defaultSeqID)
                defaultSeqID = inputId;
        }

        auto translatedID = builder.emitCallInst(
            inst->getDataType(),
            createIntegerMappingFunc(builder.getModule(), mapping, mapping[defaultSeqID]),
            List<IRInst*>({srcSeqID}));

        inst->replaceUsesWith(translatedID);
        inst->removeAndDeallocate();
    }


    void lowerGetSequentialIDFromTag(IRGetSequentialIDFromTag* inst)
    {
        // Similar logic to the `GetTagFromSequentialID` case, except that
        // we reverse the mapping.
        //

        SLANG_UNUSED(cast<IRInterfaceType>(inst->getOperand(0)));
        auto srcTagInst = inst->getOperand(1);

        Dictionary<UInt, UInt> mapping;

        // Map from sequential ID to unique ID
        auto destSet = cast<IRSetTagType>(srcTagInst->getDataType())->getSet();

        IRBuilder builder(inst);
        builder.setInsertAfter(inst);

        forEachInSet(
            module,
            destSet,
            [&](IRInst* table)
            {
                // Get unique ID for the witness table
                SLANG_UNUSED(cast<IRWitnessTable>(table));
                auto inputId = builder.getUniqueID(table);
                auto seqDecoration = table->findDecoration<IRSequentialIDDecoration>();
                if (seqDecoration)
                {
                    auto outputId = seqDecoration->getSequentialID();
                    mapping.add({inputId, outputId});
                }
            });

        auto translatedID = builder.emitCallInst(
            inst->getDataType(),
            createIntegerMappingFunc(builder.getModule(), mapping, 0),
            List<IRInst*>({srcTagInst}));

        inst->replaceUsesWith(translatedID);
        inst->removeAndDeallocate();
    }


    // Returns, for each interface, the sequential IDs that witness tables in this module already
    // carry. Those IDs come from explicit overrides, such as
    // `createTypeConformanceComponentType(..., conformanceIdOverride)` or the
    // `-conformance Type:Interface=ID` option, which put an `IRSequentialIDDecoration` on the
    // conformance's witness table before this pass runs.
    //
    // Consider `-conformance TriHit:IHit=0 -conformance CurveHit:IHit=1` in a program that also
    // constructs `InvalidHit : IHit` statically. The result maps `IHit` to {0, 1}, so
    // `InvalidHit` is numbered 2 rather than taking `TriHit`'s 0.
    Dictionary<IRInst*, HashSet<UInt>> collectExplicitSequentialIDsByInterface()
    {
        Dictionary<IRInst*, HashSet<UInt>> result;
        for (auto inst : module->getGlobalInsts())
        {
            auto witnessTable = as<IRWitnessTable>(inst);
            if (!witnessTable)
                continue;
            auto seqDecoration = witnessTable->findDecoration<IRSequentialIDDecoration>();
            if (!seqDecoration)
                continue;
            result[witnessTable->getConformanceType()].add((UInt)seqDecoration->getSequentialID());
        }
        return result;
    }

    // Ensures every witness table object has been assigned a sequential ID.
    //
    // All witness tables will have a SequentialID decoration after this function is run.
    //
    // A table that already has a decoration keeps it. Otherwise, if the Linkage already holds
    // an ID for the table, that ID is used. Otherwise, a new ID is taken from the interface's
    // counter in the Linkage, skipping IDs that explicitly decorated tables of the same
    // interface in this module already use, and the Linkage's sequential ID map is updated so
    // the ID can be looked up through later Slang API calls.
    //
    // An ID the Linkage recorded earlier (from a query, or from compiling another program) can
    // still equal an explicit ID in this module; `lowerGetTagFromSequentialID` reports that
    // collision when both tables meet in one dispatch.
    //
    void ensureWitnessTableSequentialIDs()
    {
        auto linkage = getLinkage();
        auto explicitIDsByInterface = collectExplicitSequentialIDsByInterface();
        for (auto inst : module->getGlobalInsts())
        {
            if (inst->getOp() == kIROp_WitnessTable)
            {
                StringBuilder generatedMangledName;
                UnownedStringSlice witnessTableMangledName;
                bool shouldUpdateSequentialIDMap = false;
                if (auto instLinkage = inst->findDecoration<IRLinkageDecoration>())
                {
                    witnessTableMangledName = instLinkage->getMangledName();
                }
                else
                {
                    auto witnessTableType = as<IRWitnessTableType>(inst->getDataType());

                    if (witnessTableType && witnessTableType->getConformanceType() == nullptr)
                    {
                        // Ignore witness tables that represent 'none' for optional witness table
                        // types.
                        continue;
                    }

                    if (witnessTableType && witnessTableType->getConformanceType()
                                                ->findDecoration<IRSpecializeDecoration>())
                    {
                        // The interface is for specialization only, it would be an error if dynamic
                        // dispatch is used through the interface. Skip assigning ID for the witness
                        // table.
                        continue;
                    }

                    // generate a unique linkage for it.
                    if (auto nameHint = inst->findDecoration<IRNameHintDecoration>())
                    {
                        generatedMangledName << nameHint->getName();
                    }
                    shouldUpdateSequentialIDMap = true;
                }

                // If the inst already has a SequentialIDDecoration, stop now.
                if (inst->findDecoration<IRSequentialIDDecoration>())
                    continue;

                // Get a sequential ID for the witness table using the map from the Linkage.
                uint32_t seqID = 0;
                {
                    // Witness-table sequential ID allocation updates both linkage maps and the
                    // generated-name counter, so keep the whole lookup/allocation/insertion atomic.
                    std::lock_guard<std::mutex> lock(linkage->m_sequentialIDMapMutex);

                    if (shouldUpdateSequentialIDMap)
                    {
                        static std::atomic<int32_t> uniqueId = 0;
                        auto currentUniqueId = uniqueId.fetch_add(1, std::memory_order_relaxed) + 1;
                        generatedMangledName << "_generated_witness_uuid_" << currentUniqueId;
                        witnessTableMangledName = generatedMangledName.getUnownedSlice();
                    }

                    if (!linkage->mapMangledNameToRTTIObjectIndex.tryGetValue(
                            witnessTableMangledName,
                            seqID))
                    {
                        auto interfaceType =
                            cast<IRWitnessTableType>(inst->getDataType())->getConformanceType();
                        if (as<IRInterfaceType>(interfaceType))
                        {
                            auto interfaceLinkage =
                                interfaceType->findDecoration<IRLinkageDecoration>();
                            SLANG_ASSERT(
                                interfaceLinkage &&
                                "An interface type does not have a linkage,"
                                "but a witness table associated with it has one.");
                            auto interfaceName = interfaceLinkage->getMangledName();
                            auto idAllocator =
                                linkage->mapInterfaceMangledNameToSequentialIDCounters.tryGetValue(
                                    interfaceName);
                            if (!idAllocator)
                            {
                                linkage
                                    ->mapInterfaceMangledNameToSequentialIDCounters[interfaceName] =
                                    0;
                                idAllocator = linkage->mapInterfaceMangledNameToSequentialIDCounters
                                                  .tryGetValue(interfaceName);
                            }
                            if (auto explicitIDs =
                                    explicitIDsByInterface.tryGetValue(interfaceType))
                            {
                                while (explicitIDs->contains(UInt(*idAllocator)))
                                    ++(*idAllocator);
                            }
                            seqID = *idAllocator;
                            ++(*idAllocator);
                        }
                        else
                        {
                            // NoneWitness, has special ID of -1.
                            seqID = uint32_t(-1);
                        }
                        linkage->mapMangledNameToRTTIObjectIndex[witnessTableMangledName] = seqID;
                    }
                }

                // Add a decoration to the inst.
                IRBuilder builder(module);
                builder.setInsertBefore(inst);
                builder.addSequentialIDDecoration(inst, seqID);
            }
        }
    }

    void processModule()
    {
        ensureWitnessTableSequentialIDs();

        processInstsOfType<IRGetTagFromSequentialID>(
            kIROp_GetTagFromSequentialID,
            [&](IRGetTagFromSequentialID* inst) { return lowerGetTagFromSequentialID(inst); });

        processInstsOfType<IRGetSequentialIDFromTag>(
            kIROp_GetSequentialIDFromTag,
            [&](IRGetSequentialIDFromTag* inst) { return lowerGetSequentialIDFromTag(inst); });
    }

    Linkage* getLinkage() { return m_linkage; }

private:
    Linkage* m_linkage;
    DiagnosticSink* m_sink;
};

void lowerSequentialIDTagCasts(IRModule* module, Linkage* linkage, DiagnosticSink* sink)
{
    SequentialIDTagLoweringContext context(linkage, module, sink);
    context.processModule();
}

void lowerTagInsts(IRModule* module, DiagnosticSink* sink)
{
    SLANG_UNUSED(sink);
    TagOpsLoweringContext tagContext(module);
    tagContext.processModule();
}

// This context lowers `IRSetTagType` instructions, by replacing
// them with a suitable integer type.
struct TagTypeLoweringContext : public InstPassBase
{
    TagTypeLoweringContext(IRModule* module)
        : InstPassBase(module)
    {
    }

    void processModule()
    {
        processInstsOfType<IRSetTagType>(
            kIROp_SetTagType,
            [&](IRSetTagType* inst)
            {
                IRBuilder builder(inst->getModule());
                inst->replaceUsesWith(builder.getUIntType());
            });
    }
};

void lowerTagTypes(IRModule* module)
{
    TagTypeLoweringContext context(module);
    context.processModule();
}

// Extract the element type from a pointer-like data type.
// Handles both IRPtrTypeBase (regular pointers like Ptr<T>) and
// IRPointerLikeType (ConstantBuffer<T>, ParameterBlock<T>).
static IRType* getPointerElementType(IRType* ptrDataType)
{
    if (auto ptrType = as<IRPtrTypeBase>(ptrDataType))
        return ptrType->getValueType();
    if (auto pointerLikeType = as<IRPointerLikeType>(ptrDataType))
        return pointerLikeType->getElementType();
    return nullptr;
}

bool isEffectivelyComPtrType(IRType* type)
{
    if (!type)
        return false;
    if (type->findDecoration<IRComInterfaceDecoration>() || type->getOp() == kIROp_ComPtrType)
    {
        return true;
    }
    if (auto witnessTableType = as<IRWitnessTableTypeBase>(type))
    {
        return isComInterfaceType((IRType*)witnessTableType->getConformanceType());
    }
    if (auto ptrType = as<IRNativePtrType>(type))
    {
        auto valueType = ptrType->getValueType();
        return valueType->findDecoration<IRComInterfaceDecoration>() != nullptr;
    }

    return false;
}

// This context lowers `CastInterfaceToTaggedUnionPtr` by finding all `IRLoad` and
// `IRStore` uses of these insts, and upcasting the tagged-union
// tuple to the the interface-based tuple (of the loaded inst or before
// storing the val, as necessary)
//
struct TaggedUnionLoweringContext : public InstPassBase
{
    TaggedUnionLoweringContext(IRModule* module, DiagnosticSink* sink)
        : InstPassBase(module), sink(sink)
    {
    }

    DiagnosticSink* sink;

    // The function that maps the type ID of an object to the tag of its witness table, for
    // each set of witness tables of a class-only interface; see `emitGetTagOfObject`.
    Dictionary<IRSetBase*, IRFunc*> objectTagFuncs;

    // Return whether `tableSet` holds the witness tables of a class-only interface, so that a
    // tagged union over it is a reference to an instance of a class. A set never mixes the
    // tables of a class-only interface with those of another interface, because the two kinds of
    // interface have different values.
    bool isClassOnlyWitnessTableSet(IRSetBase* tableSet)
    {
        bool isClassOnly = false;
        bool isOrdinary = false;
        forEachInSet(
            module,
            tableSet,
            [&](IRInst* element)
            {
                auto table = as<IRWitnessTable>(element);
                if (!table)
                    return;
                if (isClassOnlyInterfaceType(table->getConformanceType()))
                    isClassOnly = true;
                else
                    isOrdinary = true;
            });
        SLANG_RELEASE_ASSERT(!(isClassOnly && isOrdinary));
        return isClassOnly;
    }

    // Emit code that computes the tag of type `tagType` for the object that `reference` refers
    // to: the tag of the witness table of the object's class, or the tag of `none` for a null
    // reference.
    //
    // A tagged union over the witness tables of a class-only interface stores no tag. Consider
    // `IShape s = flag ? (IShape)circle : rect;`: `s` is lowered to a single reference, and
    // each object records the type ID of its class, so we map that ID to the tag here.
    IRInst* emitGetTagOfObject(IRBuilder* builder, IRInst* reference, IRSetTagType* tagType)
    {
        auto tableSet = tagType->getSet();
        IRFunc* mappingFunc = nullptr;
        if (!objectTagFuncs.tryGetValue(tableSet, mappingFunc))
        {
            Dictionary<UInt, UInt> mapping;
            UInt defaultTag = 0;
            forEachInSet(
                module,
                tableSet,
                [&](IRInst* element)
                {
                    auto tag = builder->getUniqueID(element);
                    defaultTag = tag;
                    if (as<IRNoneWitnessTableElement>(element))
                    {
                        // The type ID of a null reference is zero.
                        mapping[0] = tag;
                        return;
                    }
                    auto classType = getReferencedClassDataType(
                        cast<IRWitnessTable>(element)->getConcreteType());
                    SLANG_RELEASE_ASSERT(classType);
                    mapping[builder->getUniqueID(classType)] = tag;
                });
            mappingFunc = createIntegerMappingFunc(module, mapping, defaultTag);
            objectTagFuncs.add(tableSet, mappingFunc);
        }

        auto typeID = builder->emitGetObjectTypeID(reference);
        return builder->emitCallInst(tagType, mappingFunc, 1, &typeID);
    }

    // Return whether `tableSet` holds nothing but the witness table of `none`.
    bool isNoneOnlyWitnessTableSet(IRWitnessTableSet* tableSet)
    {
        return tableSet->isSingleton() && as<IRNoneWitnessTableElement>(tableSet->getElement(0));
    }

    // Extract the required components from an interface-typed value
    // and create a tagged union tuple from the result.
    //
    IRInst* convertToTaggedUnion(
        IRBuilder* builder,
        IRInst* val,
        IRInst* interfaceType,
        IRInst* targetType,
        IRWitnessTableSet* witnessTableSet)
    {
        auto baseInterfaceValue = val;

        // A value of a class-only interface type and a tagged union over the classes that
        // implement the interface are both a single reference to the object. A tagged union that
        // can only be `none` was lowered to an empty placeholder instead, which holds nothing.
        if (isClassOnlyInterfaceType(interfaceType))
        {
            if (isNoneOnlyWitnessTableSet(witnessTableSet))
                return builder->emitDefaultConstruct((IRType*)targetType);
            return builder->emitCastObjectRef((IRType*)targetType, baseInterfaceValue);
        }

        // Singleton case: the tagged union was lowered directly to the element type.
        if (!as<IRTupleType>(targetType))
        {
            auto existentialVal = builder->emitExtractExistentialValue(
                (IRType*)builder->emitExtractExistentialType(baseInterfaceValue),
                baseInterfaceValue);
            return builder->emitReinterpret((IRType*)targetType, existentialVal);
        }

        auto witnessTable = builder->emitExtractExistentialWitnessTable(baseInterfaceValue);
        auto tableID = builder->emitGetSequentialIDInst(witnessTable);

        auto taggedUnionTupleType = cast<IRTupleType>(targetType);

        List<IRInst*> getTagOperands;
        getTagOperands.add(interfaceType);
        getTagOperands.add(tableID);
        auto tableTag = builder->emitIntrinsicInst(
            (IRType*)taggedUnionTupleType->getOperand(0),
            kIROp_GetTagFromSequentialID,
            getTagOperands.getCount(),
            getTagOperands.getBuffer());

        return builder->emitMakeTuple(
            {tableTag,
             builder->emitReinterpret(
                 (IRType*)taggedUnionTupleType->getOperand(1),
                 builder->emitExtractExistentialValue(
                     (IRType*)builder->emitExtractExistentialType(baseInterfaceValue),
                     baseInterfaceValue))});
    }

    // Extract the required components from a tagged union tuple,
    // and create the interface-typed value from the result by using
    // CreateExistentialObject.
    //
    IRInst* convertToInterface(
        IRBuilder* builder,
        IRInst* val,
        IRInst* interfaceType,
        IRInst* taggedUnionType,
        IRWitnessTableSet* witnessTableSet)
    {
        // The reverse of the class-only case of `convertToTaggedUnion`: `none` is the null
        // reference.
        if (isClassOnlyInterfaceType(interfaceType))
        {
            if (isNoneOnlyWitnessTableSet(witnessTableSet))
                return builder->getNullPtrValue((IRType*)interfaceType);
            return builder->emitCastObjectRef((IRType*)interfaceType, val);
        }

        // Singleton case: the tagged union was lowered directly to the element type.
        if (!as<IRTupleType>(taggedUnionType))
        {
            SLANG_ASSERT(witnessTableSet && witnessTableSet->isSingleton());
            auto witnessTable = witnessTableSet->getElement(0);
            auto seqID = builder->emitGetSequentialIDInst(witnessTable);
            IRInst* args[] = {seqID, val};
            return builder
                ->emitIntrinsicInst((IRType*)interfaceType, kIROp_CreateExistentialObject, 2, args);
        }

        // Do the reverse of `convertToTaggedUnion`.
        auto taggedUnionTupleType = cast<IRTupleType>(taggedUnionType);
        auto tableTag =
            builder->emitGetTupleElement((IRType*)taggedUnionTupleType->getOperand(0), val, 0);
        auto valuePart =
            builder->emitGetTupleElement((IRType*)taggedUnionTupleType->getOperand(1), val, 1);

        IRInst* getSeqIDOperands[] = {interfaceType, tableTag};
        auto tableSeqID = builder->emitIntrinsicInst(
            (IRType*)builder->getUIntType(),
            kIROp_GetSequentialIDFromTag,
            2,
            getSeqIDOperands);

        IRInst* getWitnessTableOperands[] = {tableSeqID, valuePart};
        auto existentialObject = builder->emitIntrinsicInst(
            (IRType*)interfaceType,
            kIROp_CreateExistentialObject,
            2,
            getWitnessTableOperands);

        return existentialObject;
    }

    void lowerCastInterfaceToTaggedUnionPtr(IRCastInterfaceToTaggedUnionPtr* inst)
    {
        auto witnessTableSet = as<IRWitnessTableSet>(inst->getWitnessTableSet());
        // `CastInterfaceToTaggedUnionPtr` is used to 'reinterpret' a pointer to an interface-typed
        // location into a tagged union type. Usually this is to avoid changing the type of the
        // base location because it is externally visible, and to avoid touching the external layout
        // of the interface type.
        //
        // To lower this, we won't actually change the pointer or the base location, but instead
        // rewrite all loads and stores out of this pointer by converting the existential into a
        // tagged union tuple.
        //
        // e.g.
        //
        //   let basePtr : PtrType(InterfaceType(I)) = /* ... */;
        //   let tuPtr : PtrType(TaggedUnionType(types, tables)) =
        //       CastInterfaceToTaggedUnionPtr(basePtr);
        //   let loadedVal : TaggedUnionType(...) = Load(tuPtr);
        //
        // becomes
        //
        //   let basePtr : PtrType(InterfaceType(I)) = /* ... */;
        //   let intermediateVal : InterfaceType(I) = Load(basePtr);
        //   let loadedTableID : TagType(tables) =
        //      GetTagFromSequentialID(
        //         InterfaceType(I),
        //         GetSequentialID(
        //           ExtractExistentialWitnessTable(intermediateVal)));
        //   let loadedVal : types = ExtractExistentialValue(intermediateVal);
        //   let loadedTuple : TupleType(TagType(tables), types) =
        //      MakeTuple(loadedTableID, loadedVal);
        //
        // The logic is similar for StructuredBufferLoad and RWStructuredBufferLoad,
        // but the operands structure is slightly different.
        //

        traverseUses(
            inst,
            [&](IRUse* use)
            {
                auto user = use->getUser();
                switch (user->getOp())
                {
                case kIROp_Load:
                    {
                        auto baseInterfacePtr = inst->getPtr();
                        auto baseInterfaceType = as<IRInterfaceType>(
                            getPointerElementType(baseInterfacePtr->getDataType()));
                        if (!baseInterfaceType)
                        {
                            SLANG_UNEXPECTED(
                                "CastInterfaceToTaggedUnionPtr load: pointer element is not an "
                                "interface type");
                        }

                        // Rewrite the load to use the original ptr and load
                        // an interface-typed object.
                        //
                        IRBuilder builder(module);
                        builder.setInsertAfter(user);
                        builder.replaceOperand(user->getOperands() + 0, baseInterfacePtr);
                        builder.replaceOperand(&user->typeUse, baseInterfaceType);

                        // Then, we'll rewrite it.
                        List<IRUse*> oldUses;
                        traverseUses(user, [&](IRUse* oldUse) { oldUses.add(oldUse); });

                        auto newVal = convertToTaggedUnion(
                            &builder,
                            user,
                            baseInterfaceType,
                            as<IRPtrTypeBase>(inst->getDataType())->getValueType(),
                            witnessTableSet);
                        for (auto oldUse : oldUses)
                        {
                            builder.replaceOperand(oldUse, newVal);
                        }
                        break;
                    }
                case kIROp_Store:
                    {
                        auto storeInst = cast<IRStore>(user);

                        auto baseInterfacePtr = inst->getPtr();
                        auto baseInterfaceType = as<IRInterfaceType>(
                            getPointerElementType(baseInterfacePtr->getDataType()));
                        if (!baseInterfaceType)
                        {
                            SLANG_UNEXPECTED(
                                "CastInterfaceToTaggedUnionPtr store: pointer element is not an "
                                "interface type");
                        }

                        // Rewrite the store to use the original ptr and store
                        // an interface type'd object.
                        //
                        IRBuilder builder(module);
                        builder.setInsertBefore(user);

                        auto newVal = convertToInterface(
                            &builder,
                            storeInst->getVal(),
                            baseInterfaceType,
                            as<IRPtrTypeBase>(inst->getDataType())->getValueType(),
                            witnessTableSet);

                        builder.replaceOperand(storeInst->getPtrUse(), baseInterfacePtr);
                        builder.replaceOperand(storeInst->getValUse(), newVal);
                        break;
                    }
                case kIROp_StructuredBufferLoad:
                case kIROp_RWStructuredBufferLoad:
                    {
                        auto baseInterfacePtr = inst->getPtr();
                        auto baseInterfaceType =
                            as<IRInterfaceType>((baseInterfacePtr->getDataType())->getOperand(0));

                        IRBuilder builder(module);
                        builder.setInsertAfter(user);
                        builder.replaceOperand(user->getOperands() + 0, baseInterfacePtr);
                        builder.replaceOperand(&user->typeUse, baseInterfaceType);

                        // Then, we'll rewrite it.
                        List<IRUse*> oldUses;
                        traverseUses(user, [&](IRUse* oldUse) { oldUses.add(oldUse); });

                        auto newVal = convertToTaggedUnion(
                            &builder,
                            user,
                            baseInterfaceType,
                            as<IRPtrTypeBase>(inst->getDataType())->getValueType(),
                            witnessTableSet);
                        for (auto oldUse : oldUses)
                        {
                            builder.replaceOperand(oldUse, newVal);
                        }
                        break;
                    }
                default:
                    SLANG_UNEXPECTED("Unexpected user of CastInterfaceToTaggedUnionPtr");
                }
            });

        SLANG_ASSERT(!inst->hasUses());
        inst->removeAndDeallocate();
    }

    IRType* lowerTaggedUnionType(IRTaggedUnionType* taggedUnion)
    {
        // Replace `TaggedUnionType(typeSet, tableSet)` with
        // `TupleType(SetTagType(tableSet), typeSet)`
        //
        // Unless the set has a single element, in which case we
        // replace it directly with the element type (no tuple wrapper).
        //

        IRBuilder builder(module);
        builder.setInsertInto(module);

        auto typeSet = builder.getUntaggedUnionType(taggedUnion->getTypeSet());
        auto tableSet = taggedUnion->getWitnessTableSet();

        if (taggedUnion->isSingleton())
        {
            auto elementType = (IRType*)taggedUnion->getTypeSet()->getElement(0);
            if (as<IRNoneTypeElement>(elementType))
            {
                IRBuilder emptyStructBuilder(module);
                return emptyStructBuilder.createStructType();
            }
            return elementType;
        }

        // A tagged union over the classes that implement a class-only interface is a reference
        // to an object and stores no tag, because the object records its class; see
        // `emitGetTagOfObject`.
        if (isClassOnlyWitnessTableSet(tableSet))
            return typeSet;

        // An ordinary interface holds a copy of a value in storage of a fixed size, which cannot
        // hold an object. The size calculation of that storage reports a class, but a union of
        // references to several classes alone gets no such storage: it becomes an `ObjectRef`,
        // which is how the value of a class-only interface is stored. We report the classes of
        // that union here instead.
        if (isSetOfClassRefs(taggedUnion->getTypeSet()) &&
            !tryGetSinglePayloadType(taggedUnion->getTypeSet()))
        {
            forEachInSet(
                module,
                taggedUnion->getTypeSet(),
                [&](IRInst* element)
                {
                    if (as<IRClassRefType>(element))
                    {
                        sink->diagnose(Diagnostics::TypeCannotBePackedIntoAnyValue{
                            .type = (IRType*)element,
                            .location = element->sourceLoc,
                        });
                    }
                });
        }

        return builder.getTupleType(
            List<IRType*>({(IRType*)builder.getSetTagType(tableSet), (IRType*)typeSet}));
    }

    bool lowerGetValueFromTaggedUnion(IRGetValueFromTaggedUnion* inst)
    {
        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        auto tupleVal = inst->getOperand(0);

        // Singleton case: the tagged union was lowered directly to the element type,
        // so GetValue is a no-op.
        if (!as<IRTupleType>(tupleVal->getDataType()))
        {
            inst->replaceUsesWith(tupleVal);
            inst->removeAndDeallocate();
            return true;
        }

        // We replace `GetValueFromTaggedUnion(taggedUnionVal)` with
        // `GetTupleElement(taggedUnionVal, 1)`
        //
        inst->replaceUsesWith(builder.emitGetTupleElement(
            (IRType*)as<IRTupleType>(tupleVal->getDataType())->getOperand(1),
            tupleVal,
            1));
        inst->removeAndDeallocate();
        return true;
    }

    bool lowerGetTagFromTaggedUnion(IRGetTagFromTaggedUnion* inst)
    {
        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        // Singleton case: the tag is a compile-time constant.
        auto tagType = cast<IRSetTagType>(inst->getDataType());
        if (tagType->isSingleton())
        {
            auto set = tagType->getSet();
            inst->replaceUsesWith(
                builder.emitGetTagOfElementInSet(inst->getDataType(), set->getElement(0), set));
            inst->removeAndDeallocate();
            return true;
        }

        // A tagged union over the witness tables of a class-only interface was lowered to a
        // reference to the object, which records its class.
        auto tupleVal = inst->getOperand(0);
        if (!as<IRTupleType>(tupleVal->getDataType()))
        {
            SLANG_RELEASE_ASSERT(isClassOnlyWitnessTableSet(tagType->getSet()));
            inst->replaceUsesWith(emitGetTagOfObject(&builder, tupleVal, tagType));
            inst->removeAndDeallocate();
            return true;
        }

        // We replace `GetTagFromTaggedUnion(taggedUnionVal)` with
        // `GetTupleElement(taggedUnionVal, 0)`
        //
        inst->replaceUsesWith(builder.emitGetTupleElement(
            (IRType*)as<IRTupleType>(tupleVal->getDataType())->getOperand(0),
            tupleVal,
            0));
        inst->removeAndDeallocate();
        return true;
    }

    bool lowerGetTypeTagFromTaggedUnion(IRGetTypeTagFromTaggedUnion* inst)
    {
        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        // Singleton case: the type tag is a compile-time constant.
        auto tagType = cast<IRSetTagType>(inst->getDataType());
        if (tagType->isSingleton())
        {
            auto set = tagType->getSet();
            inst->replaceUsesWith(
                builder.emitGetTagOfElementInSet(inst->getDataType(), set->getElement(0), set));
            inst->removeAndDeallocate();
            return true;
        }

        // `GetTypeTagFromTaggedUnion(taggedUnionVal)` is not expected to
        // appear after lowering, since we currently don't need the type tag
        // for anything.
        //
        // We'll replace it with a poison value so that any accidental uses will result in
        // an error later on.
        //
        inst->replaceUsesWith(builder.getPoison(inst->getDataType()));
        return true;
    }


    bool lowerMakeTaggedUnion(IRMakeTaggedUnion* inst)
    {
        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        // Singleton case: MakeTaggedUnion is a no-op, just use the value directly.
        if (!as<IRTupleType>(inst->getDataType()))
        {
            auto val = inst->getOperand(2);
            if (val->getDataType() != inst->getDataType())
                val = builder.emitReinterpret((IRType*)inst->getDataType(), val);
            inst->replaceUsesWith(val);
            inst->removeAndDeallocate();
            return true;
        }

        // We replace `MakeTaggedUnion(typeTag, witnessTableTag, val)` with `MakeTuple(tag, val)`
        //
        auto tuTupleType = cast<IRTupleType>(inst->getDataType());

        // The current lowering logic is only for bounded tagged unions (finite sets)
        SLANG_ASSERT(!as<IRSetTagType>(tuTupleType->getOperand(0))->getSet()->isUnbounded());

        auto typeTag = inst->getOperand(0);
        // We'll ignore the type tag, since the table is the only thing we need.
        // for the bounded case.
        SLANG_UNUSED(typeTag);

        auto witnessTableTag = inst->getOperand(1);
        auto val = inst->getOperand(2);
        inst->replaceUsesWith(
            builder.emitMakeTuple((IRType*)inst->getDataType(), {witnessTableTag, val}));
        inst->removeAndDeallocate();
        return true;
    }

    bool processModule()
    {
        // Lower all TaggedUnionType insts.
        // Singleton types are lowered directly to the element type.
        // Non-singleton types are lowered to tuples.
        //
        processInstsOfType<IRTaggedUnionType>(
            kIROp_TaggedUnionType,
            [&](IRTaggedUnionType* inst)
            {
                inst->replaceUsesWith(lowerTaggedUnionType(inst));
                inst->removeAndDeallocate();
            });

        bool hasChanges = false;
        processAllInsts(
            [&](IRInst* inst)
            {
                switch (inst->getOp())
                {
                case kIROp_GetTagFromTaggedUnion:
                    hasChanges |= lowerGetTagFromTaggedUnion(as<IRGetTagFromTaggedUnion>(inst));
                    break;
                case kIROp_GetTypeTagFromTaggedUnion:
                    hasChanges |=
                        lowerGetTypeTagFromTaggedUnion(as<IRGetTypeTagFromTaggedUnion>(inst));
                    break;
                case kIROp_GetValueFromTaggedUnion:
                    hasChanges |= lowerGetValueFromTaggedUnion(as<IRGetValueFromTaggedUnion>(inst));
                    break;
                case kIROp_MakeTaggedUnion:
                    hasChanges |= lowerMakeTaggedUnion(as<IRMakeTaggedUnion>(inst));
                    break;
                case kIROp_CastInterfaceToTaggedUnionPtr:
                    {
                        hasChanges = true;
                        lowerCastInterfaceToTaggedUnionPtr(
                            as<IRCastInterfaceToTaggedUnionPtr>(inst));
                    }
                    break;
                default:
                    break;
                }
            });

        return hasChanges;
    }
};

bool lowerTaggedUnionTypes(IRModule* module, DiagnosticSink* sink)
{
    TaggedUnionLoweringContext context(module, sink);
    return context.processModule();
}

// Convert `IsType` insts into an boolean equality check on the sequential IDs of the
// witness table operands.
//
void lowerIsTypeInsts(IRModule* module)
{
    InstPassBase pass(module);
    pass.processInstsOfType<IRIsType>(
        kIROp_IsType,
        [&](IRIsType* inst)
        {
            auto witnessTableType =
                as<IRWitnessTableTypeBase>(inst->getValueWitness()->getDataType());
            if (witnessTableType &&
                isComInterfaceType((IRType*)witnessTableType->getConformanceType()))
                return;
            IRBuilder builder(module);
            builder.setInsertBefore(inst);
            auto eqlInst = builder.emitEql(
                builder.emitGetSequentialIDInst(inst->getValueWitness()),
                builder.emitGetSequentialIDInst(inst->getTargetWitness()));
            inst->replaceUsesWith(eqlInst);
            inst->removeAndDeallocate();
        });
}

struct ExistentialLoweringContext : public InstPassBase
{
    TargetProgram* targetProgram;

    ExistentialLoweringContext(IRModule* module, TargetProgram* targetProgram)
        : InstPassBase(module), targetProgram(targetProgram)
    {
    }

    bool _canReplace(IRUse* use)
    {
        switch (use->getUser()->getOp())
        {
        case kIROp_WitnessTableIDType:
        case kIROp_WitnessTableType:
        case kIROp_RTTIPointerType:
        case kIROp_RTTIHandleType:
        case kIROp_ComPtrType:
        case kIROp_NativePtrType:
            {
                // Don't replace
                return false;
            }
        case kIROp_ThisType:
            {
                // Appears replacable.
                break;
            }
        case kIROp_PtrType:
            {
                // We can have ** and ComPtr<T>*.
                // If it's a pointer type it could be because it is a global.
                break;
            }
        default:
            break;
        }
        return true;
    }

    // Dynamic-dispatch handles are 64-bit values stored as a uint2 on all targets.
    // This avoids needing 64-bit integer support and keeps existential layouts
    // the same across targets.

    // Return the lowered IR type that carries a dynamic-dispatch handle: a `uint2`.
    IRType* getLoweredHandleType(IRBuilder& builder)
    {
        return builder.getVectorType(
            builder.getUIntType(),
            builder.getIntValue(builder.getIntType(), 2));
    }

    // Build a lowered handle value carrying the 32-bit `id` in its low bits, to
    // match getLoweredHandleType(): pack it into element 0 of a `uint2`
    // (element 1 = 0).
    IRInst* makeHandleFromID(IRBuilder& builder, IRInst* id)
    {
        IRInst* args[] = {id, builder.getIntValue(builder.getUIntType(), 0)};
        return builder.emitMakeVector(getLoweredHandleType(builder), 2, args);
    }

    // Read the 32-bit id back out of a lowered handle value produced by
    // makeHandleFromID(): extract element 0 of the `uint2`.
    IRInst* getIDFromHandle(IRBuilder& builder, IRInst* handle)
    {
        UInt index = 0;
        return builder.emitSwizzle(builder.getUIntType(), handle, 1, &index);
    }

    // Replace every WitnessTableID / RTTIHandle type with its lowered carrier.
    void lowerHandleTypes()
    {
        List<IRInst*> instsToRemove;
        for (auto inst : module->getGlobalInsts())
        {
            switch (inst->getOp())
            {
            case kIROp_WitnessTableIDType:
                if (isComInterfaceType((IRType*)inst->getOperand(0)))
                    continue;
                // fall through
            case kIROp_RTTIHandleType:
                {
                    IRBuilder builder(module);
                    builder.setInsertBefore(inst);
                    inst->replaceUsesWith(getLoweredHandleType(builder));
                    instsToRemove.add(inst);
                }
                break;
            }
        }
        for (auto inst : instsToRemove)
            inst->removeAndDeallocate();
    }

    IRInst* lowerInterfaceType(IRInst* interfaceType)
    {
        if (isComInterfaceType((IRType*)interfaceType))
            return (IRType*)interfaceType;

        IRBuilder builder(module);

        // A value of a class-only interface type is a reference to an object of a class that
        // the object itself records, so it needs neither a witness table nor an "any value".
        if (isClassOnlyInterfaceType(interfaceType))
            return builder.getObjectRefType();

        if (isBuiltin(interfaceType))
            return (IRType*)builder.getIntValue(builder.getIntType(), 0);

        // In the dynamic-dispatch case, a value of interface type
        // is going to be packed into the "any value" part of a tuple.
        // The size of the "any value" part depends on the interface
        // type (e.g., it might have an `[anyValueSize(8)]` attribute
        // indicating that 8 bytes needs to be reserved).
        //

        IRIntegerValue anyValueSize = 0;
        if (auto decor = interfaceType->findDecoration<IRAnyValueSizeDecoration>())
        {
            anyValueSize = decor->getSize();
        }

        auto anyValueType = builder.getAnyValueType(anyValueSize);
        auto witnessTableType = builder.getWitnessTableIDType((IRType*)interfaceType);
        auto rttiType = builder.getRTTIHandleType();

        // In the ordinary (dynamic) case, an existential type decomposes
        // into a tuple of:
        //
        //      (RTTI, witness table, any-value).
        //
        return builder.getTupleType(rttiType, witnessTableType, anyValueType);
    }

    IRInst* lowerBoundInterfaceType(IRBoundInterfaceType* boundInterfaceType)
    {
        // A bound interface type represents an existential together with
        // static knowledge that the value stored in the extistential has
        // a particular concrete type.
        //

        IRBuilder builder(module);

        auto payloadType = boundInterfaceType->getConcreteType();
        auto witnessTableType = builder.getWitnessTableIDType(
            (IRType*)as<IRWitnessTable>(boundInterfaceType->getWitnessTable())
                ->getConformanceType());
        auto rttiType = builder.getRTTIHandleType();
        auto interfaceType = boundInterfaceType->getInterfaceType();

        IRIntegerValue anyValueSize = 16;
        if (auto decor = interfaceType->findDecoration<IRAnyValueSizeDecoration>())
        {
            anyValueSize = decor->getSize();
        }

        auto anyValueType = builder.getAnyValueType(anyValueSize);

        // Because static specialization is being used (at least in part),
        // we do *not* have a guarantee that the `concreteType` is one
        // that can fit into the `anyValueSize` of the interface.
        //
        // We will use the IR layout logic to see if we can compute
        // a size for the type, which can lead to a few different outcomes:
        //
        // * If a size is computed successfully, and it is smaller than or
        //   equal to `anyValueSize`, then the concrete value will fit into
        //   the reserved area, and the layout will match the dynamic case.
        //
        // * If a size is computed successfully, and it is larger than
        //   `anyValueSize`, then the concrete value cannot fit into the
        //   reserved area, and it needs to be stored out-of-line.
        //
        // * If size cannot be computed, then that implies that the type
        //   includes non-ordinary data (e.g., a `Texture2D` on a D3D11
        //   target), and cannot possible fit into the reserved area
        //   (which consists of only uniform bytes). In this case, the
        //   value must be stored out-of-line.
        //
        IRSizeAndAlignment sizeAndAlignment;
        Result result = getNaturalSizeAndAlignment(
            targetProgram->getTargetReq(),
            payloadType,
            &sizeAndAlignment);
        if (SLANG_FAILED(result) || sizeAndAlignment.size > anyValueSize)
        {
            // In the case where static specialization mandateds out-of-line storage,
            // an existential type decomposes into a tuple of:
            //
            //      (RTTI, witness table, pseudo pointer, any-value)
            //
            return builder.getTupleType(
                rttiType,
                witnessTableType,
                builder.getPseudoPtrType(payloadType),
                anyValueType);
        }
        else
        {
            // Regular case (lower in the same way as unbound interface types)
            return builder.getTupleType(rttiType, witnessTableType, anyValueType);
        }
    }

    bool lowerExtractExistentialType(IRExtractExistentialType* inst)
    {
        // Replace with extraction of the type as a value from the existential tuple.
        //

        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        if (auto tupleType = as<IRTupleType>(inst->getOperand(0)->getDataType()))
        {
            inst->replaceUsesWith(builder.emitGetTupleElement(
                (IRType*)tupleType->getOperand(0),
                inst->getOperand(0),
                0));
            inst->removeAndDeallocate();
        }
        else if (isEffectivelyComPtrType((IRType*)inst->getOperand(0)->getDataType()))
        {
            inst->replaceUsesWith(inst->getOperand(0));
            inst->removeAndDeallocate();
        }
        return true;
    }

    bool lowerExtractExistentialWitnessTable(IRExtractExistentialWitnessTable* inst)
    {
        // Replace with extraction of the witness table identifier from the existential tuple.
        //

        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        if (auto tupleType = as<IRTupleType>(inst->getOperand(0)->getDataType()))
        {
            inst->replaceUsesWith(builder.emitGetTupleElement(
                (IRType*)tupleType->getOperand(1),
                inst->getOperand(0),
                1));
            inst->removeAndDeallocate();
            return true;
        }
        else if (isEffectivelyComPtrType((IRType*)inst->getOperand(0)->getDataType()))
        {
            inst->replaceUsesWith(inst->getOperand(0));
            inst->removeAndDeallocate();
            return true;
        }
        else
        {
            SLANG_UNEXPECTED("Unexpected type for ExtractExistentialWitnessTable operand");
        }
    }

    bool lowerGetValueFromBoundInterface(IRGetValueFromBoundInterface* inst)
    {
        // Replace with extraction of the value from the tagged-union tuple.
        //

        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        auto tupleType = as<IRTupleType>(inst->getOperand(0)->getDataType());
        auto element =
            builder.emitGetTupleElement((IRType*)tupleType->getOperand(2), inst->getOperand(0), 2);
        if (as<IRPseudoPtrType>(tupleType->getOperand(2)))
        {
            // The first case is when legacy static specialization
            // is applied, and the element is a "pseudo-pointer."
            //
            // Semantically, we should emit a (pseudo-)load from the pseudo-pointer
            // to go from `PseudoPtr<T>` to `T`.
            //
            // TODO: Actually introduce and emit a "psedudo-load" instruction
            // here. For right now we are just using the value directly and
            // downstream passes seem okay with it, but it isn't really
            // type-correct to be doing this.
            //
            inst->replaceUsesWith(element);
            inst->removeAndDeallocate();
            return true;
        }
        else
        {
            // The second case is when the dynamic-dispatch layout is
            // being used, and the element is an "any-value."
            //
            // In this case we need to emit an unpacking operation
            // to get from `AnyValue` to `T`.
            //
            inst->replaceUsesWith(builder.emitUnpackAnyValue(inst->getDataType(), element));
            inst->removeAndDeallocate();
            return true;
        }
    }

    bool lowerExtractExistentialValue(IRExtractExistentialValue* inst)
    {
        // Replace with extraction of the value payload from the existential tuple.
        //

        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        if (auto tupleType = as<IRTupleType>(inst->getOperand(0)->getDataType()))
        {
            inst->replaceUsesWith(builder.emitGetTupleElement(
                (IRType*)tupleType->getOperand(2),
                inst->getOperand(0),
                2));
            inst->removeAndDeallocate();
            return true;
        }
        else if (isEffectivelyComPtrType((IRType*)inst->getOperand(0)->getDataType()))
        {
            inst->replaceUsesWith(inst->getOperand(0));
            inst->removeAndDeallocate();
            return true;
        }
        else
        {
            SLANG_UNEXPECTED("Unexpected type for ExtractExistentialValue operand");
        }
    }

    bool lowerCreateExistentialObject(IRCreateExistentialObject* inst)
    {
        // Turn an instruction of the form `IRCreateExistentialObject(witnessTableID, value)`
        // into a `MakeTuple(rttiHandle, witnessTableIDHandle, reinterpret(targetValueType,
        // value))`, where the two handles are built by the handle helpers (the RTTI handle
        // is a zero placeholder; the witness handle carries the witness-table id).
        //

        IRBuilder builder(module);
        builder.setInsertAfter(inst);

        auto witnessTableID = inst->getOperand(0);
        auto value = inst->getOperand(1);

        // Build the RTTI and witness-table-ID handle values via the handle
        // helpers, so this site does not depend on the lowered representation.
        // The RTTI handle is a zero placeholder; the witness handle carries the
        // witness-table id in its low 32 bits.
        auto rttiHandle = makeHandleFromID(builder, builder.getIntValue(builder.getUIntType(), 0));
        auto witnessTableIDHandle = makeHandleFromID(builder, witnessTableID);

        // Get the target value type from the existential tuple type
        auto tupleType = as<IRTupleType>(inst->getDataType());
        auto targetValueType = (IRType*)tupleType->getOperand(2);

        // Reinterpret the value to the target type
        auto reinterpretedValue = builder.emitPackAnyValue(targetValueType, value);

        // Create the tuple
        auto tuple = builder.emitMakeTuple(
            inst->getDataType(),
            {rttiHandle, witnessTableIDHandle, reinterpretedValue});

        inst->replaceUsesWith(tuple);
        inst->removeAndDeallocate();
        return true;
    }

    bool processGetSequentialIDInst(IRGetSequentialID* inst)
    {
        // If the operand is a witness table, it has already been lowered to a witness
        // handle by lowerHandleTypes(); read the sequential id back out of it with
        // getIDFromHandle() (which knows the representation, so this site need not).
        //

        IRBuilder builder(module);
        builder.setInsertBefore(inst);

        if (auto table = as<IRWitnessTable>(inst->getRTTIOperand()))
        {
            auto seqDecoration = table->findDecoration<IRSequentialIDDecoration>();
            SLANG_ASSERT(seqDecoration && "Witness table missing SequentialID decoration");
            auto id = builder.getIntValue(builder.getUIntType(), seqDecoration->getSequentialID());
            inst->replaceUsesWith(id);
            inst->removeAndDeallocate();
            return true;
        }

        // The sequential id is the low 32 bits of the lowered witness handle; the
        // handle helper reads it back out without this site needing to know the
        // representation.
        auto id = getIDFromHandle(builder, inst->getRTTIOperand());
        inst->replaceUsesWith(id);
        inst->removeAndDeallocate();
        return true;
    }

    void processModule()
    {
        // Then, start lowering the remaining non-COM/non-Builtin interface types
        // At this point, we should only be dealing with public facing uses of
        // interface types, as all internal uses would have been rewritten
        // into known tagged-union types.
        //
        // These must lower into either a
        // TupleType(RTTI, witness table ID, AnyValue) for regular interface types or a
        // TupleType(RTTI, witness table ID, PseudoPtr, AnyValue) for bound interface types.
        //

        processInstsOfType<IRInterfaceType>(
            kIROp_InterfaceType,
            [&](IRInterfaceType* inst)
            {
                IRBuilder builder(module);
                builder.setInsertInto(module);
                if (auto loweredInterfaceType = lowerInterfaceType(inst))
                {
                    if (loweredInterfaceType != inst)
                    {

                        traverseUses(
                            inst,
                            [&](IRUse* use)
                            {
                                if (_canReplace(use))
                                    builder.replaceOperand(use, loweredInterfaceType);
                            });
                    }
                }
            });

        processInstsOfType<IRBoundInterfaceType>(
            kIROp_BoundInterfaceType,
            [&](IRBoundInterfaceType* inst)
            {
                IRBuilder builder(module);
                builder.setInsertInto(module);
                if (auto loweredBoundInterfaceType = lowerBoundInterfaceType(inst))
                {
                    if (loweredBoundInterfaceType != inst)
                    {
                        traverseUses(
                            inst,
                            [&](IRUse* use)
                            {
                                if (_canReplace(use))
                                    builder.replaceOperand(use, loweredBoundInterfaceType);
                            });
                    }
                }
            });

        // Replace any other uses with dummy value 0.
        // TODO: Ideally, we should replace it with OpPoison?
        {
            IRBuilder builder(module);
            builder.setInsertInto(module);
            auto dummyInterfaceObj = builder.getIntValue(builder.getIntType(), 0);
            processInstsOfType<IRInterfaceType>(
                kIROp_InterfaceType,
                [&](IRInterfaceType* inst)
                {
                    if (!isComInterfaceType((IRType*)inst))
                    {
                        inst->replaceUsesWith(dummyInterfaceObj);
                        inst->removeAndDeallocate();
                    }
                });
        }

        processAllInsts(
            [&](IRInst* inst)
            {
                switch (inst->getOp())
                {
                case kIROp_ExtractExistentialType:
                    lowerExtractExistentialType(cast<IRExtractExistentialType>(inst));
                    break;
                case kIROp_ExtractExistentialValue:
                    lowerExtractExistentialValue(cast<IRExtractExistentialValue>(inst));
                    break;
                case kIROp_ExtractExistentialWitnessTable:
                    lowerExtractExistentialWitnessTable(
                        cast<IRExtractExistentialWitnessTable>(inst));
                    break;
                case kIROp_CreateExistentialObject:
                    // Should have been removed during tagged-union lowering.
                    lowerCreateExistentialObject(cast<IRCreateExistentialObject>(inst));
                    break;
                case kIROp_GetValueFromBoundInterface:
                    lowerGetValueFromBoundInterface(cast<IRGetValueFromBoundInterface>(inst));
                    break;
                }
            });

        // A class-only interface type is an `ObjectRef` now, so a `castObjectRef` between such a
        // type and `ObjectRef` converts a type to itself.
        processInstsOfType<IRCastObjectRef>(
            kIROp_CastObjectRef,
            [&](IRCastObjectRef* inst)
            {
                auto reference = inst->getReference();
                if (inst->getDataType() != reference->getDataType())
                    return;
                inst->replaceUsesWith(reference);
                inst->removeAndDeallocate();
            });

        lowerIsTypeInsts(module);

        processInstsOfType<IRGetSequentialID>(
            kIROp_GetSequentialID,
            [&](IRGetSequentialID* inst) { return processGetSequentialIDInst(inst); });

        lowerHandleTypes();
    }
};

bool lowerExistentials(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
{
    SLANG_UNUSED(sink);
    ExistentialLoweringContext context(module, targetProgram);
    context.processModule();
    return true;
};


void reportDispatchLocation(
    IRModule* module,
    DiagnosticSink* sink,
    IRUse* use,
    IRWitnessTableSet* witnessTableSet)
{
    if (sink)
    {
        // Make a string out of all the dispatch table element's concrete type names.
        StringBuilder tableElementsStr;
        bool first = true;
        UInt count = 0;
        forEachInSet(
            module,
            witnessTableSet,
            [&](IRInst* table)
            {
                if (first)
                    first = false;
                else
                    tableElementsStr << ", ";
                auto concreteType = cast<IRWitnessTable>(table)->getConcreteType();
                printDiagnosticArg(tableElementsStr, concreteType);
                count++;
            });

        sink->diagnose(Diagnostics::DynamicDispatchCodeGeneratedHere{
            .count = (int64_t)count,
            .types = tableElementsStr.produceString(),
            .location = use->getUser()->sourceLoc});
    }
}

void reportSpecializedDispatchLocation(
    IRModule* module,
    DiagnosticSink* sink,
    IRUse* use,
    IRWitnessTableSet* witnessTableSet,
    List<IRInst*>& specArgs)
{
    if (sink)
    {
        // Make a string out of all the dispatch table element's concrete type names.
        StringBuilder tableElementsStr;
        bool first = true;
        UInt count = 0;
        forEachInSet(
            module,
            witnessTableSet,
            [&](IRInst* table)
            {
                if (first)
                    first = false;
                else
                    tableElementsStr << ", ";
                auto concreteType = cast<IRWitnessTable>(table)->getConcreteType();
                printDiagnosticArg(tableElementsStr, concreteType);
                count++;
            });

        // Make a string out of all specialization arguments.
        StringBuilder specArgsStr;
        first = true;
        for (auto arg : specArgs)
        {
            if (as<IRWitnessTable>(arg))
            {
                // Skip witness table args.
                continue;
            }

            if (first)
                first = false;
            else
                specArgsStr << ", ";

            printDiagnosticArg(specArgsStr, arg);
        }

        sink->diagnose(Diagnostics::SpecializedDynamicDispatchCodeGeneratedHere{
            .count = (int64_t)count,
            .types = tableElementsStr.produceString(),
            .specArgs = specArgsStr.produceString(),
            .location = use->getUser()->sourceLoc});
    }
}

}; // namespace Slang
