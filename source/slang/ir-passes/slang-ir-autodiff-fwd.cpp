// slang-ir-autodiff-fwd.cpp
#include "slang-ir-autodiff-fwd.h"

#include "slang-ir-addr-inst-elimination.h"
#include "slang-ir-autodiff.h"
#include "slang-ir-dce.h"
#include "slang-ir-eliminate-phis.h"
#include "slang-ir-init-local-var.h"
#include "slang-ir-inline.h"
#include "slang-ir-inst-pass-base.h"
#include "slang-ir-propagate-func-properties.h"
#include "slang-ir-single-return.h"
#include "slang-ir-ssa-simplification.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir-validate.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{


static void emitAnnotationsFromWitnessTable(
    DifferentiableTypeConformanceContext* context,
    IRBuilder* builder,
    IRInst* targetInst,
    IRInst* witnessTable)
{
    auto diffType = _lookupWitness(
        builder,
        witnessTable,
        context->sharedContext->differentialAssocTypeStructKey,
        builder->getTypeType());
    builder->addAnnotation(targetInst, AnnotationKind::DifferentialType, diffType);

    auto diffDZeroMethod = _lookupWitness(
        builder,
        witnessTable,
        context->sharedContext->zeroMethodStructKey,
        context->sharedContext->zeroMethodType);
    builder->addAnnotation(targetInst, AnnotationKind::DifferentialZero, diffDZeroMethod);

    auto diffDAddMethod = _lookupWitness(
        builder,
        witnessTable,
        context->sharedContext->addMethodStructKey,
        context->sharedContext->addMethodType);
    builder->addAnnotation(targetInst, AnnotationKind::DifferentialAdd, diffDAddMethod);

    auto diffPairType = builder->getDifferentialPairType((IRType*)targetInst, witnessTable);
    builder->addAnnotation(targetInst, AnnotationKind::DifferentialPairType, diffPairType);
}

static void maybeAddTypeAnnotationsForHigherOrderDiff(
    IRBuilder* builder,
    DifferentiableTypeConformanceContext* diffTypeContext,
    IRType* origType,
    IRType* diffType)
{
    if (as<IRTypePack>(diffType) || as<IRTypePack>(origType))
    {
        // Type packs are not supported for higher-order differentiation at the moment.
        return;
    }

    // Check if the diffType already has an annotation.
    if (!diffTypeContext->isDifferentiableType(diffType))
    {
        // TODO: lower the witness as a sepearate annotation rather than going through the pair.
        auto diffWitness = as<IRDifferentialPairType>(diffTypeContext->tryGetAssociationOfKind(
                                                          origType,
                                                          AnnotationKind::DifferentialPairType))
                               ->getWitness();
        if (as<IRStructKey>(diffWitness) || as<IRPoison>(diffWitness))
        {
            // Existential/interface differential pairs may carry a placeholder witness
            // instead of a usable IDifferentiable witness table. Higher-order autodiff
            // doesn't support synthesizing annotations from that representation yet.
            return;
        }

        // Differential : IDifferentiable
        auto diffWitnessDiffWitness = _lookupWitness(
            builder,
            diffWitness,
            diffTypeContext->sharedContext->differentialAssocTypeWitnessStructKey,
            builder->getWitnessTableType(
                diffTypeContext->sharedContext->differentiableInterfaceType));

        emitAnnotationsFromWitnessTable(diffTypeContext, builder, diffType, diffWitnessDiffWitness);
    }

    auto pairType = as<IRDifferentialPairType>(
        diffTypeContext->tryGetAssociationOfKind(origType, AnnotationKind::DifferentialPairType));
    if (pairType && !diffTypeContext->isDifferentiableType(pairType))
    {
        IRInst* args[] = {pairType};
        auto synWitnessTable = builder->emitIntrinsicInst(
            builder->getWitnessTableType(
                diffTypeContext->sharedContext->differentiableInterfaceType),
            kIROp_MakeIDifferentiableWitness,
            1,
            args);

        emitAnnotationsFromWitnessTable(diffTypeContext, builder, pairType, synWitnessTable);
    }
}


struct ForwardDiffTranslationContext
{
    // Stores the mapping of arbitrary 'R-value' instructions to instructions that represent
    // their differential values.
    Dictionary<IRInst*, IRInst*> instMapD;

    // Set of insts currently being translated. Used to avoid infinite loops.
    HashSet<IRInst*> instsInProgress;

    // Cloning environment to hold mapping from old to new copies for the primal
    // instructions.
    IRCloneEnv cloneEnv;

    // Diagnostic sink for error messages.
    DiagnosticSink* sink;

    AutoDiffSharedContext* autoDiffSharedContext;

    // Type conformance information.
    DifferentiableTypeConformanceContext diffTypeContext;

    // Pending values to write back to inout params at the end of the current function.
    OrderedDictionary<IRInst*, InstPair> mapInOutParamToWriteBackValue;

    // Signals the translater to use an IRTrivialForwardDifferentiate(func)
    // instruction for functions that are non-forward-differentiable, but
    // have a reverse-mode derivative defined.
    //
    // Normally, we just treat the call as non-differentiable, but this will
    // cause the reverse-mode differentiation step to skip the function as well
    //
    bool useTrivialFwdsForBwdDifferentiableFuncs = true;

    ForwardDiffTranslationContext(AutoDiffSharedContext* shared, DiagnosticSink* inSink)
        : autoDiffSharedContext(shared), diffTypeContext(shared), sink(inSink)
    {
        cloneEnv.squashChildrenMapping = true;
    }

    void enableReverseModeCompatibility()
    {
        useTrivialFwdsForBwdDifferentiableFuncs = true;

        // TODO: Any other flags that we need to generate a reverse-mode compatible
        // forward-mode derivative.
    }

    DiagnosticSink* getSink() { return sink; }

    IRFuncType* differentiateFunctionType(IRBuilder* builder, IRInst* func, IRFuncType* funcType)
    {
        SLANG_UNUSED(func);

        List<IRType*> newParameterTypes;
        IRType* diffReturnType;

        for (UIndex i = 0; i < funcType->getParamCount(); i++)
        {
            auto origType = funcType->getParamType(i);
            origType = (IRType*)findOrTranslatePrimalInst(builder, origType);
            if (auto diffPairType = diffTypeContext.tryGetDiffPairType(origType))
                newParameterTypes.add(diffPairType);
            else
                newParameterTypes.add(origType);
        }

        // Translate return type to a pair.
        // This will be void if the primal return type is non-differentiable.
        //
        auto origResultType =
            (IRType*)findOrTranslatePrimalInst(builder, funcType->getResultType());
        if (auto returnPairType = diffTypeContext.tryGetDiffPairType(origResultType))
            diffReturnType = returnPairType;
        else
            diffReturnType = origResultType;

        return builder->getFuncType(newParameterTypes, diffReturnType);
    }

    // Write each out/inout differential-pair parameter (its primal and differential slots,
    // recorded by translateFuncParam) back into the parameter at the current insert point.
    // For a trivial derivative pass zeroDifferentials = true: the call contributes no tangent,
    // so every output differential is forced to zero rather than threading the incoming one.
    void emitInOutParamWriteBacks(IRBuilder& builder, bool zeroDifferentials = false)
    {
        for (auto& writeBack : mapInOutParamToWriteBackValue)
        {
            auto param = writeBack.key;
            auto primalVal = builder.emitLoad(writeBack.value.primal);
            IRInst* valToStore = primalVal;
            if (writeBack.value.differential)
            {
                auto pairValType = cast<IRPtrTypeBase>(param->getFullType())->getValueType();
                auto diffVal = zeroDifferentials
                                   ? getDifferentialZeroOfType(&builder, primalVal->getDataType())
                                   : builder.emitLoad(writeBack.value.differential);
                diffTypeContext.markDiffTypeInst(&builder, diffVal, primalVal->getFullType());
                valToStore = emitMakeDiffPair(&builder, pairValType, primalVal, diffVal);
                diffTypeContext.markDiffPairTypeInst(&builder, valToStore, pairValType);
            }
            auto storeInst = builder.emitStore(param, valToStore);
            if (writeBack.value.differential)
                diffTypeContext.markDiffPairTypeInst(
                    &builder,
                    storeInst,
                    valToStore->getFullType());
        }
    }

    void generateTrivialFwdDiffFunc(IRFunc* primalFunc, IRFunc* diffFunc)
    {
        IRBuilder builder(diffFunc);
        builder.setInsertInto(diffFunc);
        auto block = builder.emitBlock();
        builder.markInstAsMixedDifferential(block);

        // Build the trivial forward derivative: the real primal f(x) paired with a zero
        // differential. The primal must be evaluated, not default-constructed — a zero primal
        // poisons the chain rule, silently killing every derivative taken through this call.
        mapInOutParamToWriteBackValue.clear();
        List<IRInst*> primalArgs;
        for (auto param : primalFunc->getParams())
            primalArgs.add(translateFuncParam(&builder, param, param->getFullType()).primal);

        auto primalCall = builder.emitCallInst(primalFunc->getResultType(), primalFunc, primalArgs);
        builder.markInstAsPrimal(primalCall);

        emitInOutParamWriteBacks(builder, /* zeroDifferentials */ true);

        auto resultType = diffFunc->getResultType();
        if (as<IRVoidType>(resultType))
        {
            builder.markInstAsPrimal(builder.emitReturn());
        }
        else if (isRelevantDifferentialPair(resultType))
        {
            auto pairType = as<IRDifferentialPairTypeBase>(resultType);
            auto diff = getDifferentialZeroOfType(&builder, pairType->getValueType());
            builder.markInstAsDifferential(diff, primalCall->getDataType());
            auto val = builder.emitMakeDifferentialPair(pairType, primalCall, diff);
            builder.markInstAsMixedDifferential(val);
            builder.markInstAsMixedDifferential(builder.emitReturn(val));
        }
        else
        {
            builder.markInstAsPrimal(builder.emitReturn(primalCall));
        }
    }

    // Returns "d<var-name>" to use as a name hint for variables and parameters.
    // If no primal name is available, returns a blank string.
    //
    String getDiffVarName(IRInst* origVar)
    {
        if (auto namehintDecoration = origVar->findDecoration<IRNameHintDecoration>())
        {
            return ("d" + String(namehintDecoration->getName()));
        }

        return String("");
    }

    // Helper to emit a MakeDifferentialPair that handles TypePack types.
    // When pairType is a TypePack (of pair types), this extracts each element from the
    // primal and differential value packs, makes individual pairs, and repacks them.
    //
    IRInst* emitMakeDiffPair(IRBuilder* builder, IRType* pairType, IRInst* primal, IRInst* diff)
    {
        if (auto typePack = as<IRTypePack>(pairType))
        {
            auto elemCount = typePack->getOperandCount();

            bool isMixedDifferential = false;
            List<IRInst*> pairElements;
            for (UInt i = 0; i < elemCount; i++)
            {
                auto elemPairType = (IRType*)typePack->getOperand(i);
                auto elemPrimal = builder->emitElementExtract(primal, (IRIntegerValue)i);
                auto elemDiff = builder->emitElementExtract(diff, (IRIntegerValue)i);
                auto elemPair = emitMakeDiffPair(builder, elemPairType, elemPrimal, elemDiff);

                if (as<IRDifferentialPairType>(elemPairType))
                    isMixedDifferential = true;

                pairElements.add(elemPair);
            }

            auto diffPairPackResult = builder->emitMakeValuePack(
                pairType,
                (UInt)pairElements.getCount(),
                pairElements.getBuffer());

            // TODO: Can TypePack be nested? If so, we
            // can't rely on just testing the element types directly.
            //
            if (isMixedDifferential)
                builder->markInstAsMixedDifferential(diffPairPackResult, pairType);
            else
                builder->markInstAsPrimal(diffPairPackResult);

            return diffPairPackResult;
        }

        auto diffPairResult = builder->emitMakeDifferentialPair(pairType, primal, diff);

        if (as<IRDifferentialPairType>(pairType))
            builder->markInstAsMixedDifferential(diffPairResult, pairType);
        else if (as<IRDifferentialPtrPairType>(pairType))
            builder->markInstAsPrimal(diffPairResult);
        else
        {
            SLANG_UNEXPECTED("unexpected pair type");
        }

        return diffPairResult;
    }

    InstPair translateUndefined(IRBuilder* builder, IRInst* origInst)
    {
        auto primalVal = maybeCloneForPrimalInst(builder, origInst);

        if (IRType* const diffType = differentiateType(builder, origInst->getFullType()); diffType)
        {
            // A synthesized constructor for an empty pointer-differentiable closure can return
            // Undefined: there are no fields to initialize. Pointer differentials carry handles,
            // so an undefined handle stays undefined instead of requesting a value-type dzero.
            if (diffTypeContext.isDifferentiablePtrType(origInst->getFullType()))
            {
                return InstPair(
                    primalVal,
                    builder->emitIntrinsicInst(diffType, origInst->getOp(), 0, nullptr));
            }

            auto dzero = getDifferentialZeroOfType(builder, origInst->getFullType());
            if (dzero)
            {
                return InstPair(primalVal, dzero);
            }
        }
        return InstPair(primalVal, nullptr);
    }

    InstPair translateReinterpret(IRBuilder* builder, IRInst* origInst)
    {
        auto primalVal = maybeCloneForPrimalInst(builder, origInst);

        IRInst* diffVal = nullptr;

        if (IRType* const diffType = differentiateType(builder, origInst->getFullType()))
        {
            if (auto diffOperand = findOrTranslateDiffInst(builder, origInst->getOperand(0)))
            {
                diffVal = builder->emitReinterpret(diffType, diffOperand);
            }
        }

        return InstPair(primalVal, diffVal);
    }


    InstPair translateAnnotation(IRBuilder* builder, IRInst* origInst)
    {
        auto primalAnnotation = as<IRAnnotation>(maybeCloneForPrimalInst(builder, origInst));

        builder->markInstAsPrimal(primalAnnotation);

        return InstPair(primalAnnotation, nullptr);
    }

    InstPair translateVar(IRBuilder* builder, IRVar* origVar)
    {
        if (IRType* diffType = differentiateType(builder, origVar->getDataType()->getValueType()))
        {
            IRVar* diffVar = builder->emitVar(diffType);
            SLANG_ASSERT(diffVar);

            auto diffNameHint = getDiffVarName(origVar);
            if (diffNameHint.getLength() > 0)
                builder->addNameHintDecoration(diffVar, diffNameHint.getUnownedSlice());

            return InstPair(maybeCloneForPrimalInst(builder, origVar), diffVar);
        }
        return InstPair(maybeCloneForPrimalInst(builder, origVar), nullptr);
    }

    InstPair translateBinaryArith(IRBuilder* builder, IRInst* origArith)
    {
        SLANG_ASSERT(origArith->getOperandCount() == 2);

        IRInst* primalArith = maybeCloneForPrimalInst(builder, origArith);

        auto origLeft = origArith->getOperand(0);
        auto origRight = origArith->getOperand(1);

        auto primalLeft = findOrTranslatePrimalInst(builder, origLeft);
        auto primalRight = findOrTranslatePrimalInst(builder, origRight);

        auto diffLeft = findOrTranslateDiffInst(builder, origLeft);
        auto diffRight = findOrTranslateDiffInst(builder, origRight);


        if (diffLeft || diffRight)
        {
            diffLeft =
                diffLeft ? diffLeft : getDifferentialZeroOfType(builder, primalLeft->getDataType());

            bool diffRightIsZero = (diffRight == nullptr);
            diffRight = diffRight ? diffRight
                                  : getDifferentialZeroOfType(builder, primalRight->getDataType());
            diffRightIsZero = diffRightIsZero || isZero(diffRight);

            auto resultType = primalArith->getDataType();
            auto origResultType = origArith->getDataType();
            auto diffType = (IRType*)differentiateType(builder, origResultType);

            switch (origArith->getOp())
            {
            case kIROp_Add:
                {
                    auto diffAdd = builder->emitAdd(diffType, diffLeft, diffRight);
                    builder->markInstAsDifferential(diffAdd, resultType);

                    return InstPair(primalArith, diffAdd);
                }

            case kIROp_Mul:
                {
                    auto diffLeftTimesRight = builder->emitMul(diffType, diffLeft, primalRight);
                    auto diffRightTimesLeft = builder->emitMul(diffType, diffRight, primalLeft);
                    builder->markInstAsDifferential(diffLeftTimesRight, resultType);
                    builder->markInstAsDifferential(diffRightTimesLeft, resultType);

                    auto diffAdd =
                        builder->emitAdd(diffType, diffLeftTimesRight, diffRightTimesLeft);
                    builder->markInstAsDifferential(diffAdd, resultType);

                    return InstPair(primalArith, diffAdd);
                }

            case kIROp_Sub:
                {
                    auto diffSub = builder->emitSub(diffType, diffLeft, diffRight);
                    builder->markInstAsDifferential(diffSub, resultType);

                    return InstPair(primalArith, diffSub);
                }
            case kIROp_Div:
                {
                    if (diffRightIsZero)
                    {
                        // Special case the dRight = 0 case here since it would be difficult
                        // to optimize out in the future.
                        IRInst* diff = nullptr;
                        if (auto constant = as<IRFloatLit>(primalRight))
                        {
                            diff = builder->emitMul(
                                diffType,
                                diffLeft,
                                builder->getFloatValue(
                                    constant->getDataType(),
                                    1.0 / constant->getValue()));
                            builder->markInstAsDifferential(diff, resultType);
                        }
                        else
                        {
                            diff = builder->emitDiv(diffType, diffLeft, primalRight);
                            builder->markInstAsDifferential(diff, resultType);
                        }
                        return InstPair(primalArith, diff);
                    }
                    else
                    {
                        auto diffLeftTimesRight = builder->emitMul(diffType, diffLeft, primalRight);
                        builder->markInstAsDifferential(diffLeftTimesRight, resultType);

                        auto diffRightTimesLeft = builder->emitMul(diffType, primalLeft, diffRight);
                        builder->markInstAsDifferential(diffRightTimesLeft, resultType);

                        auto diffSub =
                            builder->emitSub(diffType, diffLeftTimesRight, diffRightTimesLeft);
                        builder->markInstAsDifferential(diffSub, resultType);

                        auto diffMul =
                            builder->emitMul(primalRight->getFullType(), primalRight, primalRight);
                        builder->markInstAsPrimal(diffMul);

                        auto diffDiv = builder->emitDiv(diffType, diffSub, diffMul);
                        builder->markInstAsDifferential(diffDiv, resultType);

                        return InstPair(primalArith, diffDiv);
                    }
                }
            default:
                getSink()->diagnose(
                    Diagnostics::InternalCompilerError{.location = origArith->sourceLoc});
            }
        }

        return InstPair(primalArith, nullptr);
    }

    InstPair translateBinaryLogic(IRBuilder* builder, IRInst* origLogic)
    {
        SLANG_ASSERT(origLogic->getOperandCount() == 2);

        // Boolean operations are not differentiable. For the linearization
        // pass, we do not need to do anything but copy them over to the ne
        // function.
        auto primalLogic = maybeCloneForPrimalInst(builder, origLogic);
        return InstPair(primalLogic, nullptr);
    }

    InstPair translateSelect(IRBuilder* builder, IRInst* origSelect)
    {
        auto primalCondition = lookupPrimalInst(builder, origSelect->getOperand(0));

        auto origLeft = origSelect->getOperand(1);
        auto origRight = origSelect->getOperand(2);

        auto primalLeft = findOrTranslatePrimalInst(builder, origLeft);
        auto primalRight = findOrTranslatePrimalInst(builder, origRight);

        auto diffLeft = findOrTranslateDiffInst(builder, origLeft);
        auto diffRight = findOrTranslateDiffInst(builder, origRight);

        auto primalSelect = maybeCloneForPrimalInst(builder, origSelect);

        // If both sides have no differential, skip
        if (diffLeft || diffRight)
        {
            diffLeft =
                diffLeft ? diffLeft : getDifferentialZeroOfType(builder, primalLeft->getDataType());
            diffRight = diffRight ? diffRight
                                  : getDifferentialZeroOfType(builder, primalRight->getDataType());

            auto diffType = differentiateType(builder, origSelect->getDataType());

            return InstPair(
                primalSelect,
                builder->emitIntrinsicInst(
                    diffType,
                    kIROp_Select,
                    3,
                    List<IRInst*>(primalCondition, diffLeft, diffRight).getBuffer()));
        }

        return InstPair(primalSelect, nullptr);
    }

    InstPair translateLoad(IRBuilder* builder, IRLoad* origLoad)
    {
        auto origPtr = origLoad->getPtr();
        auto primalPtr = lookupPrimalInst(builder, origPtr, nullptr);

        // Use the existing primal/differential storage mapping before interpreting a pair type.
        // Consider this example:
        //
        //   [Differentiable] void square(float x, out float y) { y = x * x; }
        //   [Differentiable] float derivative(float x)
        //   {
        //       DifferentialPair<float> y;
        //       fwd_diff(square)(diffPair(x, 1.0), y);
        //       return y.d;
        //   }
        //
        // When differentiating derivative, translateVar creates separate primal and differential
        // storage for y, both holding complete pairs. Load both values so that translating y.d
        // can extract the differential field from each. Unwrapping the primal load here would
        // discard a pair level and leave translateDifferentialPairGetElement accessing a scalar.
        if (auto diffPtr = lookupDiffInst(origPtr, nullptr))
        {
            auto primalLoad = maybeCloneForPrimalInst(builder, origLoad);
            return InstPair(primalLoad, builder->emitLoad(diffPtr));
        }

        if (auto primalPtrType = as<IRPtrTypeBase>(primalPtr->getFullType()))
        {
            if (auto diffPairType = as<IRDifferentialPairType>(primalPtrType->getValueType()))
            {
                // Special case load from an `out` param, which will not have corresponding `diff`
                // and `primal` insts yet.

                // TODO: Could we move this load to _after_ DifferentialPairGetPrimal,
                // and DifferentialPairGetDifferential?
                //
                auto load = builder->emitLoad(primalPtr);
                builder->markInstAsMixedDifferential(load, diffPairType);

                auto primalElement = builder->emitDifferentialPairGetPrimal(load);
                auto diffElement = builder->emitDifferentialPairGetDifferential(
                    (IRType*)diffTypeContext.getDiffTypeFromPairType(builder, diffPairType),
                    load);
                return InstPair(primalElement, diffElement);
            }
            else if (
                auto diffPtrPairType = as<IRDifferentialPtrPairType>(primalPtrType->getValueType()))
            {
                auto load = builder->emitLoad(primalPtr);
                builder->markInstAsPrimal(load);

                auto primalElement = builder->emitDifferentialPtrPairGetPrimal(load);
                auto diffElement = builder->emitDifferentialPtrPairGetDifferential(
                    (IRType*)diffTypeContext.getDiffTypeFromPairType(builder, diffPtrPairType),
                    load);
                builder->markInstAsPrimal(primalElement);
                builder->markInstAsPrimal(diffElement);
                return InstPair(primalElement, diffElement);
            }
        }

        return InstPair(maybeCloneForPrimalInst(builder, origLoad), nullptr);
    }

    InstPair translateStore(IRBuilder* builder, IRStore* origStore)
    {
        IRInst* origStoreLocation = origStore->getPtr();
        IRInst* origStoreVal = origStore->getVal();
        auto primalStoreLocation = lookupPrimalInst(builder, origStoreLocation, nullptr);
        auto diffStoreLocation = lookupDiffInst(origStoreLocation, nullptr);
        auto primalStoreVal = lookupPrimalInst(builder, origStoreVal, nullptr);
        auto diffStoreVal = lookupDiffInst(origStoreVal, nullptr);

        if (!diffStoreLocation)
        {
            auto primalLocationPtrType = as<IRPtrTypeBase>(primalStoreLocation->getDataType());
            if (auto diffPairType =
                    as<IRDifferentialPairType>(primalLocationPtrType->getValueType()))
            {
                auto valToStore =
                    emitMakeDiffPair(builder, diffPairType, primalStoreVal, diffStoreVal);
                builder->markInstAsMixedDifferential(diffStoreVal, diffPairType);

                auto store = builder->emitStore(primalStoreLocation, valToStore);
                builder->markInstAsMixedDifferential(store, diffPairType);

                return InstPair(store, nullptr);
            }
            else if (
                auto diffRefPairType =
                    as<IRDifferentialPtrPairType>(primalLocationPtrType->getValueType()))
            {
                auto valToStore = builder->emitMakeDifferentialPtrPair(
                    diffRefPairType,
                    primalStoreVal,
                    diffStoreVal);
                builder->markInstAsPrimal(valToStore);

                auto store = builder->emitStore(primalStoreLocation, valToStore);
                builder->markInstAsPrimal(store);

                return InstPair(store, nullptr);
            }
        }

        auto primalStore = maybeCloneForPrimalInst(builder, origStore);

        IRInst* diffStore = nullptr;

        // If the stored value has a differential version,
        // emit a store instruction for the differential parameter.
        // Otherwise, emit nothing since there's nothing to load.
        //
        if (diffStoreLocation && diffStoreVal)
        {
            // Default case, storing the entire type (and not a member)
            diffStore = as<IRStore>(builder->emitStore(diffStoreLocation, diffStoreVal));
            diffTypeContext.markDiffTypeInst(builder, diffStore, primalStoreVal->getDataType());
            return InstPair(primalStore, diffStore);
        }

        return InstPair(primalStore, nullptr);
    }

    InstPair translateMakeCoopVectorConstruct(
        IRBuilder* builder,
        IRInst* origConstruct,
        IRInst* primalConstruct,
        IRType* primalConstructType)
    {
        // The CoopVec value-pack constructor can be simplified to direct MakeCoopVector before AD
        // runs. Recursively request each scalar operand's differential so the flattened constructor
        // still carries tangents back to its original arguments.
        if (auto diffConstructType = differentiateType(builder, primalConstructType))
        {
            List<IRInst*> diffOperands;
            bool allVoid = true;

            for (UIndex ii = 0; ii < origConstruct->getOperandCount(); ii++)
            {
                auto operand = origConstruct->getOperand(ii);
                if (auto diffInst = findOrTranslateDiffInst(builder, operand))
                {
                    diffOperands.add(diffInst);
                    if (diffInst->getOp() != kIROp_VoidLit)
                        allVoid = false;
                }
                else if (auto operandDiffType = differentiateType(builder, operand->getDataType());
                         operandDiffType)
                {
                    // Missing differentials for differentiable operands are constants with zero
                    // tangent, matching the generic construct fallback behavior.
                    auto operandDataType =
                        (IRType*)findOrTranslatePrimalInst(builder, operand->getDataType());
                    diffOperands.add(getDifferentialZeroOfType(builder, operandDataType));
                    allVoid = false;
                }
                else
                {
                    diffOperands.add(builder->getVoidValue());
                }
            }

            if (allVoid)
                return InstPair(primalConstruct, nullptr);

            return InstPair(
                primalConstruct,
                builder->emitIntrinsicInst(
                    diffConstructType,
                    origConstruct->getOp(),
                    diffOperands.getCount(),
                    diffOperands.getBuffer()));
        }

        return InstPair(primalConstruct, nullptr);
    }

    InstPair translateMakeCoopVectorFromValuePackConstruct(
        IRBuilder* builder,
        IRInst* origConstruct,
        IRInst* primalConstruct,
        IRType* primalConstructType)
    {
        // A specialized variadic CoopVec constructor lowers to a value pack feeding this intrinsic.
        // Synthesize the tangent pack element-by-element so the constructor derivative stays
        // connected to the original scalar arguments.
        if (auto diffConstructType = differentiateType(builder, primalConstructType))
        {
            auto primalPack = origConstruct->getOperand(0);
            IRInst* diffPack = nullptr;

            if (auto makePack = as<IRMakeValuePack>(primalPack))
            {
                // Always rebuild a concrete value-pack tangent from the element tangents. The pack
                // itself may already have a conservative zero differential from generic construct
                // translation, but the CoopVec constructor needs the scalar links.
                List<IRInst*> diffElements;
                List<IRType*> diffElementTypes;

                for (UInt ii = 0; ii < makePack->getOperandCount(); ii++)
                {
                    auto primalElement = makePack->getOperand(ii);
                    IRInst* diffElement = findOrTranslateDiffInst(builder, primalElement);
                    IRType* diffElementType = nullptr;

                    if (diffElement)
                    {
                        diffElementType = (IRType*)diffElement->getDataType();
                    }
                    else if (
                        auto translatedElementDiffType =
                            differentiateType(builder, primalElement->getDataType()))
                    {
                        // Missing element differentials still contribute a typed zero, matching the
                        // generic construct translation behavior.
                        diffElement =
                            getDifferentialZeroOfType(builder, primalElement->getDataType());
                        diffElementType = translatedElementDiffType;
                    }
                    else
                    {
                        return InstPair(primalConstruct, nullptr);
                    }

                    diffElements.add(diffElement);
                    diffElementTypes.add(diffElementType);
                }

                auto diffPackType = builder->getTypePack(
                    (UInt)diffElementTypes.getCount(),
                    diffElementTypes.getBuffer());
                diffPack = builder->emitMakeValuePack(
                    diffPackType,
                    (UInt)diffElements.getCount(),
                    diffElements.getBuffer());
                diffTypeContext.markDiffTypeInst(
                    builder,
                    diffPack,
                    (IRType*)primalPack->getDataType());
            }
            else
            {
                // Non-literal packs still use the normal differential mapping because there are no
                // visible scalar operands to reconnect here.
                diffPack = findOrTranslateDiffInst(builder, primalPack);
            }

            if (diffPack)
            {
                return InstPair(
                    primalConstruct,
                    builder->emitIntrinsicInst(
                        diffConstructType,
                        origConstruct->getOp(),
                        1,
                        &diffPack));
            }
        }

        return InstPair(primalConstruct, nullptr);
    }

    // Since int/float literals are sometimes nested inside an IRConstructor
    // instruction, we check to make sure that the nested instr is a constant
    // and then return nullptr. Literals do not need to be differentiated.
    //
    InstPair translateConstruct(IRBuilder* builder, IRInst* origConstruct)
    {
        IRInst* primalConstruct = maybeCloneForPrimalInst(builder, origConstruct);

        // Check if the output type can be differentiated. If it cannot be
        // differentiated, don't differentiate the inst
        //
        auto primalConstructType =
            (IRType*)findOrTranslatePrimalInst(builder, origConstruct->getDataType());

        if (origConstruct->getOp() == kIROp_MakeCoopVector)
            return translateMakeCoopVectorConstruct(
                builder,
                origConstruct,
                primalConstruct,
                primalConstructType);

        if (origConstruct->getOp() == kIROp_MakeCoopVectorFromValuePack)
            return translateMakeCoopVectorFromValuePackConstruct(
                builder,
                origConstruct,
                primalConstruct,
                primalConstructType);

        // TODO: Need to update this to generate derivatives on a per-key basis
        if (auto diffConstructType = differentiateType(builder, primalConstructType))
        {
            UCount operandCount = origConstruct->getOperandCount();

            List<IRInst*> diffOperands;
            for (UIndex ii = 0; ii < operandCount; ii++)
            {
                // If the operand has a differential version, replace the original with
                // the differential. Otherwise, use a zero.
                //
                if (auto diffInst = lookupDiffInst(origConstruct->getOperand(ii), nullptr))
                    diffOperands.add(diffInst);
                else
                {
                    auto operandDataType = origConstruct->getOperand(ii)->getDataType();
                    if (const auto diffOperandType = differentiateType(builder, operandDataType);
                        diffOperandType)
                    {
                        operandDataType =
                            (IRType*)findOrTranslatePrimalInst(builder, operandDataType);
                        diffOperands.add(getDifferentialZeroOfType(builder, operandDataType));
                    }
                    else
                    {
                        diffOperands.add(builder->getVoidValue());
                    }
                }
            }

            // If all diff operands are VoidLit (all operands are non-differentiable),
            // the differential of the entire construct is also non-differentiable.
            // Return nullptr instead of creating a construct with VoidLit operands
            // that would have mismatched types (e.g. MakeVectorFromScalar(void_constant)
            // with a float3 result type).
            {
                bool allVoid = true;
                for (auto op : diffOperands)
                {
                    if (op->getOp() != kIROp_VoidLit)
                    {
                        allVoid = false;
                        break;
                    }
                }
                if (allVoid)
                    return InstPair(primalConstruct, nullptr);
            }

            return InstPair(
                primalConstruct,
                builder->emitIntrinsicInst(
                    diffConstructType,
                    origConstruct->getOp(),
                    diffOperands.getCount(),
                    diffOperands.getBuffer()));
        }
        else
        {
            return InstPair(primalConstruct, nullptr);
        }
    }

    InstPair translateMakeStruct(IRBuilder* builder, IRInst* origMakeStruct)
    {
        IRInst* primalMakeStruct = maybeCloneForPrimalInst(builder, origMakeStruct);

        // Check if the output type can be differentiated. If it cannot be
        // differentiated, don't differentiate the inst
        //
        auto primalStructType =
            (IRType*)findOrTranslatePrimalInst(builder, origMakeStruct->getDataType());
        if (auto diffStructType = differentiateType(builder, primalStructType))
        {
            auto primalStruct = as<IRStructType>(getResolvedInstForDecorations(primalStructType));
            SLANG_RELEASE_ASSERT(primalStruct);

            List<IRInst*> diffOperands;
            UIndex ii = 0;
            for (auto field : primalStruct->getFields())
            {
                SLANG_RELEASE_ASSERT(ii < origMakeStruct->getOperandCount());

                // If this field is not differentiable, skip the operand.
                if (!field->getKey()->findDecoration<IRDerivativeMemberDecoration>())
                {
                    ii++;
                    continue;
                }

                // If the operand has a differential version, replace the original with
                // the differential. Otherwise, use a zero.
                //
                if (auto diffInst = lookupDiffInst(origMakeStruct->getOperand(ii), nullptr))
                {
                    diffOperands.add(diffInst);
                }
                else
                {
                    auto operandDataType = origMakeStruct->getOperand(ii)->getDataType();
                    auto diffOperandType = differentiateType(builder, operandDataType);

                    if (diffOperandType)
                    {
                        operandDataType =
                            (IRType*)findOrTranslatePrimalInst(builder, operandDataType);
                        diffOperands.add(getDifferentialZeroOfType(builder, operandDataType));
                    }
                    else
                    {
                        // This case is only hit if the field is of a differentiable type but the
                        // operand is of a non-differentiable type. This can happen if the operand
                        // is wrapped in no_diff. In this case, we use the derivative of the field
                        // type to synthesize the 0.
                        //
                        auto diffFieldOperandType =
                            differentiateType(builder, field->getFieldType());
                        SLANG_RELEASE_ASSERT(diffFieldOperandType);
                        diffOperands.add(
                            getDifferentialZeroOfType(builder, (IRType*)diffFieldOperandType));
                    }
                }
                ii++;
            }

            return InstPair(
                primalMakeStruct,
                builder->emitIntrinsicInst(
                    diffStructType,
                    kIROp_MakeStruct,
                    diffOperands.getCount(),
                    diffOperands.getBuffer()));
        }
        else
        {
            return InstPair(primalMakeStruct, nullptr);
        }
    }

    static IRFuncType* _getCalleeActualFuncType(
        DifferentiableTypeConformanceContext* context,
        IRInst* callee)
    {
        IRBuilder builder(callee);
        auto type = context->resolveType(&builder, callee->getFullType());
        if (auto funcType = as<IRFuncType>(type))
            return maybeExpandConcreteFuncTypePacks(&builder, callee, funcType);
        if (auto specialize = as<IRSpecialize>(callee))
        {
            if (auto generic = as<IRGeneric>(specialize->getBase()))
            {
                auto genericReturnType =
                    context->resolveType(&builder, findGenericReturnVal(generic)->getFullType());
                if (auto funcType = as<IRFuncType>(genericReturnType))
                    return maybeExpandConcreteFuncTypePacks(&builder, funcType);
            }
        }
        return nullptr;
    }

    static void emitCalleeAnnotationsForHigherOrderDiff(
        IRBuilder* builder,
        DifferentiableTypeConformanceContext* context,
        IRInst* primalCallee)
    {
        auto fwdDiffCallee =
            context->tryGetAssociationOfKind(primalCallee, AnnotationKind::ForwardDerivative);

        // The FwdDiffForwardDerivativeWitnessTable annotation stores
        // `fwd_diff : IForwardDifferentiable<fwd_diff>` directly.
        //
        auto fwdDiffFwdTable = context->tryGetAssociationOfKind(
            primalCallee,
            AnnotationKind::FwdDiffForwardDerivativeWitnessTable);

        // The FwdDiffBackwardDerivativeWitnessTable annotation stores
        // `fwd_diff : IBackwardDifferentiable<fwd_diff>` directly.
        //
        auto fwdDiffBwdTable = context->tryGetAssociationOfKind(
            primalCallee,
            AnnotationKind::FwdDiffBackwardDerivativeWitnessTable);

        if (fwdDiffFwdTable)
        {
            IRInterfaceType* fwdDiffInterfaceType = cast<IRInterfaceType>(
                getGenericReturnVal(context->sharedContext->forwardDifferentiableInterfaceType));

            // Key for `fwd_diff.fwd_diff`
            auto fwdDiffReqKey =
                cast<IRInterfaceRequirementEntry>(fwdDiffInterfaceType->getOperand(0))
                    ->getRequirementKey();
            // Key for `fwd_diff.fwd_diff : IForwardDifferentiable`
            auto fwdDiffTableReqKey =
                cast<IRInterfaceRequirementEntry>(fwdDiffInterfaceType->getOperand(1))
                    ->getRequirementKey();
            // Key for `fwd_diff.fwd_diff : IBackwardDifferentiable`
            auto bwdDiffTableReqKey =
                cast<IRInterfaceRequirementEntry>(fwdDiffInterfaceType->getOperand(2))
                    ->getRequirementKey();

            // Lookup `fwd_diff.fwd_diff` from fwd_diff : IForwardDifferentiable
            IRInst* operand = fwdDiffCallee->getFullType();
            auto higherOrderFwdDiffFunc = _lookupWitness(
                builder,
                fwdDiffFwdTable,
                fwdDiffReqKey,
                (IRType*)builder->emitIntrinsicInst(
                    builder->getTypeKind(),
                    kIROp_ForwardDiffFuncType,
                    1,
                    &operand));

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::ForwardDerivative,
                higherOrderFwdDiffFunc);

            // Lookup `fwd_diff.fwd_diff : IForwardDifferentiable`
            IRInst* higherOrderFwdTableArgs[] = {higherOrderFwdDiffFunc, builder->getVoidValue()};
            auto higherOrderFwdDiffFwdTable = _lookupWitness(
                builder,
                fwdDiffFwdTable,
                fwdDiffTableReqKey,
                builder->getWitnessTableType((IRType*)builder->emitSpecializeInst(
                    builder->getTypeKind(),
                    context->sharedContext->forwardDifferentiableInterfaceType,
                    2,
                    higherOrderFwdTableArgs)));

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::FwdDiffForwardDerivativeWitnessTable,
                higherOrderFwdDiffFwdTable);

            // Lookup `fwd_diff.fwd_diff : IBackwardDifferentiable`
            IRInst* higherOrderBwdTableArgs[] = {higherOrderFwdDiffFunc, builder->getVoidValue()};
            auto higherOrderFwdDiffBwdTable = _lookupWitness(
                builder,
                fwdDiffFwdTable,
                bwdDiffTableReqKey,
                builder->getWitnessTableType((IRType*)builder->emitSpecializeInst(
                    builder->getTypeKind(),
                    context->sharedContext->backwardDifferentiableInterfaceType,
                    2,
                    higherOrderBwdTableArgs)));

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::FwdDiffBackwardDerivativeWitnessTable,
                higherOrderFwdDiffBwdTable);
        }

        if (fwdDiffBwdTable)
        {
            IRInterfaceType* bwdDiffInterfaceType = cast<IRInterfaceType>(
                getGenericReturnVal(context->sharedContext->backwardDifferentiableInterfaceType));

            IRInterfaceType* bwdCallableInterfaceType = cast<IRInterfaceType>(
                getGenericReturnVal(context->sharedContext->backwardCallableInterfaceType));

            // Requirement keys in the IBackwardDifferentiable / IBwdCallable tables, addressed
            // by built-in requirement *role* rather than by operand position. Addressing by
            // role is robust to the order in which requirements (and the relocated
            // `BwdCallable : IBwdCallable` conformance) appear in the interface.
            auto bwdDiffContextTypeReqKey = getInterfaceEntryByBuiltinRequirement(
                                                bwdDiffInterfaceType,
                                                BuiltinRequirementKind::BwdCallableContextType)
                                                ->getRequirementKey();

            auto bwdDiffMinimalContextTypeReqKey = getInterfaceEntryByBuiltinRequirement(
                                                       bwdDiffInterfaceType,
                                                       BuiltinRequirementKind::MinimalContextType)
                                                       ->getRequirementKey();

            auto bwdDiffContextTypeCallableConformanceReqKey =
                getInterfaceEntryByBuiltinRequirement(
                    bwdDiffInterfaceType,
                    BuiltinRequirementKind::BwdCallableContextWitness)
                    ->getRequirementKey();

            auto bwdDiffApplyReqKey = getInterfaceEntryByBuiltinRequirement(
                                          bwdDiffInterfaceType,
                                          BuiltinRequirementKind::BwdApplyFunc)
                                          ->getRequirementKey();

            auto bwdDiffRematReqKey = getInterfaceEntryByBuiltinRequirement(
                                          bwdDiffInterfaceType,
                                          BuiltinRequirementKind::BwdCallableRematFunc)
                                          ->getRequirementKey();

            auto bwdCallableOpReqKey = getInterfaceEntryByBuiltinRequirement(
                                           bwdCallableInterfaceType,
                                           BuiltinRequirementKind::BwdCallablePropFunc)
                                           ->getRequirementKey();

            // Lookup contextType in IBackwardDifferentiable table
            auto higherOrderContextType = _lookupWitness(
                builder,
                fwdDiffBwdTable,
                bwdDiffContextTypeReqKey,
                (IRType*)builder->getTypeKind());

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::BackwardDerivativeContext,
                higherOrderContextType);

            // Lookup minimalContextType in IBackwardDifferentiable table
            auto higherOrderMinimalContextType = _lookupWitness(
                builder,
                fwdDiffBwdTable,
                bwdDiffMinimalContextTypeReqKey,
                (IRType*)builder->getTypeKind());

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::BackwardDerivativeMinimalContext,
                higherOrderMinimalContextType);


            // Lookup `apply` in IBackwardDifferentiable table
            auto expandedFwdDiffFuncType = maybeExpandConcreteFuncTypePacks(
                builder,
                fwdDiffCallee,
                cast<IRFuncType>(context->resolveType(builder, fwdDiffCallee->getFullType())));

            IRInst* bwdApplyFuncTypeOperands[] = {
                expandedFwdDiffFuncType,
                higherOrderMinimalContextType};
            auto higherOrderBwdDiffFunc = _lookupWitness(
                builder,
                fwdDiffBwdTable,
                bwdDiffApplyReqKey,
                (IRType*)builder->emitIntrinsicInst(
                    builder->getTypeKind(),
                    kIROp_ApplyForBwdFuncType,
                    2,
                    bwdApplyFuncTypeOperands));

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::BackwardDerivativeApply,
                higherOrderBwdDiffFunc);

            // Lookup `remat` in IBackwardDifferentiable table
            IRInst* bwdRematFuncTypeOperands[] = {
                expandedFwdDiffFuncType,
                higherOrderMinimalContextType,
                higherOrderContextType};
            auto higherOrderBwdRematFunc = _lookupWitness(
                builder,
                fwdDiffBwdTable,
                bwdDiffRematReqKey,
                (IRType*)builder->emitIntrinsicInst(
                    builder->getTypeKind(),
                    kIROp_RematFuncType,
                    3,
                    bwdRematFuncTypeOperands));

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::BackwardDerivativeContextRemat,
                higherOrderBwdRematFunc);


            // Lookup contextType : IBackwardCallable in IBackwardDifferentiable table
            IRInst* higherOrderContextCallableTableArgs[] = {
                fwdDiffCallee,
                builder->getVoidValue()};
            auto higherOrderContextCallableTable = _lookupWitness(
                builder,
                fwdDiffBwdTable,
                bwdDiffContextTypeCallableConformanceReqKey,
                builder->getWitnessTableType((IRType*)builder->emitSpecializeInst(
                    builder->getTypeKind(),
                    context->sharedContext->backwardCallableInterfaceType,
                    2,
                    higherOrderContextCallableTableArgs)));

            // Lookup 'operator()' (back-prop) in IBackwardCallable table
            IRInst* bwdCallableFuncTypeOperands[] = {
                expandedFwdDiffFuncType,
                higherOrderContextType};
            auto higherOrderBwdPropFunc = _lookupWitness(
                builder,
                higherOrderContextCallableTable,
                bwdCallableOpReqKey,
                (IRType*)builder->emitIntrinsicInst(
                    builder->getTypeKind(),
                    kIROp_BwdCallableFuncType,
                    2,
                    bwdCallableFuncTypeOperands));

            builder->addAnnotation(
                fwdDiffCallee,
                AnnotationKind::BackwardDerivativePropagate,
                higherOrderBwdPropFunc);
        }
    }

    // Return true if a call to `primalCallee` should use "pointer pair method" mode, in which
    // the call stays entirely primal and is never transposed.
    bool checkIsPtrPairMethod(IRInst* primalCallee, IRFuncType* funcType, SourceLoc diagnosticLoc)
    {
        // An output (out/inout/ref parameter, or return value) of a differentiable pointer type
        // (conforming to IDifferentiablePtrType) carries its gradient in the storage it points
        // to, so transposing the call that produces it does nothing for that output. Pointer-pair
        // mode applies when the call's backward pass has no other work either.
        //
        bool hasDiffPtrOutput = false;
        bool hasDiffValueType = false;

        // Check all parameters for differentiable value types (inputs and outputs)
        // and output parameters for differentiable pointer types.
        for (UIndex ii = 0; ii < funcType->getParamCount(); ii++)
        {
            auto paramType = funcType->getParamType(ii);
            bool isOutput = as<IROutParamTypeBase>(paramType) || as<IRRefParamType>(paramType);

            // For outputs (out/inout/ref), get the value type from the pointer.
            // For inputs, use the param type directly.
            IRType* valueType;
            if (isOutput)
                valueType = (IRType*)as<IRPtrTypeBase>(paramType)->getValueType();
            else
                valueType = paramType;

            // Only outputs can contribute differentiable pointer types.
            if (isOutput && diffTypeContext.isDifferentiablePtrType(valueType))
                hasDiffPtrOutput = true;

            // Any parameter (input or output) can contribute differentiable value types.
            if (diffTypeContext.isDifferentiableValueType(valueType))
                hasDiffValueType = true;
        }

        // Check return type.
        if (auto retType = funcType->getResultType())
        {
            if (diffTypeContext.isDifferentiablePtrType((IRType*)retType))
                hasDiffPtrOutput = true;
            if (diffTypeContext.isDifferentiableValueType((IRType*)retType))
                hasDiffValueType = true;
        }

        if (!hasDiffPtrOutput)
            return false;

        // A backward-differentiable callee stays mixed whenever its backward pass does work, so
        // unzipping replaces the call with apply/propagate. Consider these functions:
        //
        //     [Differentiable] Tensor<float3, 2> scaledSingleton(float3 value);
        //     [Differentiable] DiffPtr getOffset(DiffPtr p, int offset);
        //
        // The derived backward of `scaledSingleton` reads the adjoints accumulated in the
        // returned tensor's gradient storage into the gradient of `value`, so the call stays
        // mixed. `getOffset` has no differentiable value to propagate into, so it uses
        // pointer-pair mode. A user-written __apply hook (such as Buffer.twice() with fwd_diff
        // and __apply extensions) has its own backward work on the saved context, even for a
        // pointer-only signature, so such a call stays mixed as well.
        //
        if (diffTypeContext.tryGetAssociationOfKind(
                primalCallee,
                AnnotationKind::BackwardDerivativeApply))
        {
            return !hasDiffValueType && !diffTypeContext.tryGetAssociationOfKind(
                                            primalCallee,
                                            AnnotationKind::UserBackwardDerivativeApply);
        }

        // A forward-only callee is never transposed, so its backward pass cannot propagate
        // into the differentiable values that sit beside the pointer outputs.
        if (hasDiffValueType)
        {
            getSink()->diagnose(
                Diagnostics::CannotMixDifferentiableValueAndPtrOutputs{.location = diagnosticLoc});

            // We'll continue transcribing instead of erroring out right away since we
            // can still generate code (it just won't be correct). The diagnostic
            // will still disallow any final code from being generated.
        }
        return true;
    }

    // Differentiating a call instruction here is primarily about generating
    // an appropriate call list based on whichever parameters have differentials
    // in the current transcription context.
    //
    InstPair translateCall(IRBuilder* builder, IRCall* origCall)
    {
        // A no_diff call stays primal even when its callee has a derivative. For example,
        // no_diff targets[index] must not request a gradient handle for an inactive tensor.
        // Honor the call decoration before looking up any derivative association.
        if (origCall->findDecoration<IRTreatCallAsDifferentiableDecoration>())
            return translateNonDiffInst(builder, origCall);

        IRInst* origCallee = origCall->getCallee();

        if (!origCallee)
        {
            // Note that this can only happen if the callee is a result
            // of a higher-order operation. For now, we assume that we cannot
            // differentiate such calls safely.
            // TODO(sai): Should probably get checked in the front-end.
            //
            getSink()->diagnose(
                Diagnostics::InternalCompilerError{.location = origCall->sourceLoc});

            return InstPair(nullptr, nullptr);
        }

        auto primalCallee = findOrTranslatePrimalInst(builder, origCallee);
        IRInst* diffCallee = (this->diffTypeContext.tryGetAssociationOfKind(
            primalCallee,
            AnnotationKind::ForwardDerivative));
        auto backwardApply = this->diffTypeContext.tryGetAssociationOfKind(
            primalCallee,
            AnnotationKind::BackwardDerivativeApply);

        if (!diffCallee || as<IRVoidLit>(diffCallee))
        {
            // TODO: It may be better to lower this as a SynthesizedFuncDecl from the front-end
            // if a function is backward-differentiable, but not forward-differentiable.
            //
            if (this->useTrivialFwdsForBwdDifferentiableFuncs)
            {
                // See if the callee is backward differentiable.
                if (backwardApply)
                {
                    // If yes, then we want to generate a trivial forward function.
                    IRInst* args[] = {primalCallee->getDataType()};
                    auto fwdDiffFuncTypeInst = builder->emitIntrinsicInst(
                        builder->getTypeKind(),
                        kIROp_ForwardDiffFuncType,
                        1,
                        args);
                    auto resolvedFuncType =
                        diffTypeContext.resolveType(builder, fwdDiffFuncTypeInst);
                    // Generate a trivial forward differentiation function
                    auto trivialFwdCallee = builder->emitIntrinsicInst(
                        resolvedFuncType,
                        kIROp_TrivialForwardDifferentiate,
                        1,
                        &primalCallee);

                    diffCallee = trivialFwdCallee;
                }
            }
        }

        if (as<IRVoidLit>(diffCallee))
        {
            // Diagnose.
            getSink()->diagnose(
                Diagnostics::EncounteredNonDifferentiableFunctionDuringHigherOrderDiff{
                    .location = origCall->sourceLoc});
            IRInst* primalCall = maybeCloneForPrimalInst(builder, origCall);
            return InstPair(primalCall, nullptr);
        }

        if (!diffCallee)
        {
            // The callee is non differentiable, just return primal value with null diff value.
            IRInst* primalCall = maybeCloneForPrimalInst(builder, origCall);
            return InstPair(primalCall, nullptr);
        }


        auto calleeType = _getCalleeActualFuncType(&diffTypeContext, primalCallee);
        SLANG_ASSERT(calleeType);
        SLANG_RELEASE_ASSERT(calleeType->getParamCount() == origCall->getArgCount());

        auto diffCalleeType = _getCalleeActualFuncType(&diffTypeContext, diffCallee);
        SLANG_ASSERT(diffCalleeType);
        SLANG_RELEASE_ASSERT(diffCalleeType->getParamCount() == origCall->getArgCount());

        auto isPointerPairMethod =
            checkIsPtrPairMethod(primalCallee, calleeType, origCall->sourceLoc);

        auto placeholderCallee = builder->getPoison(builder->getTypeKind());
        auto placeholderCall = builder->emitCallInst(nullptr, placeholderCallee, 0, nullptr);
        builder->setInsertBefore(placeholderCall);
        IRBuilder argBuilder = *builder;
        IRBuilder afterBuilder = argBuilder;
        afterBuilder.setInsertAfter(placeholderCall);

        List<IRInst*> args;
        // Go over the parameter list and create pairs for each input (if required)
        for (UIndex ii = 0; ii < origCall->getArgCount(); ii++)
        {
            auto origArg = origCall->getArg(ii);
            auto primalArg = findOrTranslatePrimalInst(&argBuilder, origArg);
            SLANG_ASSERT(primalArg);

            auto primalType = primalArg->getDataType();
            auto originalParamType = calleeType->getParamType(ii);

            auto [originalParamPassingMode, originalParamBaseType] =
                splitParameterDirectionAndType(originalParamType);
            if (diffTypeContext.isDifferentiableType(originalParamBaseType))
            {
                switch (originalParamPassingMode.kind)
                {
                case ParameterDirectionInfo::In:
                    {
                        auto diffArg = findOrTranslateDiffInst(&argBuilder, origArg);
                        auto pairType = diffTypeContext.tryGetDiffPairType(primalType);

                        if (!diffArg)
                        {
                            diffArg = getDifferentialZeroOfType(&argBuilder, originalParamBaseType);

                            // If there is no differential arg, it's still possible that we have a
                            // argument pair type (i.e. type is differentiable, but there was no
                            // value in this particular instance).
                            //
                            // If not, then we'll construct the pair type from the parameter base
                            // type, which may be a super-type of the argument type. Note: It's
                            // important to not default to the parameter type because of the
                            // potential sub-type relationship.
                            //
                            if (!pairType)
                                pairType =
                                    diffTypeContext.tryGetDiffPairType(originalParamBaseType);
                        }

                        auto diffPair = emitMakeDiffPair(&argBuilder, pairType, primalArg, diffArg);

                        args.add(diffPair);
                        break;
                    }
                case ParameterDirectionInfo::BorrowIn:
                case ParameterDirectionInfo::BorrowInOut:
                case ParameterDirectionInfo::Out:
                case ParameterDirectionInfo::Ref:
                    {
                        // The input must be a pointer.
                        SLANG_ASSERT(as<IRPtrTypeBase>(primalType));
                        auto primalValType = as<IRPtrTypeBase>(primalType)->getValueType();
                        auto basePairType = diffTypeContext.tryGetDiffPairType(primalValType);

                        auto srcVar = argBuilder.emitVar(basePairType);
                        diffTypeContext.markDiffPairTypeInst(
                            &argBuilder,
                            srcVar,
                            basePairType); // TODO: Why the val type?

                        auto diffArg = findOrTranslateDiffInst(&argBuilder, origArg);
                        if (originalParamPassingMode.kind == ParameterDirectionInfo::BorrowInOut)
                        {
                            // Set initial value.
                            auto primalVal = argBuilder.emitLoad(primalArg);
                            auto diffArgVal = diffArg;
                            if (!diffArg)
                                diffArgVal =
                                    getDifferentialZeroOfType(builder, (IRType*)primalValType);
                            else
                            {
                                diffArgVal = argBuilder.emitLoad(diffArg);
                                diffTypeContext.markDiffTypeInst(
                                    &argBuilder,
                                    diffArgVal,
                                    primalValType);
                            }
                            auto initVal =
                                emitMakeDiffPair(&argBuilder, basePairType, primalVal, diffArgVal);

                            auto store = argBuilder.emitStore(srcVar, initVal);
                            diffTypeContext.markDiffPairTypeInst(&argBuilder, store, basePairType);
                        }

                        if (originalParamPassingMode.kind == ParameterDirectionInfo::BorrowInOut ||
                            originalParamPassingMode.kind == ParameterDirectionInfo::Out)
                        {
                            // Read back new value.
                            auto newVal = afterBuilder.emitLoad(srcVar);
                            diffTypeContext.markDiffPairTypeInst(
                                &afterBuilder,
                                newVal,
                                basePairType);
                            auto newPrimalVal =
                                afterBuilder.emitDifferentialPairGetPrimal(primalValType, newVal);
                            afterBuilder.emitStore(primalArg, newPrimalVal);

                            if (diffArg)
                            {
                                auto newDiffVal = afterBuilder.emitDifferentialPairGetDifferential(
                                    (IRType*)diffTypeContext.getDifferentialForType(primalValType),
                                    newVal);
                                diffTypeContext.markDiffTypeInst(
                                    &afterBuilder,
                                    newDiffVal,
                                    primalValType);

                                auto storeInst = afterBuilder.emitStore(diffArg, newDiffVal);
                                diffTypeContext.markDiffTypeInst(
                                    &afterBuilder,
                                    storeInst,
                                    primalValType);
                            }
                        }

                        args.add(srcVar);
                        break;
                    }
                default:
                    SLANG_UNREACHABLE("unknown parameter passing mode");
                }

                continue;
            }

            // Argument is not differentiable.
            // Add original/primal argument.
            args.add(primalArg);
        }

        IRType* diffReturnType = nullptr;
        auto primalReturnType =
            (IRType*)findOrTranslatePrimalInst(&argBuilder, origCall->getFullType());

        bool isDiffReturnPack = false;

        diffReturnType = diffTypeContext.tryGetDiffPairType(primalReturnType);
        if (as<IRTypePack>(diffReturnType))
            isDiffReturnPack = true;

        if (!diffReturnType)
        {
            diffReturnType = primalReturnType;
        }

        auto callInst = argBuilder.emitCallInst(diffReturnType, diffCallee, args);
        placeholderCall->removeAndDeallocate();
        placeholderCallee->removeAndDeallocate();

        // We'll always mark the call as a mixed differential (unless it's a pointer pair method),
        // even if the return type isn't differentiable since the call may have out-parameters
        // that are differentiable.
        //
        // The unzipping step will take care of splitting the call appropriately.
        //
        if (!isPointerPairMethod)
            argBuilder.markInstAsMixedDifferential(callInst, diffReturnType);

        IRBuilder annotationBuilder(argBuilder.getModule());
        annotationBuilder.setInsertInto(argBuilder.getModule());
        emitCalleeAnnotationsForHigherOrderDiff(&annotationBuilder, &diffTypeContext, primalCallee);

        // Stick a link back the primal callee so that any future passes can
        // use this info (e.g. backward AD pass would want to retreive the primalCallee
        // so that it can look up the associated backward derivative).
        //
        argBuilder.addAutoDiffOriginalValueDecoration(callInst, primalCallee);

        *builder = afterBuilder;

        if (as<IRDifferentialPairType>(diffReturnType) ||
            as<IRDifferentialPtrPairType>(diffReturnType))
        {
            IRInst* primalResultValue = afterBuilder.emitDifferentialPairGetPrimal(callInst);
            auto diffType = differentiateType(&afterBuilder, primalReturnType);
            IRInst* diffResultValue =
                afterBuilder.emitDifferentialPairGetDifferential(diffType, callInst);
            return InstPair(primalResultValue, diffResultValue);
        }
        else if (isDiffReturnPack)
        {
            // The result is a TypePack(DiffPair1, DiffPair2, ...). We need to extract the
            // primal/diff pairs for each element and return them as a pack.
            List<IRInst*> primalElements;
            List<IRInst*> diffElements;
            auto typePack = as<IRTypePack>(diffReturnType);
            SLANG_ASSERT(typePack);
            UInt elemCount = typePack->getOperandCount();
            auto diffPackReturnType = differentiateType(&afterBuilder, primalReturnType);
            for (UInt i = 0; i < elemCount; ++i)
            {
                auto primalElem = afterBuilder.emitElementExtract(callInst, i);
                primalElements.add(primalElem);

                auto diffElem = afterBuilder.emitElementExtract(callInst, i);
                diffElements.add(diffElem);
            }
            auto primalPack = afterBuilder.emitMakeValuePack(
                primalReturnType,
                primalElements.getCount(),
                primalElements.getBuffer());
            auto diffPack = afterBuilder.emitMakeValuePack(
                diffPackReturnType,
                diffElements.getCount(),
                diffElements.getBuffer());
            return InstPair(primalPack, diffPack);
        }
        else
        {
            // Return the inst itself if the return value is non-differentiable.
            // This is fine since these values should only be used by non-differentiable code.
            //
            return InstPair(callInst, nullptr);
        }
    }

    InstPair translateSwizzle(IRBuilder* builder, IRSwizzle* origSwizzle)
    {
        IRInst* primalSwizzle = maybeCloneForPrimalInst(builder, origSwizzle);
        if (auto diffBase = lookupDiffInst(origSwizzle->getBase(), nullptr))
        {
            // `diffBase` may exist even if the type is non-differentiable (e.g. IRCall inst that
            // creates other differentiable outputs).
            //
            // We'll check to see if we can get a differential for the type in order to determine
            // whether to generate a differential swizzle inst.
            //
            if (auto diffType = differentiateType(builder, primalSwizzle->getDataType()))
            {
                List<IRInst*> swizzleIndices;
                for (UIndex ii = 0; ii < origSwizzle->getElementCount(); ii++)
                    swizzleIndices.add(origSwizzle->getElementIndex(ii));

                return InstPair(
                    primalSwizzle,
                    builder->emitSwizzle(
                        diffType,
                        diffBase,
                        origSwizzle->getElementCount(),
                        swizzleIndices.getBuffer()));
            }
        }

        return InstPair(primalSwizzle, nullptr);
    }

    InstPair translateByPassthrough(IRBuilder* builder, IRInst* origInst)
    {
        IRInst* primalInst = maybeCloneForPrimalInst(builder, origInst);

        UCount operandCount = origInst->getOperandCount();

        List<IRInst*> diffOperands;
        for (UIndex ii = 0; ii < operandCount; ii++)
        {
            // If the operand has a differential version, replace the original with the
            // differential.
            // Otherwise, abandon the differentiation attempt and assume that origInst
            // cannot (or does not need to) be differentiated.
            //
            if (auto diffInst = lookupDiffInst(origInst->getOperand(ii), nullptr))
                diffOperands.add(diffInst);
            else
                return InstPair(primalInst, nullptr);
        }

        return InstPair(
            primalInst,
            builder->emitIntrinsicInst(
                differentiateType(builder, origInst->getDataType()),
                origInst->getOp(),
                operandCount,
                diffOperands.getBuffer()));
    }

    InstPair translateControlFlow(IRBuilder* builder, IRInst* origInst)
    {
        switch (origInst->getOp())
        {
        case kIROp_UnconditionalBranch:
        case kIROp_Loop:
            auto origBranch = as<IRUnconditionalBranch>(origInst);
            auto targetBlock = origBranch->getTargetBlock();

            // Grab the differentials for any phi nodes.
            List<IRInst*> newArgs;
            for (UIndex ii = 0; ii < origBranch->getArgCount(); ii++)
            {
                auto origParam = getParamAt(targetBlock, ii);
                auto origArg = origBranch->getArg(ii);
                auto primalArg = lookupPrimalInst(builder, origArg);
                newArgs.add(primalArg);

                if (differentiateType(builder, origParam->getDataType()))
                {
                    auto diffArg = lookupDiffInst(origArg, nullptr);
                    if (diffArg)
                        newArgs.add(diffArg);
                    else
                        newArgs.add(getDifferentialZeroOfType(builder, origArg->getDataType()));
                }
            }

            IRInst* diffBranch = nullptr;
            if (auto diffBlock = findOrTranslateDiffInst(builder, origBranch->getTargetBlock()))
            {
                if (auto origLoop = as<IRLoop>(origInst))
                {
                    auto breakBlock = findOrTranslateDiffInst(builder, origLoop->getBreakBlock());
                    auto continueBlock =
                        findOrTranslateDiffInst(builder, origLoop->getContinueBlock());
                    List<IRInst*> operands;
                    operands.add(diffBlock);
                    operands.add(breakBlock);
                    operands.add(continueBlock);
                    operands.addRange(newArgs);
                    diffBranch = builder->emitIntrinsicInst(
                        nullptr,
                        kIROp_Loop,
                        operands.getCount(),
                        operands.getBuffer());
                    if (auto maxItersDecoration =
                            origLoop->findDecoration<IRLoopMaxItersDecoration>())
                        builder->addLoopMaxItersDecoration(
                            diffBranch,
                            maxItersDecoration->getMaxIters());
                }
                else
                {
                    diffBranch = builder->emitBranch(
                        as<IRBlock>(diffBlock),
                        newArgs.getCount(),
                        newArgs.getBuffer());
                }
            }

            // For now, every block in the original fn must have a corresponding
            // block to compute *both* primals and derivatives (i.e linearized block)
            SLANG_ASSERT(diffBranch);

            // Since blocks always compute both primals and differentials, the branch
            // instructions are also always mixed.
            //
            builder->markInstAsMixedDifferential(diffBranch);

            return InstPair(diffBranch, diffBranch);
        }

        getSink()->diagnose(Diagnostics::Unimplemented{
            .feature = "attempting to differentiate unhandled control flow",
            .location = origInst->sourceLoc});

        return InstPair(nullptr, nullptr);
    }

    InstPair translateConst(IRBuilder*, IRInst* origInst)
    {
        switch (origInst->getOp())
        {
        case kIROp_FloatLit:
        case kIROp_IntLit:
            return InstPair(origInst, nullptr);
        case kIROp_VoidLit:
            return InstPair(origInst, origInst);
        }

        getSink()->diagnose(Diagnostics::Unimplemented{
            .feature = "attempting to differentiate unhandled const type",
            .location = origInst->sourceLoc});

        return InstPair(nullptr, nullptr);
    }

    InstPair translateFieldExtract(IRBuilder* builder, IRInst* originalInst)
    {
        SLANG_ASSERT(as<IRFieldExtract>(originalInst) || as<IRFieldAddress>(originalInst));

        IRInst* origBase = originalInst->getOperand(0);
        auto primalBase = findOrTranslatePrimalInst(builder, origBase);
        auto field = originalInst->getOperand(1);
        auto derivativeRefDecor = field->findDecoration<IRDerivativeMemberDecoration>();
        auto primalType = (IRType*)findOrTranslatePrimalInst(builder, originalInst->getDataType());

        IRInst* primalOperands[] = {primalBase, field};
        IRInst* primalFieldExtract =
            builder->emitIntrinsicInst(primalType, originalInst->getOp(), 2, primalOperands);

        if (!derivativeRefDecor)
        {
            return InstPair(primalFieldExtract, nullptr);
        }

        IRInst* diffFieldExtract = nullptr;

        if (auto diffType = differentiateType(builder, originalInst->getDataType()))
        {
            if (auto diffBase = findOrTranslateDiffInst(builder, origBase))
            {
                IRInst* diffOperands[] = {
                    diffBase,
                    derivativeRefDecor->getDerivativeMemberStructKey()};
                diffFieldExtract =
                    builder->emitIntrinsicInst(diffType, originalInst->getOp(), 2, diffOperands);
            }
        }
        return InstPair(primalFieldExtract, diffFieldExtract);
    }

    InstPair translateGetElement(IRBuilder* builder, IRInst* origGetElementPtr)
    {
        SLANG_ASSERT(as<IRGetElement>(origGetElementPtr) || as<IRGetElementPtr>(origGetElementPtr));

        IRInst* origBase = origGetElementPtr->getOperand(0);
        auto primalBase = findOrTranslatePrimalInst(builder, origBase);
        auto primalIndex = findOrTranslatePrimalInst(builder, origGetElementPtr->getOperand(1));

        auto primalType =
            (IRType*)findOrTranslatePrimalInst(builder, origGetElementPtr->getDataType());

        IRInst* primalOperands[] = {primalBase, primalIndex};
        IRInst* primalGetElementPtr =
            builder->emitIntrinsicInst(primalType, origGetElementPtr->getOp(), 2, primalOperands);

        IRInst* diffGetElementPtr = nullptr;

        if (auto diffType = differentiateType(builder, origGetElementPtr->getDataType()))
        {
            if (auto diffBase = findOrTranslateDiffInst(builder, origBase))
            {
                IRInst* diffOperands[] = {diffBase, primalIndex};
                diffGetElementPtr = builder->emitIntrinsicInst(
                    diffType,
                    origGetElementPtr->getOp(),
                    2,
                    diffOperands);
            }
        }

        return InstPair(primalGetElementPtr, diffGetElementPtr);
    }

    InstPair translateGetTupleElement(IRBuilder* builder, IRInst* originalInst)
    {
        IRInst* origBase = originalInst->getOperand(0);
        auto primalBase = findOrTranslatePrimalInst(builder, origBase);
        auto primalIndex = originalInst->getOperand(1);

        auto primalType = (IRType*)findOrTranslatePrimalInst(builder, originalInst->getDataType());

        IRInst* primalOperands[] = {primalBase, primalIndex};
        IRInst* primalGetElement =
            builder->emitIntrinsicInst(primalType, originalInst->getOp(), 2, primalOperands);

        IRInst* diffGetElement = nullptr;

        if (auto diffType = differentiateType(builder, primalGetElement->getDataType()))
        {
            if (auto diffBase = findOrTranslateDiffInst(builder, origBase))
            {
                IRInst* diffOperands[] = {diffBase, primalIndex};
                diffGetElement =
                    builder->emitIntrinsicInst(diffType, originalInst->getOp(), 2, diffOperands);
            }
        }

        return InstPair(primalGetElement, diffGetElement);
    }

    InstPair translateGetOptionalValue(IRBuilder* builder, IRInst* originalInst)
    {
        IRInst* origBase = originalInst->getOperand(0);
        auto primalBase = findOrTranslatePrimalInst(builder, origBase);

        auto primalType = (IRType*)findOrTranslatePrimalInst(builder, originalInst->getDataType());

        IRInst* primalGetOptionalVal =
            builder->emitIntrinsicInst(primalType, originalInst->getOp(), 1, &primalBase);

        IRInst* diffGetOptionalVal = nullptr;

        if (auto diffType = differentiateType(builder, primalGetOptionalVal->getDataType()))
        {
            if (auto diffBase = findOrTranslateDiffInst(builder, origBase))
            {
                diffGetOptionalVal =
                    builder->emitIntrinsicInst(diffType, originalInst->getOp(), 1, &diffBase);
            }
        }

        return InstPair(primalGetOptionalVal, diffGetOptionalVal);
    }

    InstPair translateUpdateElement(IRBuilder* builder, IRInst* originalInst)
    {
        auto updateInst = as<IRUpdateElement>(originalInst);

        IRInst* origBase = updateInst->getOldValue();
        auto primalBase = findOrTranslatePrimalInst(builder, origBase);
        List<IRInst*> primalAccessChain;
        for (UInt i = 0; i < updateInst->getAccessKeyCount(); i++)
        {
            auto originalKey = updateInst->getAccessKey(i);
            auto primalKey = findOrTranslatePrimalInst(builder, originalKey);
            primalAccessChain.add(primalKey);
        }
        auto origVal = updateInst->getElementValue();
        auto primalVal = findOrTranslatePrimalInst(builder, origVal);

        IRInst* primalUpdateField =
            builder->emitUpdateElement(primalBase, primalAccessChain.getArrayView(), primalVal);

        IRInst* diffUpdateElement = nullptr;
        List<IRInst*> diffAccessChain;
        for (auto key : primalAccessChain)
        {
            if (as<IRStructKey>(key))
            {
                auto decor = key->findDecoration<IRDerivativeMemberDecoration>();
                if (decor)
                    diffAccessChain.add(decor->getDerivativeMemberStructKey());
                else
                {
                    auto diffBase = findOrTranslateDiffInst(builder, origBase);
                    return InstPair(primalUpdateField, diffBase);
                }
            }
            else
            {
                diffAccessChain.add(key);
            }
        }
        if (const auto diffType = differentiateType(builder, originalInst->getDataType()); diffType)
        {
            auto diffBase = findOrTranslateDiffInst(builder, origBase);
            if (!diffBase)
            {
                diffBase = getDifferentialZeroOfType(builder, origBase->getDataType());
            }

            // TODO: Unwrapping the attributed type here is a workaround. Lowering should instead
            // emit an explicit instruction such as IRNoDiffCast for the conversion to `no_diff`.
            // AD could then use the differentiable type on the other side of that instruction to
            // form the zero without implicitly discarding the conversion here.
            auto primalElementType = (IRType*)unwrapAttributedType(primalVal->getDataType());
            if (auto diffVal = findOrTranslateDiffInst(builder, origVal))
            {
                diffUpdateElement =
                    builder->emitUpdateElement(diffBase, diffAccessChain.getArrayView(), diffVal);
                builder->addPrimalElementTypeDecoration(diffUpdateElement, primalElementType);
            }
            else
            {
                auto zeroElementDiff = getDifferentialZeroOfType(builder, primalElementType);
                diffUpdateElement = builder->emitUpdateElement(
                    diffBase,
                    diffAccessChain.getArrayView(),
                    zeroElementDiff);
                builder->addPrimalElementTypeDecoration(diffUpdateElement, primalElementType);
            }
        }
        return InstPair(primalUpdateField, diffUpdateElement);
    }

    InstPair translateSwitch(IRBuilder* builder, IRSwitch* origSwitch)
    {
        // Translate condition (primal only, conditions do not produce differentials)
        auto primalCondition = findOrTranslatePrimalInst(builder, origSwitch->getCondition());
        SLANG_ASSERT(primalCondition);

        // Translate 'default' block
        IRBlock* diffDefaultBlock =
            as<IRBlock>(findOrTranslateDiffInst(builder, origSwitch->getDefaultLabel()));
        SLANG_ASSERT(diffDefaultBlock);

        // Translate 'default' block
        IRBlock* diffBreakBlock =
            as<IRBlock>(findOrTranslateDiffInst(builder, origSwitch->getBreakLabel()));
        SLANG_ASSERT(diffBreakBlock);

        // Translate all other operands
        List<IRInst*> diffCaseValuesAndLabels;
        for (UIndex ii = 0; ii < origSwitch->getCaseCount(); ii++)
        {
            auto primalCaseValue = findOrTranslatePrimalInst(builder, origSwitch->getCaseValue(ii));
            SLANG_ASSERT(primalCaseValue);

            auto diffCaseBlock = findOrTranslateDiffInst(builder, origSwitch->getCaseLabel(ii));
            SLANG_ASSERT(diffCaseBlock);

            diffCaseValuesAndLabels.add(primalCaseValue);
            diffCaseValuesAndLabels.add(diffCaseBlock);
        }

        auto diffSwitchInst = builder->emitSwitch(
            primalCondition,
            diffBreakBlock,
            diffDefaultBlock,
            diffCaseValuesAndLabels.getCount(),
            diffCaseValuesAndLabels.getBuffer());
        builder->markInstAsMixedDifferential(diffSwitchInst);

        return InstPair(diffSwitchInst, diffSwitchInst);
    }

    InstPair translateIfElse(IRBuilder* builder, IRIfElse* origIfElse)
    {
        // IfElse Statements come with 4 blocks. We translate each block into it's
        // linear form, and then wire them up in the same way as the original if-else

        // Translate condition block
        auto primalConditionBlock = findOrTranslatePrimalInst(builder, origIfElse->getCondition());
        SLANG_ASSERT(primalConditionBlock);

        // Translate 'true' block (condition block branches into this if true)
        auto diffTrueBlock = findOrTranslateDiffInst(builder, origIfElse->getTrueBlock());
        SLANG_ASSERT(diffTrueBlock);

        // Translate 'false' block (condition block branches into this if true)
        auto diffFalseBlock = findOrTranslateDiffInst(builder, origIfElse->getFalseBlock());
        SLANG_ASSERT(diffFalseBlock);

        // Translate 'after' block (true and false blocks branch into this)
        auto diffAfterBlock = findOrTranslateDiffInst(builder, origIfElse->getAfterBlock());
        SLANG_ASSERT(diffAfterBlock);

        List<IRInst*> diffIfElseArgs;
        diffIfElseArgs.add(primalConditionBlock);
        diffIfElseArgs.add(diffTrueBlock);
        diffIfElseArgs.add(diffFalseBlock);
        diffIfElseArgs.add(diffAfterBlock);

        // If there are any other operands, use their primal versions.
        for (UIndex ii = diffIfElseArgs.getCount(); ii < origIfElse->getOperandCount(); ii++)
        {
            auto primalOperand = findOrTranslatePrimalInst(builder, origIfElse->getOperand(ii));
            diffIfElseArgs.add(primalOperand);
        }

        IRInst* diffIfElse = builder->emitIntrinsicInst(
            nullptr,
            kIROp_IfElse,
            diffIfElseArgs.getCount(),
            diffIfElseArgs.getBuffer());
        builder->markInstAsMixedDifferential(diffIfElse);

        return InstPair(diffIfElse, diffIfElse);
    }

    InstPair translateMakeDifferentialPair(IRBuilder* builder, IRInst* origInst)
    {
        auto origPrimalVal = origInst->getOperand(0);
        auto origDiffVal = origInst->getOperand(1);

        auto primalVal = findOrTranslatePrimalInst(builder, origPrimalVal);
        SLANG_ASSERT(primalVal);
        auto diffPrimalVal = findOrTranslatePrimalInst(builder, origDiffVal);
        SLANG_ASSERT(diffPrimalVal);

        auto primalDiffVal = findOrTranslateDiffInst(builder, origPrimalVal);
        if (!primalDiffVal)
            primalDiffVal = getDifferentialZeroOfType(builder, origPrimalVal->getDataType());
        SLANG_ASSERT(primalDiffVal);

        auto diffDiffVal = findOrTranslateDiffInst(builder, origDiffVal);
        if (!diffDiffVal)
            diffDiffVal = getDifferentialZeroOfType(builder, origDiffVal->getDataType());
        SLANG_ASSERT(diffDiffVal);

        // Preserve the explicit type of the pair being differentiated. Consider a
        // differentiable wrapper that calls a method on a no_diff parameter:
        //     float evaluate(no_diff Polynomial p, float x) { return p.evaluate(x); }
        // The first derivative packs p into a DiffPair<Polynomial> for the method
        // receiver, while p itself retains its no_diff type. Differentiating that
        // pair must preserve its result type: looking up a pair type for the
        // attributed operand would fail because no_diff has no such annotation.
        auto primalPairType = findOrTranslatePrimalInst(builder, origInst->getFullType());
        // The full type can be rate-qualified; check the underlying value-pair type.
        SLANG_RELEASE_ASSERT(as<IRDifferentialPairType>(unwrapAttributedType(primalPairType)));

        // The differential operand already has type T.Differential, without the
        // primal operand's no_diff modifier. IDifferentiable requires that type
        // to be differentiable, and maybeAddTypeAnnotationsForHigherOrderDiff
        // registers its pair annotation. Looking up that annotation gives the
        // concrete DiffPair<T.Differential> needed here, even when the whole
        // pair's associated Differential type is still a deferred lookupWitness.
        auto diffPairType = getOrCreateDiffPairType(builder, diffPrimalVal->getDataType());
        if (origInst->getOp() == kIROp_MakeDifferentialPair)
        {
            auto primalPair = builder->emitMakeDifferentialValuePair(
                (IRType*)primalPairType,
                primalVal,
                diffPrimalVal);
            auto diffPair = builder->emitMakeDifferentialValuePair(
                (IRType*)diffPairType,
                primalDiffVal,
                diffDiffVal);
            return InstPair(primalPair, diffPair);
        }
        else
        {
            SLANG_UNEXPECTED("unknown make differential pair op");
        }
    }

    InstPair translateDifferentialPairGetElement(IRBuilder* builder, IRInst* origInst)
    {
        auto primalVal = findOrTranslatePrimalInst(builder, origInst->getOperand(0));
        SLANG_ASSERT(primalVal);

        auto diffVal = findOrTranslateDiffInst(builder, origInst->getOperand(0));
        SLANG_ASSERT(diffVal);

        auto primalType = findOrTranslatePrimalInst(builder, origInst->getFullType());
        auto diffResultType = differentiateType(builder, origInst->getFullType());

        auto primalResult =
            builder->emitIntrinsicInst((IRType*)primalType, origInst->getOp(), 1, &primalVal);

        auto diffResult =
            builder->emitIntrinsicInst((IRType*)diffResultType, origInst->getOp(), 1, &diffVal);
        return InstPair(primalResult, diffResult);
    }

    InstPair translateSingleOperandInst(IRBuilder* builder, IRInst* origInst)
    {
        IRInst* origBase = origInst->getOperand(0);
        auto primalBase = findOrTranslatePrimalInst(builder, origBase);
        auto primalType = (IRType*)findOrTranslatePrimalInst(builder, origInst->getDataType());

        IRInst* primalResult =
            builder->emitIntrinsicInst(primalType, origInst->getOp(), 1, &primalBase);

        IRInst* diffResult = nullptr;

        if (auto diffType = differentiateType(builder, primalType))
        {
            if (auto diffBase = findOrTranslateDiffInst(builder, origBase))
            {
                diffResult = builder->emitIntrinsicInst(diffType, origInst->getOp(), 1, &diffBase);
            }
        }
        return InstPair(primalResult, diffResult);
    }

    InstPair translateMakeExistential(IRBuilder* builder, IRMakeExistential* origMakeExistential)
    {
        auto origBase = origMakeExistential->getWrappedValue();
        auto origWitnessTable = origMakeExistential->getWitnessTable();

        auto primalBase = findOrTranslatePrimalInst(builder, origBase);
        auto primalWitnessTable = findOrTranslatePrimalInst(builder, origWitnessTable);
        auto primalType =
            (IRType*)findOrTranslatePrimalInst(builder, origMakeExistential->getDataType());

        auto primalWrappedType =
            (IRType*)findOrTranslatePrimalInst(builder, origBase->getDataType());

        auto diffBase = findOrTranslateDiffInst(builder, origBase);

        IRInst* primalResult =
            builder->emitMakeExistential(primalType, primalBase, primalWitnessTable);

        // The differentiability of an existential follows its interface, not the wrapped value.
        // For `IParams p = params;` where `DiffParams : IDifferentiable, IParams` but `IParams`
        // does not inherit `IDifferentiable`, `p` is a non-differentiable view of `params`.
        if (!diffTypeContext.isDifferentiableValueType(primalType))
            return InstPair(primalResult, nullptr);

        if (auto diffWrappedType = diffTypeContext.tryGetDifferentiableValueType(primalWrappedType))
        {
            if (!diffBase)
            {
                // If the wrapped value is differentiable but we don't have a diffBase, we need to
                // create a zero differential for the wrapped value in order to create the
                // differential existential.
                diffBase = getDifferentialZeroOfType(builder, primalWrappedType);
            }

            // DiffType : IDifferentiable
            auto diffTypeDiffWitness =
                as<IRDifferentialPairType>(diffTypeContext.tryGetAssociationOfKind(
                                               diffWrappedType,
                                               AnnotationKind::DifferentialPairType))
                    ->getWitness();
            return InstPair(
                primalResult,
                builder->emitMakeExistential(
                    this->autoDiffSharedContext->differentiableInterfaceType,
                    diffBase,
                    diffTypeDiffWitness));
        }

        // If there's no diffBase, should we be creating a zero differential existential?

        return InstPair(primalResult, nullptr);
    }

    InstPair translateMakeOptionalNone(IRBuilder* builder, IRMakeOptionalNone* origMakeOptionalNone)
    {
        auto primalType =
            (IRType*)findOrTranslatePrimalInst(builder, origMakeOptionalNone->getDataType());

        auto primalResult = builder->emitMakeOptionalNone(primalType);

        IRInst* diffResult = nullptr;

        if (auto diffType = differentiateType(builder, primalType))
        {
            diffResult = builder->emitMakeOptionalNone(diffType);
        }
        return InstPair(primalResult, diffResult);
    }

    InstPair translateDefaultConstruct(IRBuilder* builder, IRInst* origInst)
    {
        IRInst* primalConstruct = maybeCloneForPrimalInst(builder, origInst);

        IRInst* diffConstruct = nullptr;

        if (auto diffType = differentiateType(builder, origInst->getDataType()))
        {
            diffConstruct = builder->emitDefaultConstructRaw(diffType);
        }
        return InstPair(primalConstruct, diffConstruct);
    }

    InstPair translateWrapExistential(IRBuilder* builder, IRInst* origInst)
    {
        auto primalType = (IRType*)findOrTranslatePrimalInst(builder, origInst->getDataType());

        List<IRInst*> primalArgs;
        for (UInt i = 0; i < origInst->getOperandCount(); i++)
        {
            auto primalArg = findOrTranslatePrimalInst(builder, origInst->getOperand(i));
            primalArgs.add(primalArg);
        }

        IRInst* primalResult = builder->emitIntrinsicInst(
            primalType,
            origInst->getOp(),
            primalArgs.getCount(),
            primalArgs.getBuffer());

        IRInst* diffResult = nullptr;

        if (auto diffType = differentiateType(builder, origInst->getDataType()))
        {
            List<IRInst*> diffArgs;
            for (UInt i = 0; i < origInst->getOperandCount(); i++)
            {
                auto arg = findOrTranslateDiffInst(builder, origInst->getOperand(i));
                if (arg)
                {
                    diffArgs.add(arg);
                }
                else if (i == 0)
                {
                    // If we can't diff the first operand (base), abort now.
                    break;
                }
            }
            if (diffArgs.getCount())
            {
                diffResult = builder->emitIntrinsicInst(
                    diffType,
                    origInst->getOp(),
                    diffArgs.getCount(),
                    diffArgs.getBuffer());
            }
        }
        return InstPair(primalResult, diffResult);
    }

    // Create an empty func to represent the translated func of `origFunc`.
    InstPair translateFuncHeader(IRBuilder* inBuilder, IRFunc* origFunc)
    {
        IRFunc* diffFunc = nullptr;
        diffFunc = translateFuncHeaderImpl(inBuilder, origFunc);

        inBuilder->addFloatingModeOverrideDecoration(diffFunc, FloatingPointMode::Fast);

        copyOriginalDecorations(origFunc, diffFunc);

        return InstPair(origFunc, diffFunc);
    }

    IRFunc* translateFuncHeaderImpl(IRBuilder* inBuilder, IRFunc* origFunc)
    {
        IRBuilder builder = *inBuilder;

        auto diffFunc = builder.createFunc();

        SLANG_ASSERT(as<IRFuncType>(origFunc->getFullType()));
        IRType* diffFuncType = this->differentiateFunctionType(
            &builder,
            origFunc,
            as<IRFuncType>(origFunc->getFullType()));
        diffFunc->setFullType(diffFuncType);

        if (auto nameHint = origFunc->findDecoration<IRNameHintDecoration>())
        {
            auto originalName = nameHint->getName();
            StringBuilder newNameSb;
            newNameSb << "s_fwd_" << originalName;
            builder.addNameHintDecoration(diffFunc, newNameSb.getUnownedSlice());
        }

        // Transfer checkpoint hint decorations
        copyCheckpointHints(&builder, origFunc, diffFunc);
        return diffFunc;
    }

    void checkAutodiffInstDecorations(IRFunc* fwdFunc)
    {
        for (auto block = fwdFunc->getFirstBlock(); block; block = block->getNextBlock())
        {
            for (auto inst = block->getFirstOrdinaryInst(); inst; inst = inst->getNextInst())
            {
                // TODO: Special case, not sure why these insts show up
                if (as<IRUndefined>(inst))
                    continue;

                List<IRDecoration*> decorations;
                for (auto decoration : inst->getDecorations())
                {
                    if (as<IRAutodiffInstDecoration>(decoration))
                        decorations.add(decoration);
                }

                // TODO: reenable this assert, it's been nonfunctional since about
                // 2023 since as<IRUndefined> always returned true until now

                // Must have _exactly_ one autodiff tag.
                // SLANG_ASSERT(decorations.getCount() == 1);
            }
        }
    }

    void insertTempVarForMutableParams(IRModule* module, IRFunc* func)
    {
        IRBuilder builder(module);
        auto firstBlock = func->getFirstBlock();
        builder.setInsertBefore(firstBlock->getFirstOrdinaryInst());

        OrderedDictionary<IRParam*, IRVar*> mapParamToTempVar;
        List<IRParam*> params;
        for (auto param : firstBlock->getParams())
        {
            if (const auto ptrType = as<IROutParamTypeBase>(param->getDataType()); ptrType)
            {
                params.add(param);
            }
        }

        for (auto param : params)
        {
            auto ptrType = asRelevantPtrType(param->getDataType());
            auto tempVar = builder.emitVar(ptrType->getValueType());
            param->replaceUsesWith(tempVar);
            mapParamToTempVar[param] = tempVar;
            if (ptrType->getOp() != kIROp_OutParamType)
            {
                builder.emitStore(tempVar, builder.emitLoad(param));
            }
            else
            {
                builder.emitStore(tempVar, builder.emitDefaultConstruct(ptrType->getValueType()));
            }
        }

        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (inst->getOp() == kIROp_Return)
                {
                    builder.setInsertBefore(inst);
                    for (const auto& [param, var] : mapParamToTempVar)
                        builder.emitStore(param, builder.emitLoad(var));
                }
            }
        }
    }

    bool isLocalPointer(IRInst* ptrInst)
    {
        // If it's not a local var or a function parameter, then it's probably
        // referencing something outside the function scope.
        //
        auto addr = getRootAddr(ptrInst);
        return as<IRVar>(addr) || as<IRParam, IRDynamicCastBehavior::NoUnwrap>(addr);
    }

    void lowerSwizzledStores(IRModule* module, IRFunc* func)
    {
        List<IRInst*> instsToRemove;

        IRBuilder builder(module);
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (auto swizzledStore = as<IRSwizzledStore>(inst))
                {
                    if (!isLocalPointer(swizzledStore->getDest()))
                        continue;

                    builder.setInsertBefore(inst);
                    for (UIndex ii = 0; ii < swizzledStore->getElementCount(); ii++)
                    {
                        auto indexVal = swizzledStore->getElementIndex(ii);
                        auto indexedPtr =
                            builder.emitElementAddress(swizzledStore->getDest(), indexVal);
                        builder.emitStore(
                            indexedPtr,
                            builder.emitElementExtract(
                                swizzledStore->getSource(),
                                builder.getIntValue(builder.getIntType(), ii)));
                    }
                    instsToRemove.add(inst);
                }
                else if (auto matSwizzleStore = as<IRMatrixSwizzleStore>(inst))
                {
                    if (!isLocalPointer(matSwizzleStore->getDest()))
                        continue;

                    builder.setInsertBefore(inst);
                    auto source = matSwizzleStore->getSource();
                    bool sourceIsScalar = !as<IRVectorType>(source->getDataType());
                    for (UIndex ii = 0; ii < matSwizzleStore->getElementCount(); ii++)
                    {
                        auto rowIdx = matSwizzleStore->getElementRow(ii);
                        auto colIdx = matSwizzleStore->getElementCol(ii);
                        auto rowPtr =
                            builder.emitElementAddress(matSwizzleStore->getDest(), rowIdx);
                        auto elemPtr = builder.emitElementAddress(rowPtr, colIdx);
                        auto elemVal = sourceIsScalar
                                           ? source
                                           : builder.emitElementExtract(
                                                 source,
                                                 builder.getIntValue(builder.getIntType(), ii));
                        builder.emitStore(elemPtr, elemVal);
                    }
                    instsToRemove.add(inst);
                }
            }
        }

        for (auto inst : instsToRemove)
        {
            inst->removeAndDeallocate();
        }
    }

    SlangResult prepareFuncForForwardDiff(IRFunc* func)
    {
        insertTempVarForMutableParams(autoDiffSharedContext->moduleInst->getModule(), func);
        removeLinkageDecorations(func);

        performPreAutoDiffForceInlining(func);

        initializeLocalVariables(autoDiffSharedContext->moduleInst->getModule(), func);

        lowerSwizzledStores(autoDiffSharedContext->moduleInst->getModule(), func);

        auto result = eliminateAddressInsts(func, sink);

        if (SLANG_SUCCEEDED(result))
        {
            auto validationScope = disableIRValidationScope();
            auto simplifyOptions = IRSimplificationOptions::getDefault(nullptr);
            simplifyOptions.removeRedundancy = true;
            simplifyOptions.hoistLoopInvariantInsts = true;
            simplifyFunc(nullptr, func, simplifyOptions);
        }
        return result;
    }

    static IRInst* maybeHoist(IRBuilder& builder, IRInst* inst)
    {
        IRInst* specializedVal = nullptr;
        auto hoistResult = hoistValueFromGeneric(builder, inst, specializedVal, true);
        return hoistResult; //(as<IRGeneric>(hoistResult)) ? getGenericReturnVal(hoistResult) :
                            // hoistResult;
    }

    void _translateFuncImpl(IRBuilder* inBuilder, IRInst* origInst, IRInst*& fwdDiffFunc)
    {
        auto origFunc = as<IRFunc>(origInst);
        SLANG_ASSERT(origFunc);
        InstPair pair = this->translateFuncHeader(inBuilder, origFunc);
        fwdDiffFunc = pair.differential;

        this->translateFunc(inBuilder, origFunc, cast<IRFunc>(fwdDiffFunc));

        fwdDiffFunc = maybeHoist(*inBuilder, fwdDiffFunc);
        stripTempDecorations(fwdDiffFunc);
        copyDebugInfo(origFunc, fwdDiffFunc);
        propagatePropertiesForSingleFunc(inBuilder->getModule(), cast<IRFunc>(fwdDiffFunc));
    }


    void removeEntryPointDecorations(IRFunc* func)
    {
        List<IRDecoration*> decorationsToRemove;
        for (auto decoration : func->getDecorations())
        {
            switch (decoration->getOp())
            {
            case kIROp_PyExportDecoration:
            case kIROp_EntryPointDecoration:
            case kIROp_DllExportDecoration:
            case kIROp_HLSLExportDecoration:
            case kIROp_CudaDeviceExportDecoration:
            case kIROp_CudaKernelDecoration:
            case kIROp_ExternCDecoration:
            case kIROp_ExternCppDecoration:
                decorationsToRemove.add(decoration);
                break;
            default:
                break;
            }
        }

        for (auto decoration : decorationsToRemove)
            decoration->removeAndDeallocate();
    }

    // Translate a function definition.
    InstPair translateFunc(IRBuilder* inBuilder, IRFunc* primalFunc, IRFunc* diffFunc)
    {
        IRBuilder builder = *inBuilder;
        builder.setInsertBefore(primalFunc);

        // Create a clone for original func and run additional transformations on the clone.
        IRCloneEnv env;
        auto primalFuncClone = as<IRFunc>(cloneInst(&env, &builder, primalFunc));
        removeEntryPointDecorations(primalFuncClone);
        prepareFuncForForwardDiff(primalFuncClone);

        builder.setInsertInto(diffFunc);

        mapInOutParamToWriteBackValue.clear();

        // Create and map blocks in diff func.
        for (auto block = primalFuncClone->getFirstBlock(); block; block = block->getNextBlock())
        {
            auto diffBlock = builder.emitBlock();
            mapPrimalInst(block, diffBlock);
            mapDifferentialInst(block, diffBlock);
        }

        // Now actually translate the content of each block.
        for (auto block = primalFuncClone->getFirstBlock(); block; block = block->getNextBlock())
            this->translateBlock(&builder, block);

        for (auto block : diffFunc->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (inst->getOp() == kIROp_Return)
                {
                    // Insert write backs to mutable parameters before returning.
                    builder.setInsertBefore(inst);
                    emitInOutParamWriteBacks(builder);
                }
            }
        }

#if _DEBUG
        checkAutodiffInstDecorations(diffFunc);
#endif

        return InstPair(primalFunc, diffFunc);
    }

    InstPair translateInstImpl(IRBuilder* builder, IRInst* origInst)
    {
        // Handle common SSA-style operations
        switch (origInst->getOp())
        {
        case kIROp_Param:
            return translateParam(builder, as<IRParam>(origInst));

        case kIROp_Var:
            return translateVar(builder, as<IRVar>(origInst));

        case kIROp_Load:
            return translateLoad(builder, as<IRLoad>(origInst));

        case kIROp_Store:
            return translateStore(builder, as<IRStore>(origInst));

        case kIROp_Return:
            return translateReturn(builder, as<IRReturn>(origInst));

        case kIROp_Add:
        case kIROp_Mul:
        case kIROp_Sub:
        case kIROp_Div:
            return translateBinaryArith(builder, origInst);

        case kIROp_Less:
        case kIROp_Greater:
        case kIROp_And:
        case kIROp_Or:
        case kIROp_Geq:
        case kIROp_Leq:
        case kIROp_Eql:
        case kIROp_Neq:
            return translateBinaryLogic(builder, origInst);

        case kIROp_Select:
            return translateSelect(builder, origInst);

        case kIROp_MakeVector:
        case kIROp_MakeMatrix:
        case kIROp_MakeMatrixFromScalar:
        case kIROp_MatrixReshape:
        case kIROp_IntCast:
        case kIROp_FloatCast:
        case kIROp_MakeVectorFromScalar:
        case kIROp_MakeArray:
        case kIROp_MakeArrayFromElement:
        // CoopVec constructors preserve differentiable element values just like vector
        // constructors, so forward-mode AD should translate them instead of rejecting them.
        case kIROp_MakeCoopVector:
        case kIROp_MakeCoopVectorFromValuePack:
        case kIROp_MakeTuple:
        case kIROp_MakeOptionalValue:
        case kIROp_MakeConditionalValue:
        case kIROp_MakeResultValue:
        case kIROp_MakeValuePack:
        case kIROp_BuiltinCast:
            return translateConstruct(builder, origInst);
        case kIROp_MakeStruct:
            return translateMakeStruct(builder, origInst);

        case kIROp_Call:
            return translateCall(builder, as<IRCall>(origInst));

        case kIROp_Swizzle:
            return translateSwizzle(builder, as<IRSwizzle>(origInst));

        case kIROp_Neg:
            return translateByPassthrough(builder, origInst);

        case kIROp_UpdateElement:
            return translateUpdateElement(builder, origInst);

        case kIROp_UnconditionalBranch:
        case kIROp_Loop:
            return translateControlFlow(builder, origInst);

        case kIROp_FloatLit:
        case kIROp_IntLit:
        case kIROp_VoidLit:
            return translateConst(builder, origInst);

        case kIROp_FieldExtract:
        case kIROp_FieldAddress:
            return translateFieldExtract(builder, origInst);

        case kIROp_GetElement:
        case kIROp_GetElementPtr:
            return translateGetElement(builder, origInst);

        case kIROp_GetTupleElement:
            return translateGetTupleElement(builder, origInst);
        case kIROp_GetOptionalValue:
            return translateGetOptionalValue(builder, origInst);

        case kIROp_IfElse:
            return translateIfElse(builder, as<IRIfElse>(origInst));

        case kIROp_Switch:
            return translateSwitch(builder, as<IRSwitch>(origInst));

        case kIROp_MakeDifferentialPair:
            return translateMakeDifferentialPair(builder, origInst);

        case kIROp_DifferentialPairGetPrimal:
        case kIROp_DifferentialPairGetDifferential:
            return translateDifferentialPairGetElement(builder, origInst);

        case kIROp_GetConditionalValue:
        case kIROp_ExtractExistentialValue:
            return translateSingleOperandInst(builder, origInst);

        case kIROp_PackAnyValue:
            return translateSingleOperandInst(builder, origInst);

        case kIROp_MakeExistential:
            return translateMakeExistential(builder, as<IRMakeExistential>(origInst));

        case kIROp_MakeOptionalNone:
            return translateMakeOptionalNone(builder, as<IRMakeOptionalNone>(origInst));

        case kIROp_WrapExistential:
            return translateWrapExistential(builder, origInst);

        case kIROp_DefaultConstruct:
            return translateDefaultConstruct(builder, origInst);

        case kIROp_Poison:
        case kIROp_LoadFromUninitializedMemory:
            return translateUndefined(builder, origInst);

        case kIROp_Reinterpret:
            return translateReinterpret(builder, origInst);

        case kIROp_Annotation:
            return translateAnnotation(builder, origInst);

            // Differentiable insts that should have been lowered in a previous pass.
        case kIROp_SwizzledStore:
            {
                // If we have a non-null dest ptr, then we error out because something went wrong
                // when lowering swizzle-stores to regular stores
                //
                auto swizzledStore = as<IRSwizzledStore>(origInst);
                SLANG_RELEASE_ASSERT(lookupDiffInst(swizzledStore->getDest(), nullptr) == nullptr);
                return translateNonDiffInst(builder, swizzledStore);
            }
        case kIROp_MatrixSwizzleStore:
            {
                auto matSwizzleStore = as<IRMatrixSwizzleStore>(origInst);
                SLANG_RELEASE_ASSERT(
                    lookupDiffInst(matSwizzleStore->getDest(), nullptr) == nullptr);
                return translateNonDiffInst(builder, matSwizzleStore);
            }
            // Known non-differentiable insts. (The atomic operations are too; they are matched by
            // their base class after this switch.)
        case kIROp_Not:
        case kIROp_BitAnd:
        case kIROp_BitNot:
        case kIROp_BitXor:
        case kIROp_BitOr:
        case kIROp_BitCast:
        case kIROp_Lsh:
        case kIROp_Rsh:
        case kIROp_IRem:
        case kIROp_ByteAddressBufferLoad:
        case kIROp_ByteAddressBufferStore:
        case kIROp_StructuredBufferLoad:
        case kIROp_RWStructuredBufferLoad:
        case kIROp_RWStructuredBufferLoadStatus:
        case kIROp_RWStructuredBufferStore:
        case kIROp_RWStructuredBufferGetElementPtr:
        case kIROp_NonUniformResourceIndex:
        case kIROp_IsType:
        case kIROp_StaticAssert:
        case kIROp_DeferredClassReferenceCheck:
        case kIROp_ImageSubscript:
        case kIROp_ImageLoad:
        case kIROp_ImageStore:
        case kIROp_SubpassLoad:
        case kIROp_UnpackAnyValue:
        case kIROp_CastIntToFloat:
        case kIROp_CastFloatToInt:
        case kIROp_CastIntToEnum:
        case kIROp_CastEnumToInt:
        case kIROp_EnumCast:
        case kIROp_DetachDerivative:
        case kIROp_GetSequentialID:
        case kIROp_GetStringHash:
        case kIROp_HGBCAsm:
        case kIROp_HGBCAsmOperandLiteral:
        case kIROp_HGBCAsmOperandValue:
        case kIROp_HGBCAsmOperandValuePack:
        case kIROp_HGBCAsmOperandType:
        case kIROp_HGBCAsmOperandId:
        case kIROp_HGBCAsmOperandResult:
        case kIROp_SPIRVAsm:
        case kIROp_SPIRVAsmOperandLiteral:
        case kIROp_SPIRVAsmOperandInst:
        case kIROp_SPIRVAsmOperandRayPayloadFromLocation:
        case kIROp_SPIRVAsmOperandRayAttributeFromLocation:
        case kIROp_SPIRVAsmOperandRayCallableFromLocation:
        case kIROp_SPIRVAsmOperandEnum:
        case kIROp_SPIRVAsmOperandBuiltinVar:
        case kIROp_SPIRVAsmOperandGLSL450Set:
        case kIROp_SPIRVAsmOperandDebugPrintfSet:
        case kIROp_SPIRVAsmOperandConvertTexel:
        case kIROp_SPIRVAsmOperandId:
        case kIROp_SPIRVAsmOperandResult:
        case kIROp_SPIRVAsmOperandTruncate:
        case kIROp_SPIRVAsmOperandEntryPoint:
        case kIROp_SPIRVAsmOperandSampledType:
        case kIROp_SPIRVAsmOperandImageType:
        case kIROp_SPIRVAsmOperandSampledImageType:
        case kIROp_Specialize:
        case kIROp_DebugLine:
        case kIROp_DebugVar:
        case kIROp_DebugValue:
        case kIROp_DebugDeclare:
        case kIROp_DebugInlinedAt:
        case kIROp_DebugScope:
        case kIROp_DebugNoScope:
        case kIROp_DebugInlinedVariable:
        case kIROp_DebugLexicalBlock:
        case kIROp_DebugFunction:
        case kIROp_GetArrayLength:
        case kIROp_SizeOf:
        case kIROp_AlignOf:
        case kIROp_Printf:
        case kIROp_Abort:
        case kIROp_GetCurrentStage:
        case kIROp_GetOffsetPtr:
        case kIROp_IsNullExistential:
        case kIROp_MakeResultError:
        case kIROp_IsResultError:
        case kIROp_GetResultError:
        case kIROp_OptionalHasValue:
        case kIROp_LookupWitnessMethod:
        case kIROp_ExtractExistentialType:
        case kIROp_ExtractExistentialWitnessTable:
            return translateNonDiffInst(builder, origInst);

            // A call to createDynamicObject<T>(arbitraryData) cannot provide a diff value,
            // so we treat this inst as non differentiable.
            // We can extend the frontend and IR with a separate op-code that can provide an
            // explicit diff value.
            //
            // However, we can't skip this instruction since it also produces a _type_ which may be
            // used by other differentiable instructions. Therefore, we'll create another
            // existential object but with a dzero() for it's value.
            //
        case kIROp_CreateExistentialObject:
            return translateNonDiffInst(builder, origInst);

            // A `keepAliveUntilHere` marks where a local variable goes out of scope, and the
            // instructions of a temp scope say how long the temporaries of a full expression
            // stay alive. They compute nothing, so the primal code keeps them and they have
            // no derivative.
        case kIROp_KeepAliveUntilHere:
        case kIROp_BeginTempScope:
        case kIROp_HoldLifetimeInTempScope:
        case kIROp_EndTempScope:
            return translateNonDiffInst(builder, origInst);

        case kIROp_DeclaredStructKey:
        case kIROp_BuiltinStructKey:
            return InstPair(origInst, nullptr);

        case kIROp_Unreachable:
            {
                auto unreachInst = builder->emitUnreachable();
                builder->markInstAsMixedDifferential(unreachInst);
                return InstPair(unreachInst, nullptr);
            }

        case kIROp_MakeExistentialWithRTTI:
            SLANG_UNEXPECTED("MakeExistentialWithRTTI inst is not expected in autodiff pass.");
            break;
        }

        // Atomic operations are non-differentiable: like the buffer loads and stores in the
        // known non-differentiable cases of the switch above, they access memory that carries no
        // derivative, so the primal side effect is kept and no differential is produced. They are
        // matched by their base class here because a switch on the opcode would have to list all
        // of them.
        if (as<IRAtomicOperation>(origInst))
            return translateNonDiffInst(builder, origInst);

        return InstPair(nullptr, nullptr);
    }

    String makeDiffPairName(IRInst* origVar)
    {
        if (auto namehintDecoration = origVar->findDecoration<IRNameHintDecoration>())
        {
            return ("dp" + String(namehintDecoration->getName()));
        }

        return String("");
    }

    InstPair translateFuncParam(IRBuilder* builder, IRParam* origParam, IRInst* primalType)
    {
        SLANG_UNUSED(primalType);

        auto [origParamPassingMode, origParamBaseType] =
            splitParameterDirectionAndType(origParam->getFullType());

        auto diffPairBaseType = (IRType*)this->diffTypeContext.tryGetAssociationOfKind(
            origParamBaseType,
            AnnotationKind::DifferentialPairType);
        bool isMixedDifferential = true;

        if (!diffPairBaseType)
        {
            diffPairBaseType = (IRType*)this->diffTypeContext.tryGetAssociationOfKind(
                origParamBaseType,
                AnnotationKind::DifferentialPtrPairType);
            if (diffPairBaseType)
                isMixedDifferential = false;
        }

        if (diffPairBaseType)
        {
            IRInst* diffPairParam = builder->emitParam(
                fromDirectionAndType(builder, origParamPassingMode, diffPairBaseType));

            if (isMixedDifferential)
                builder->markInstAsMixedDifferential(diffPairParam);
            else
                builder->markInstAsPrimal(diffPairParam);

            auto diffPairVarName = makeDiffPairName(origParam);
            if (diffPairVarName.getLength() > 0)
                builder->addNameHintDecoration(diffPairParam, diffPairVarName.getUnownedSlice());

            SLANG_ASSERT(diffPairParam);

            if (origParamPassingMode.kind == ParameterDirectionInfo::Kind::In)
            {
                auto diffType = differentiateType(builder, (IRType*)origParam->getFullType());

                // TODO: Should we be marking these as primal??
                return InstPair(
                    builder->emitDifferentialPairGetPrimal(diffPairParam),
                    builder->emitDifferentialPairGetDifferential(diffType, diffPairParam));
            }
            else if (
                origParamPassingMode.kind == ParameterDirectionInfo::Kind::Out ||
                origParamPassingMode.kind == ParameterDirectionInfo::Kind::BorrowInOut)
            {
                auto ptrInnerPairType = as<IRDifferentialPairTypeBase>(diffPairBaseType);
                // Make a local copy of the parameter for primal and diff parts.
                auto primal = builder->emitVar(ptrInnerPairType->getValueType());

                auto diffType = differentiateType(
                    builder,
                    cast<IRPtrTypeBase>(origParam->getDataType())->getValueType());
                auto diff = builder->emitVar(diffType);

                diffTypeContext.markDiffTypeInst(
                    builder,
                    diff,
                    builder->getPtrType(ptrInnerPairType->getValueType()));

                IRInst* primalInitVal = nullptr;
                IRInst* diffInitVal = nullptr;
                if (origParamPassingMode.kind == ParameterDirectionInfo::Kind::Out)
                {
                    // Out
                    primalInitVal = builder->emitDefaultConstruct(ptrInnerPairType->getValueType());
                    diffInitVal = builder->emitDefaultConstructRaw(diffType);
                }
                else
                {
                    // BorrowInOut
                    auto initVal = builder->emitLoad(diffPairParam);
                    diffTypeContext.markDiffPairTypeInst(builder, initVal, ptrInnerPairType);

                    primalInitVal = builder->emitDifferentialPairGetPrimal(initVal);
                    diffInitVal = builder->emitDifferentialPairGetDifferential(diffType, initVal);
                }

                diffTypeContext.markDiffTypeInst(
                    builder,
                    diffInitVal,
                    ptrInnerPairType->getValueType());

                builder->emitStore(primal, primalInitVal);

                auto diffStore = builder->emitStore(diff, diffInitVal);
                diffTypeContext.markDiffTypeInst(
                    builder,
                    diffStore,
                    ptrInnerPairType->getValueType());

                mapInOutParamToWriteBackValue[diffPairParam] = InstPair(primal, diff);
                return InstPair(primal, diff);
            }
        }

        auto primalInst = cloneInst(&cloneEnv, builder, origParam);
        if (auto primalParam = as<IRParam, IRDynamicCastBehavior::NoUnwrap>(primalInst))
        {
            SLANG_RELEASE_ASSERT(builder->getInsertLoc().getBlock());
            primalParam->removeFromParent();
            builder->getInsertLoc().getBlock()->addParam(primalParam);
        }
        return InstPair(primalInst, nullptr);
    }


    void mapDifferentialInst(IRInst* origInst, IRInst* diffInst)
    {
        if (hasDifferentialInst(origInst))
        {
            auto existingDiffInst = lookupDiffInst(origInst);
            if (existingDiffInst != diffInst)
            {
                SLANG_UNEXPECTED("Inconsistent differential mappings");
            }
        }

        instMapD[origInst] = diffInst;
    }

    void mapPrimalInst(IRInst* origInst, IRInst* primalInst)
    {
        if (cloneEnv.mapOldValToNew.containsKey(origInst) &&
            cloneEnv.mapOldValToNew[origInst] != primalInst)
        {
            getSink()->diagnose(
                Diagnostics::InternalCompilerError{.location = origInst->sourceLoc});
        }
        else
        {
            cloneEnv.mapOldValToNew[origInst] = primalInst;
        }
    }

    IRInst* lookupDiffInst(IRInst* origInst) { return instMapD[origInst]; }

    IRInst* lookupDiffInst(IRInst* origInst, IRInst* defaultInst)
    {
        if (auto lookupResult = instMapD.tryGetValue(origInst))
            return *lookupResult;
        return defaultInst;
    }

    bool hasDifferentialInst(IRInst* origInst)
    {
        if (!origInst)
            return false;
        return instMapD.containsKey(origInst);
    }

    bool shouldUseOriginalAsPrimal(IRInst* currentParent, IRInst* origInst)
    {
        if (as<IRGlobalValueWithCode>(origInst))
            return true;
        if (origInst->parent && origInst->parent->getOp() == kIROp_ModuleInst)
            return true;
        if (isChildInstOf(currentParent, origInst->getParent()))
            return true;

        // If origInst is defined in the first block of the same function as current inst (e.g. a
        // param), we can use it as primal. More generally, we should test if origInst dominates
        // currentParent, but that requires calculating a dom tree on the fly. Right now just
        // testing if it is first block for parameters seems sufficient.
        auto parentFunc = getParentFunc(currentParent);
        if (parentFunc && origInst->parent == parentFunc->getFirstBlock())
            return true;
        return false;
    }

    IRInst* lookupPrimalInstImpl(IRInst* currentParent, IRInst* origInst)
    {
        if (!origInst)
            return nullptr;
        if (shouldUseOriginalAsPrimal(currentParent, origInst))
            return origInst;
        return cloneEnv.mapOldValToNew[origInst];
    }

    IRInst* lookupPrimalInst(IRInst* currentParent, IRInst* origInst, IRInst* defaultInst)
    {
        if (!origInst)
            return nullptr;
        return (hasPrimalInst(currentParent, origInst))
                   ? lookupPrimalInstImpl(currentParent, origInst)
                   : defaultInst;
    }

    bool hasPrimalInst(IRInst* currentParent, IRInst* origInst)
    {
        if (!origInst)
            return false;
        if (shouldUseOriginalAsPrimal(currentParent, origInst))
            return true;
        return cloneEnv.mapOldValToNew.containsKey(origInst);
    }

    IRInst* findOrTranslateDiffInst(IRBuilder* builder, IRInst* origInst)
    {
        if (!hasDifferentialInst(origInst))
        {
            translate(builder, origInst);
            SLANG_ASSERT(hasDifferentialInst(origInst));
        }

        return lookupDiffInst(origInst);
    }


    // to differentiate type (origType -> primalType -> Lookup on primalType)
    IRInst* findOrTranslatePrimalInst(IRBuilder* builder, IRInst* origInst)
    {
        if (!origInst)
            return origInst;

        auto currentParent = builder->getInsertLoc().getParent();

        if (shouldUseOriginalAsPrimal(currentParent, origInst))
            return origInst;

        if (!hasPrimalInst(currentParent, origInst))
        {
            translate(builder, origInst);
            SLANG_ASSERT(hasPrimalInst(currentParent, origInst));
        }

        return lookupPrimalInstImpl(currentParent, origInst);
    }

    IRInst* maybeCloneForPrimalInst(IRBuilder* builder, IRInst* inst)
    {
        if (!inst)
            return nullptr;

        IRInst* primal = lookupPrimalInst(builder, inst, nullptr);
        if (!primal)
        {
            IRInst* type = inst->getFullType();
            if (type)
            {
                type = maybeCloneForPrimalInst(builder, type);
            }
            List<IRInst*> operands;
            for (UInt i = 0; i < inst->getOperandCount(); i++)
            {
                auto operand = maybeCloneForPrimalInst(builder, inst->getOperand(i));
                operands.add(operand);
            }
            auto cloneResult = builder->emitIntrinsicInst(
                (IRType*)type,
                inst->getOp(),
                operands.getCount(),
                operands.getBuffer());
            IRBuilder subBuilder = *builder;
            subBuilder.setInsertInto(cloneResult);
            for (auto child : inst->getDecorationsAndChildren())
            {
                maybeCloneForPrimalInst(&subBuilder, child);
            }
            cloneEnv.mapOldValToNew[inst] = cloneResult;

            // Also clone any inst annotations immediately.
            traverseUsers(
                inst,
                [&](IRInst* user)
                {
                    if (auto diffAnnotation = as<IRAnnotation>(user))
                    {
                        if (diffAnnotation->getTarget() == inst)
                            maybeCloneForPrimalInst(builder, user);
                    }
                });

            return cloneResult;
        }

        return primal;
    }

    IRType* getOrCreateDiffPairType(IRBuilder* builder, IRInst* originalType)
    {
        auto primalType = lookupPrimalInst(builder, originalType, originalType);
        SLANG_RELEASE_ASSERT(primalType);

        auto diffValuePairType = (IRType*)diffTypeContext.tryGetAssociationOfKind(
            primalType,
            AnnotationKind::DifferentialPairType);

        auto diffPtrPairType = (IRType*)diffTypeContext.tryGetAssociationOfKind(
            primalType,
            AnnotationKind::DifferentialPtrPairType);

        SLANG_ASSERT(diffValuePairType || diffPtrPairType);

        return diffValuePairType ? diffValuePairType : diffPtrPairType;
    }

    InstPair translateParam(IRBuilder* builder, IRParam* origParam)
    {
        auto primalDataType = findOrTranslatePrimalInst(builder, origParam->getDataType());
        // Do not differentiate generic type (and witness table) parameters
        if (isGenericParam(origParam))
        {
            return InstPair(cloneInst(&cloneEnv, builder, origParam), nullptr);
        }

        // Is this param a phi node or a function parameter?
        auto func = as<IRGlobalValueWithCode>(origParam->getParent()->getParent());
        bool isFuncParam = (func && origParam->getParent() == func->getFirstBlock());
        if (isFuncParam)
        {
            return translateFuncParam(builder, origParam, primalDataType);
        }
        else
        {
            auto primal = cloneInst(&cloneEnv, builder, origParam);
            IRInst* diff = nullptr;
            if (IRType* diffType = differentiateType(builder, (IRType*)origParam->getDataType()))
            {
                diff = builder->emitParam(diffType);
            }
            return InstPair(primal, diff);
        }
    }

    bool isExistentialType(IRType* type)
    {
        switch (type->getOp())
        {
        case kIROp_ExtractExistentialType:
        case kIROp_InterfaceType:
        case kIROp_AssociatedType:
        case kIROp_LookupWitnessMethod:
            return true;
        default:
            return false;
        }
    }

    IRInst* lookupPrimalInst(IRBuilder* builder, IRInst* origInst)
    {
        return lookupPrimalInstImpl(builder->getInsertLoc().getParent(), origInst);
    }

    IRInst* lookupPrimalInst(IRBuilder* builder, IRInst* origInst, IRInst* defaultInst)
    {
        return lookupPrimalInst(builder->getInsertLoc().getParent(), origInst, defaultInst);
    }

    // In differential computation, the 'default' differential value is always zero.
    // This is a consequence of differential computing being inherently linear. As a
    // result, it's useful to have a method to generate zero literals of any (arithmetic) type.
    // The current implementation requires that types are defined linearly.
    //
    IRInst* getDifferentialZeroOfType(IRBuilder* builder, IRType* originalType)
    {
        originalType = (IRType*)unwrapAttributedType(originalType);
        auto primalType = (IRType*)lookupPrimalInst(builder, originalType);

        // Can't generate zero for differentiable ptr types. Should never hit this case.
        SLANG_ASSERT(!diffTypeContext.isDifferentiablePtrType(originalType));

        if (auto diffType = differentiateType(builder, originalType))
        {
            if (isExistentialType(diffType) && !as<IRLookupWitnessMethod>(diffType))
            {
                // Emit null differential & pack it into an IDifferentiable existential.

                auto nullDiffValue = diffTypeContext.emitNullDifferential(builder);
                builder->markInstAsDifferential(
                    nullDiffValue,
                    autoDiffSharedContext->nullDifferentialStructType);

                auto nullDiffExistential = builder->emitMakeExistential(
                    diffType,
                    nullDiffValue,
                    autoDiffSharedContext->nullDifferentialWitness);
                builder->markInstAsDifferential(nullDiffExistential, primalType);

                return nullDiffExistential;
            }

            switch (diffType->getOp())
            {
            case kIROp_DifferentialPairType:
                {
                    auto makeDiffPair = builder->emitMakeDifferentialPair(
                        diffType,
                        getDifferentialZeroOfType(
                            builder,
                            as<IRDifferentialPairType>(diffType)->getValueType()),
                        getDifferentialZeroOfType(
                            builder,
                            as<IRDifferentialPairType>(diffType)->getValueType()));
                    builder->markInstAsDifferential(makeDiffPair, primalType);
                    return makeDiffPair;
                }
            }

            if (auto arrayType = as<IRArrayType>(originalType))
            {
                auto diffElementType =
                    (IRType*)diffTypeContext.getDifferentialForType(arrayType->getElementType());
                auto diffArrayType =
                    builder->getArrayType(diffElementType, arrayType->getElementCount());
                auto diffElementZero =
                    getDifferentialZeroOfType(builder, arrayType->getElementType());
                auto result = builder->emitMakeArrayFromElement(diffArrayType, diffElementZero);
                builder->markInstAsDifferential(result, primalType);
                return result;
            }

            auto zeroMethod = diffTypeContext.getZeroMethodForType(builder, originalType);
            SLANG_RELEASE_ASSERT(zeroMethod);

            auto emptyArgList = List<IRInst*>();

            auto callInst = builder->emitCallInst((IRType*)diffType, zeroMethod, emptyArgList);
            builder->markInstAsDifferential(callInst, primalType);

            return callInst;
        }
        else
        {
            if (isScalarIntegerType(primalType))
            {
                return builder->getIntValue(primalType, 0);
            }

            getSink()->diagnose(
                Diagnostics::InternalCompilerError{.location = primalType->sourceLoc});

            return nullptr;
        }
    }

    InstPair translateBlock(IRBuilder* builder, IRBlock* origBlock)
    {
        HashSet<IRInst*> ignore;
        for (auto inst = origBlock->getFirstInst(); inst; inst = inst->next)
        {
            if (inst->m_op == kIROp_Unmodified)
                ignore.add(inst);
        }

        return translateBlockImpl(builder, origBlock, ignore);
    }

    InstPair translateBlockImpl(
        IRBuilder* builder,
        IRBlock* origBlock,
        HashSet<IRInst*>& instsToSkip)
    {
        IRBuilder subBuilder = *builder;
        subBuilder.setInsertLoc(builder->getInsertLoc());

        IRInst* diffBlock = lookupDiffInst(origBlock);
        SLANG_RELEASE_ASSERT(diffBlock);
        subBuilder.markInstAsMixedDifferential(diffBlock);

        subBuilder.setInsertInto(diffBlock);

        // First translate every parameter in the block.
        for (auto param = origBlock->getFirstParam(); param; param = param->getNextParam())
            this->translate(&subBuilder, param);

        // Then, run through every instruction and use the translater to generate the appropriate
        // derivative code.
        //
        for (auto child = origBlock->getFirstOrdinaryInst(); child; child = child->getNextInst())
        {
            if (instsToSkip.contains(child))
            {
                continue;
            }

            this->translate(&subBuilder, child);
        }

        return InstPair(diffBlock, diffBlock);
    }

    InstPair translateNonDiffInst(IRBuilder* builder, IRInst* origInst)
    {
        auto primal = maybeCloneForPrimalInst(builder, origInst);
        return InstPair(primal, nullptr);
    }

    InstPair translateReturn(IRBuilder* builder, IRReturn* origReturn)
    {
        IRInst* origReturnVal = origReturn->getVal();

        IRFunc* parentFunc = getParentFunc(origReturn);
        auto funcReturnDataType = (IRType*)findOrTranslatePrimalInst(
            builder,
            as<IRFuncType>(parentFunc->getDataType())->getResultType());

        if (auto pairType = diffTypeContext.tryGetDiffPairType(funcReturnDataType))
        {
            IRInst* primalReturnVal = findOrTranslatePrimalInst(builder, origReturnVal);
            IRInst* diffReturnVal = findOrTranslateDiffInst(builder, origReturnVal);
            if (!diffReturnVal)
                diffReturnVal = getDifferentialZeroOfType(builder, funcReturnDataType);

            // If the pair type can be formed, this must be non-null.
            SLANG_RELEASE_ASSERT(diffReturnVal);

            auto diffPair = emitMakeDiffPair(builder, pairType, primalReturnVal, diffReturnVal);
            // emitMakeDiffPair keeps pointer pairs primal: both handles are needed by the
            // apply pass. Only value pairs should be split into primal and differential parts.

            IRReturn* pairReturn = as<IRReturn>(builder->emitReturn(diffPair));
            builder->markInstAsMixedDifferential(pairReturn, pairType);

            return InstPair(pairReturn, pairReturn);
        }
        else
        {
            // If the return type is not differentiable, emit the primal value only.
            IRInst* primalReturnVal = findOrTranslatePrimalInst(builder, origReturnVal);

            IRInst* primalReturn = builder->emitReturn(primalReturnVal);
            builder->markInstAsMixedDifferential(primalReturn, nullptr);
            return InstPair(primalReturn, nullptr);
        }
    }

    void handleNameHint(IRBuilder* builder, IRInst* primal, IRInst* diff)
    {
        // Ignore types that already have a name hint.
        if (as<IRType>(diff) && diff->findDecoration<IRNameHintDecoration>())
            return;

        if (auto nameHint = primal->findDecoration<IRNameHintDecoration>())
        {
            StringBuilder sb;
            sb << "s_diff_" << nameHint->getName();
            builder->addNameHintDecoration(diff, sb.getUnownedSlice());
        }
    }

    IRInst* getActualInstToTranslate(IRInst* inst) { return inst; }

    IRInst* translate(IRBuilder* builder, IRInst* origInst)
    {
        // If a differential instruction is already mapped for
        // this original inst, return that.
        //
        if (auto diffInst = lookupDiffInst(origInst, nullptr))
        {
            SLANG_ASSERT(lookupPrimalInst(builder, origInst)); // Consistency check.
            return diffInst;
        }

        // Otherwise, dispatch to the appropriate method
        // depending on the op-code.
        //
        instsInProgress.add(origInst);
        auto actualInstToTranslate = getActualInstToTranslate(origInst);
        InstPair pair = translateInst(builder, actualInstToTranslate);

        instsInProgress.remove(origInst);

        if (pair.primal)
        {
            mapPrimalInst(origInst, pair.primal);
            mapDifferentialInst(origInst, pair.differential);

            if (pair.primal != pair.differential &&
                !pair.primal->findDecoration<IRAutodiffInstDecoration>() &&
                !as<IRConstant>(pair.primal))
            {
                builder->markInstAsPrimal(pair.primal);
            }

            if (pair.differential)
            {
                switch (pair.differential->getOp())
                {
                case kIROp_Func:
                case kIROp_Generic:
                case kIROp_Block:
                    // Don't generate again for these.
                    // Functions already have their names generated in `translateFuncHeader`.
                    break;
                default:
                    // Generate name hint for the inst.
                    handleNameHint(builder, pair.primal, pair.differential);

                    // Automatically tag the primal and differential results
                    // if they haven't already been handled by the
                    // code.
                    //
                    if (pair.primal != pair.differential)
                    {
                        if (!pair.differential->findDecoration<IRAutodiffInstDecoration>() &&
                            !as<IRConstant>(pair.differential))
                        {
                            auto primalType = (IRType*)(pair.primal->getDataType());
                            diffTypeContext.markDiffTypeInst(
                                builder,
                                pair.differential,
                                primalType);
                        }
                    }
                    else
                    {
                        if (!pair.primal->findDecoration<IRAutodiffInstDecoration>())
                        {
                            if (as<IRConstant>(pair.differential))
                                break;
                            if (as<IRType>(pair.differential))
                                break;
                            auto mixedType = (IRType*)(pair.primal->getDataType());
                            diffTypeContext.markDiffPairTypeInst(builder, pair.primal, mixedType);
                        }
                    }

                    break;
                }
            }

            return pair.differential;
        }

        getSink()->diagnose(Diagnostics::InternalCompilerError{.location = origInst->sourceLoc});
        return nullptr;
    }

    InstPair translateInst(IRBuilder* builder, IRInst* origInst)
    {
        // Handle instructions with children
        switch (origInst->getOp())
        {
        case kIROp_Block:
            return translateBlock(builder, as<IRBlock>(origInst));
        }

        // At this point we should not see any global insts that are differentiable.
        // If the inst's parent is IRModule, return (inst, null).
        //
        if (as<IRModuleInst>(origInst->getParent()) && !as<IRType>(origInst))
            return InstPair(origInst, nullptr);

        IRBuilderSourceLocRAII sourceLocationScope(builder, origInst->sourceLoc);

        auto result = translateInstImpl(builder, origInst);
        if (result.primal == nullptr && result.differential == nullptr)
        {
            if (auto origType = as<IRType>(origInst))
            {
                IRInst* primal = maybeCloneForPrimalInst(builder, origType);
                result = InstPair(primal, nullptr);
            }
        }

        if (result.primal == nullptr && result.differential == nullptr)
        {
            // If we reach this statement, the instruction type is likely unhandled.
            getSink()->diagnose(
                Diagnostics::InternalCompilerError{.location = origInst->sourceLoc});
        }

        return result;
    }

    IRType* differentiateType(IRBuilder* builder, IRType* origType)
    {
        if (isNoDiffType(origType))
            return nullptr;

        if (auto origPtrType = asRelevantPtrType(origType))
        {
            if (auto diffValueType = differentiateType(builder, origPtrType->getValueType()))
                return builder->getPtrTypeWithAddressSpace(diffValueType, origPtrType);
            else
                return nullptr;
        }

        if (auto diffValueType = diffTypeContext.tryGetDifferentiableValueType(origType))
        {
            maybeAddTypeAnnotationsForHigherOrderDiff(
                builder,
                &diffTypeContext,
                origType,
                (IRType*)diffValueType);
            return (IRType*)diffValueType;
        }
        else if (auto diffPtrType = diffTypeContext.tryGetDifferentiablePtrType(origType))
        {
            // TODO: Handle higher-order ptr types (should just need to add annotations similar to
            // the value case)
            return (IRType*)diffPtrType;
        }
        else
            return nullptr;
    }
};


IRInst* maybeTranslateForwardDerivative(
    AutoDiffSharedContext* sharedContext,
    DiagnosticSink* sink,
    IRForwardDifferentiate* inst)
{
    ForwardDiffTranslationContext translater(sharedContext, sink);
    auto base = inst->getOperand(0);

    if (as<IRGeneric>(base))
        base = getGenericReturnVal(base);

    if (!as<IRFunc>(base))
        return inst;

    IRFunc* targetFunc = cast<IRFunc>(base);

    // Backstop for when the front-end `checkAutoDiffUsages` validation is disabled: forward-
    // differentiating a function that calls a `bwd_diff` result is unsupported (the result of
    // `bwd_diff` is not differentiable) and would otherwise fail with an internal error downstream.
    // Diagnose and leave the translate inst in place rather than producing a malformed derivative.
    if (diagnoseDifferentiatingBackwardDiffResult(sink, targetFunc))
        return inst;

    IRInst* fwdDiffFunc;
    IRBuilder builder(sharedContext->moduleInst);

    builder.setInsertAfter(targetFunc);
    translater._translateFuncImpl(&builder, targetFunc, fwdDiffFunc);

    // TODO: Should hoist outside..
    return fwdDiffFunc;
}

IRInst* maybeTranslateRawForwardDerivativeWithAnnotations(
    AutoDiffSharedContext* sharedContext,
    DiagnosticSink* sink,
    IRFunc* primalFunc)
{
    ForwardDiffTranslationContext translater(sharedContext, sink);

    IRInst* fwdDiffFunc;
    IRBuilder builder(sharedContext->moduleInst);
    auto origFunc = as<IRFunc>(primalFunc);

    SLANG_ASSERT(origFunc);
    InstPair pair = translater.translateFuncHeader(&builder, origFunc);
    fwdDiffFunc = pair.differential;

    translater.translateFunc(&builder, origFunc, cast<IRFunc>(fwdDiffFunc));
    copyDebugInfo(origFunc, fwdDiffFunc);

    // For this version, we won't try to remove any generated annotations.
    return fwdDiffFunc;
}

IRInst* maybeTranslateTrivialForwardDerivative(
    AutoDiffSharedContext* sharedContext,
    DiagnosticSink* sink,
    IRTrivialForwardDifferentiate* inst)
{
    ForwardDiffTranslationContext translater(sharedContext, sink);
    auto base = inst->getOperand(0);

    if (as<IRGeneric>(base))
        base = getGenericReturnVal(base);

    if (!as<IRFunc>(base))
        return inst;

    IRFunc* targetFunc = cast<IRFunc>(base);

    IRBuilder builder(sharedContext->moduleInst);

    builder.setInsertAfter(targetFunc);

    IRInst* fwdDiffFunc = builder.createFunc();
    IRInst* typeOperand = targetFunc->getFullType();
    fwdDiffFunc->setFullType(translater.diffTypeContext.resolveType(
        &builder,
        builder
            .emitIntrinsicInst(builder.getTypeKind(), kIROp_ForwardDiffFuncType, 1, &typeOperand)));
    translater.generateTrivialFwdDiffFunc(targetFunc, cast<IRFunc>(fwdDiffFunc));

    return fwdDiffFunc;
}

IRInst* maybeTranslateForwardDerivativeWitness(
    AutoDiffSharedContext* sharedContext,
    DiagnosticSink* sink,
    IRSynthesizedForwardDerivativeWitnessTable* translateInst)
{
    SLANG_UNUSED(sink);
    auto fwdDiffWitnessSynInst = as<IRSynthesizedForwardDerivativeWitnessTable>(translateInst);
    auto fwdDiffFunc = fwdDiffWitnessSynInst->getOperand(0);

    auto baseConformanceType = cast<IRInterfaceType>(
        getGenericReturnVal(sharedContext->forwardDifferentiableInterfaceType));

    IRBuilder builder(sharedContext->moduleInst);
    builder.setInsertAfter(translateInst);
    auto newWitnessTable = builder.createWitnessTable(
        (IRType*)cast<IRWitnessTableType>(fwdDiffWitnessSynInst->getDataType())
            ->getConformanceType(),
        (IRType*)fwdDiffFunc);

    // For now, we're going to hardcode the fact that the IForwardDifferentiable interface
    // always contains exactly 3 requirements, the fwd_diff and its two derivatives.
    //
    SLANG_ASSERT(baseConformanceType->getRequirementCount() == 3);
    IRInst* fwdDiffFuncTypeOperand = fwdDiffFunc->getFullType();
    auto higherOrderfwdDiffFn = builder.emitForwardDifferentiateInst(
        (IRType*)builder.emitIntrinsicInst(
            builder.getTypeKind(),
            kIROp_ForwardDiffFuncType,
            1,
            &fwdDiffFuncTypeOperand),
        fwdDiffFunc);
    builder.createWitnessTableEntry(
        newWitnessTable,
        as<IRInterfaceRequirementEntry>(baseConformanceType->getOperand(0))->getRequirementKey(),
        higherOrderfwdDiffFn);

    // Add synthetic witness inst to further generate higher order derivatives if necessary.
    auto higherOrderFwdDiffFwdWitness = builder.emitIntrinsicInst(
        (IRType*)builder.getWitnessTableType((IRType*)builder.emitSpecializeInst(
            builder.getTypeKind(),
            sharedContext->forwardDifferentiableInterfaceType,
            List<IRInst*>(higherOrderfwdDiffFn, builder.getVoidValue()))),
        kIROp_SynthesizedForwardDerivativeWitnessTable,
        1,
        &higherOrderfwdDiffFn);
    builder.createWitnessTableEntry(
        newWitnessTable,
        as<IRInterfaceRequirementEntry>(baseConformanceType->getOperand(1))->getRequirementKey(),
        higherOrderFwdDiffFwdWitness);

    auto higherOrderFwdDiffBwdWitness = builder.emitIntrinsicInst(
        (IRType*)builder.emitSpecializeInst(
            builder.getTypeKind(),
            sharedContext->backwardDifferentiableInterfaceType,
            List<IRInst*>(higherOrderfwdDiffFn, builder.getVoidValue())),
        kIROp_SynthesizedBackwardDerivativeWitnessTable,
        1,
        &higherOrderfwdDiffFn);
    builder.createWitnessTableEntry(
        newWitnessTable,
        as<IRInterfaceRequirementEntry>(baseConformanceType->getOperand(2))->getRequirementKey(),
        higherOrderFwdDiffBwdWitness);

    builder.addAnnotation(fwdDiffFunc, AnnotationKind::ForwardDerivative, higherOrderfwdDiffFn);
    builder.addAnnotation(
        fwdDiffFunc,
        AnnotationKind::FwdDiffForwardDerivativeWitnessTable,
        higherOrderFwdDiffFwdWitness);
    builder.addAnnotation(
        fwdDiffFunc,
        AnnotationKind::FwdDiffBackwardDerivativeWitnessTable,
        higherOrderFwdDiffBwdWitness);
    return newWitnessTable;
}

IRInst* maybeTranslateBackwardDerivativeWitness(
    AutoDiffSharedContext* sharedContext,
    DiagnosticSink* sink,
    IRSynthesizedBackwardDerivativeWitnessTable* translateInst)
{
    SLANG_UNUSED(sink);
    auto bwdDiffWitnessSynInst = as<IRSynthesizedBackwardDerivativeWitnessTable>(translateInst);
    auto baseFunc = bwdDiffWitnessSynInst->getOperand(0);
    auto baseConformanceType = cast<IRInterfaceType>(
        getGenericReturnVal(sharedContext->backwardDifferentiableInterfaceType));

    IRBuilder builder(sharedContext->moduleInst);
    builder.setInsertAfter(translateInst);
    auto newWitnessTable = builder.createWitnessTable(
        (IRType*)cast<IRWitnessTableType>(bwdDiffWitnessSynInst->getDataType())
            ->getConformanceType(),
        (IRType*)baseFunc);

    // The IBackwardDifferentiable requirements are addressed by built-in requirement *role*
    // rather than by operand position, so this is robust to the order in which the requirements
    // (and the relocated `BwdCallable : IBwdCallable` conformance) appear in the interface.
    IRInst* typeOperand = baseFunc->getFullType();

    auto contextType = builder.emitIntrinsicInst(
        builder.getTypeKind(),
        kIROp_BackwardDiffIntermediateContextType,
        1,
        &baseFunc);
    builder.createWitnessTableEntry(
        newWitnessTable,
        getInterfaceEntryByBuiltinRequirement(
            baseConformanceType,
            BuiltinRequirementKind::BwdCallableContextType)
            ->getRequirementKey(),
        contextType);
    {
        auto callableConformanceBaseType = cast<IRInterfaceType>(
            getGenericReturnVal(sharedContext->backwardCallableInterfaceType));

        auto callableConformanceType = builder.emitSpecializeInst(
            builder.getTypeKind(),
            sharedContext->backwardCallableInterfaceType,
            List<IRInst*>(baseFunc, builder.getVoidValue()));
        auto callableWitnessTable =
            builder.createWitnessTable((IRType*)callableConformanceType, (IRType*)contextType);

        IRInst* propFuncOperands[] = {typeOperand, contextType};
        auto propFunc = builder.emitIntrinsicInst(
            (IRType*)builder.emitIntrinsicInst(
                builder.getTypeKind(),
                kIROp_BwdCallableFuncType,
                2,
                propFuncOperands),
            kIROp_BackwardDifferentiatePropagate,
            1,
            &baseFunc);
        builder.createWitnessTableEntry(
            callableWitnessTable,
            getInterfaceEntryByBuiltinRequirement(
                callableConformanceBaseType,
                BuiltinRequirementKind::BwdCallablePropFunc)
                ->getRequirementKey(),
            propFunc);

        builder.createWitnessTableEntry(
            newWitnessTable,
            getInterfaceEntryByBuiltinRequirement(
                baseConformanceType,
                BuiltinRequirementKind::BwdCallableContextWitness)
                ->getRequirementKey(),
            callableWitnessTable);
    }

    // MinimalContext type (initially same as contextType).
    auto minimalContextType = builder.emitIntrinsicInst(
        builder.getTypeKind(),
        kIROp_BackwardDiffMinimalContextType,
        1,
        &baseFunc);
    builder.createWitnessTableEntry(
        newWitnessTable,
        getInterfaceEntryByBuiltinRequirement(
            baseConformanceType,
            BuiltinRequirementKind::MinimalContextType)
            ->getRequirementKey(),
        minimalContextType);

    // apply_bwd func.
    // ApplyForBwdFuncType<FType, MinimalContext> — second operand is MinimalContext.
    {
        IRInst* applyFuncTypeOperands[] = {typeOperand, minimalContextType};
        auto applyFunc = builder.emitBackwardDifferentiatePrimalInst(
            (IRType*)builder.emitIntrinsicInst(
                builder.getTypeKind(),
                kIROp_ApplyForBwdFuncType,
                2,
                applyFuncTypeOperands),
            baseFunc);
        builder.createWitnessTableEntry(
            newWitnessTable,
            getInterfaceEntryByBuiltinRequirement(
                baseConformanceType,
                BuiltinRequirementKind::BwdApplyFunc)
                ->getRequirementKey(),
            applyFunc);
    }

    // remat func.
    // RematFuncType<FType, MinimalContext, FullContext> — operands are minimalCtx, fullCtx.
    {
        IRInst* rematFuncTypeOperands[] = {typeOperand, minimalContextType, contextType};
        auto rematFunc = builder.emitIntrinsicInst(
            (IRType*)builder.emitIntrinsicInst(
                builder.getTypeKind(),
                kIROp_RematFuncType,
                3,
                rematFuncTypeOperands),
            kIROp_BackwardRemat,
            1,
            &baseFunc);
        builder.createWitnessTableEntry(
            newWitnessTable,
            getInterfaceEntryByBuiltinRequirement(
                baseConformanceType,
                BuiltinRequirementKind::BwdCallableRematFunc)
                ->getRequirementKey(),
            rematFunc);
    }

    {
        // bwd_diff (legacy) - should never be required, so we just emit a poison value.
        builder.createWitnessTableEntry(
            newWitnessTable,
            getInterfaceEntryByBuiltinRequirement(
                baseConformanceType,
                BuiltinRequirementKind::LegacyBackwardDerivativeFunc)
                ->getRequirementKey(),
            builder.getPoison(builder.getVoidType()));
    }

    return newWitnessTable;
}

} // namespace Slang
