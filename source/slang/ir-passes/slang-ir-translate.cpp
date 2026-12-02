#include "slang-ir-translate.h"

#include "slang-ir-loop-unroll.h"
#include "slang-ir-peephole.h"
#include "slang-ir-sccp.h"
#include "slang-ir-specialize.h"
#include "slang-ir-typeflow-specialize.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{


void initializeTranslationDictionary(IRModule* module)
{
    if (!module->getTranslationDict())
    {
        IRBuilder builder(module);
        builder.setInsertInto(module);
        auto dict = cast<IRCompilerDictionary>(
            builder.emitIntrinsicInst(builder.getVoidType(), kIROp_CompilerDictionary, 0, nullptr));
        module->setTranslationDict(dict);

        builder.setInsertInto(dict);
        builder.emitIntrinsicInst(builder.getVoidType(), kIROp_CompilerDictionaryScope, 0, nullptr);
    }
}

void clearTranslationDictionary(IRModule* module)
{
    if (auto translationDict = module->getTranslationDict())
    {
        translationDict->removeAndDeallocate();
    }
    module->setTranslationDict(nullptr);
}

IRInst* TranslationContext::maybeTranslateInst(IRInst* inst)
{
    IRBuilder builder(irModule);

    if (auto existingTranslation =
            builder.tryLookupCompilerDictionaryValue(irModule->getTranslationDict(), inst))
    {
        return existingTranslation;
    }

    auto memoize = [&](IRInst* resultInst)
    {
        builder.addCompilerDictionaryEntry(irModule->getTranslationDict(), inst, resultInst);
        return resultInst;
    };

    IRInst* translationResult = nullptr;
    IRBuilder subBuilder(inst->getModule());
    subBuilder.setInsertBefore(inst);

    switch (inst->getOp())
    {
        // For higher order differentiation, we can synthesize new tables for
        // conformance to IForwardDifferentiable and IBackwardDifferentiable
        //
    case kIROp_SynthesizedForwardDerivativeWitnessTable:
        {
            return memoize(maybeTranslateForwardDerivativeWitness(
                &autodiffContext,
                sink,
                cast<IRSynthesizedForwardDerivativeWitnessTable>(inst)));
        }
        break;
    case kIROp_SynthesizedBackwardDerivativeWitnessTable:
        {
            return memoize(maybeTranslateBackwardDerivativeWitness(
                &autodiffContext,
                sink,
                cast<IRSynthesizedBackwardDerivativeWitnessTable>(inst)));
        }
        break;
    case kIROp_MakeIDifferentiableWitness:
        {
            IRBuilder diffPairBuilder(autodiffContext.moduleInst);
            DifferentiableTypeConformanceContext ctx(&autodiffContext);
            auto baseType = inst->getOperand(0);
            SLANG_ASSERT(as<IRDifferentialPairTypeBase>(baseType));
            if (as<IRDifferentialPairType>(baseType))
            {
                return memoize(ctx.buildDifferentiablePairWitness(
                    &diffPairBuilder,
                    cast<IRDifferentialPairTypeBase>(baseType),
                    DiffConformanceKind::Value));
            }
            else if (as<IRDifferentialPtrPairType>(baseType))
            {
                return memoize(ctx.buildDifferentiablePairWitness(
                    &diffPairBuilder,
                    cast<IRDifferentialPtrPairType>(baseType),
                    DiffConformanceKind::Ptr));
            }
        }
        break;
    case kIROp_DifferentialOrNoneType:
        {
            auto witness = inst->getOperand(1);
            if (as<IRNoneWitnessTableElement>(witness))
                return memoize(subBuilder.getVoidType());

            auto witnessTable = as<IRWitnessTable>(witness);
            if (!witnessTable)
                return inst;

            // NoneWitness lowers to the existing void-to-void witness table. A generic
            // optional constraint stays symbolic until specialization supplies this table
            // or a concrete IDifferentiable conformance.
            if (as<IRVoidType>(witnessTable->getConformanceType()))
            {
                SLANG_RELEASE_ASSERT(as<IRVoidType>(witnessTable->getConcreteType()));
                return memoize(subBuilder.getVoidType());
            }

            auto differentialType = findWitnessTableEntry(
                witnessTable,
                subBuilder.getBuiltinRequirementKey(
                    (IRIntegerValue)BuiltinRequirementKind::DifferentialType));
            SLANG_RELEASE_ASSERT(differentialType);
            return memoize(differentialType);
        }
    // Translate special func-types.
    case kIROp_ApplyForBwdFuncType:
    case kIROp_ForwardDiffFuncType:
    case kIROp_BwdCallableFuncType:
    case kIROp_BackwardDiffFuncType:
    case kIROp_RematFuncType:
        {
            DifferentiableTypeConformanceContext ctx(&autodiffContext);
            translationResult = ctx.resolveType(&subBuilder, inst);
        }
        break;
    }

    switch (inst->getOp())
    {
    case kIROp_BackwardDifferentiate:
        {
            return memoize(maybeTranslateBackwardDerivative(
                &autodiffContext,
                sink,
                cast<IRBackwardDifferentiate>(inst)));
        }
        break;
    case kIROp_TrivialBackwardDifferentiate:
        {
            return memoize(maybeTranslateTrivialBackwardDerivative(
                &autodiffContext,
                sink,
                cast<IRTrivialBackwardDifferentiate>(inst)));
        }
        break;
    case kIROp_ForwardDifferentiate:
        {
            return memoize(maybeTranslateForwardDerivative(
                &autodiffContext,
                sink,
                cast<IRForwardDifferentiate>(inst)));
        }
        break;
    case kIROp_TrivialForwardDifferentiate:
        {
            return memoize(maybeTranslateTrivialForwardDerivative(
                &autodiffContext,
                sink,
                cast<IRTrivialForwardDifferentiate>(inst)));
        }
        break;
    case kIROp_BackwardFromLegacyBwdDiffFunc:
        {
            return memoize(maybeTranslateLegacyToNewBackwardDerivative(
                &autodiffContext,
                sink,
                cast<IRBackwardFromLegacyBwdDiffFunc>(inst)));
        }
    case kIROp_LegacyBackwardDifferentiate:
        {
            return memoize(maybeTranslateLegacyBackwardDerivative(
                &autodiffContext,
                sink,
                cast<IRLegacyBackwardDifferentiate>(inst)));
        }
    case kIROp_BackwardDifferentiatePrimal:
    case kIROp_BackwardRemat:
    case kIROp_BackwardDifferentiatePropagate:
    case kIROp_BackwardDiffIntermediateContextType:
    case kIROp_BackwardDiffMinimalContextType:
        {
            auto operand = inst->getOperand(0);

            auto bwdDiffInst =
                subBuilder.emitIntrinsicInst(nullptr, kIROp_BackwardDifferentiate, 1, &operand);

            // Translate the full 5-tuple result.
            auto translatedTuple = maybeTranslateInst(cast<IRBackwardDifferentiate>(bwdDiffInst));
            if (translatedTuple == bwdDiffInst)
                return (bwdDiffInst);

            SLANG_ASSERT(as<IRMakeTuple>(translatedTuple));
            switch (inst->getOp())
            {
            case kIROp_BackwardDifferentiatePrimal:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(0));
            case kIROp_BackwardRemat:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(1));
            case kIROp_BackwardDifferentiatePropagate:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(2));
            case kIROp_BackwardDiffIntermediateContextType:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(3));
            case kIROp_BackwardDiffMinimalContextType:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(4));
            default:
                SLANG_UNEXPECTED("unhandled backward differentiation case");
                break;
            }
        }
        break;
    case kIROp_TrivialBackwardDifferentiatePrimal:
    case kIROp_TrivialBackwardRemat:
    case kIROp_TrivialBackwardDifferentiatePropagate:
    case kIROp_TrivialBackwardDiffIntermediateContextType:
    case kIROp_TrivialBackwardDiffMinimalContextType:
        {
            auto operand = inst->getOperand(0);

            auto bwdDiffInst = subBuilder.emitIntrinsicInst(
                nullptr,
                kIROp_TrivialBackwardDifferentiate,
                1,
                &operand);

            // Translate the full 5-tuple result.
            auto translatedTuple =
                maybeTranslateInst(cast<IRTrivialBackwardDifferentiate>(bwdDiffInst));
            if (translatedTuple == bwdDiffInst)
                return (bwdDiffInst);

            SLANG_ASSERT(as<IRMakeTuple>(translatedTuple));
            switch (inst->getOp())
            {
            case kIROp_TrivialBackwardDifferentiatePrimal:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(0));
            case kIROp_TrivialBackwardRemat:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(1));
            case kIROp_TrivialBackwardDifferentiatePropagate:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(2));
            case kIROp_TrivialBackwardDiffIntermediateContextType:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(3));
            case kIROp_TrivialBackwardDiffMinimalContextType:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(4));
            default:
                SLANG_UNEXPECTED("unhandled trivial backward differentiation case");
                break;
            }
        }
        break;
    case kIROp_FunctionCopy:
        {
            auto funcOperand = inst->getOperand(0);
            translationResult = funcOperand;
        }
        break;
    case kIROp_BackwardContextFromLegacyBwdDiffFunc:
    case kIROp_BackwardPrimalFromLegacyBwdDiffFunc:
    case kIROp_BackwardRematFromLegacyBwdDiffFunc:
    case kIROp_BackwardPropagateFromLegacyBwdDiffFunc:
    case kIROp_BackwardMinimalContextFromLegacyBwdDiffFunc:
        {
            auto targetFunc = inst->getOperand(0);
            auto bwdDiffFunc = inst->getOperand(1);

            List<IRInst*> args;
            args.add(targetFunc);
            args.add(bwdDiffFunc);

            auto legacyToNewBwdDiffInst = subBuilder.emitIntrinsicInst(
                nullptr,
                kIROp_BackwardFromLegacyBwdDiffFunc,
                args.getCount(),
                args.getBuffer());

            // Translate the full 5-tuple result.
            auto translatedTuple =
                maybeTranslateInst(cast<IRBackwardFromLegacyBwdDiffFunc>(legacyToNewBwdDiffInst));
            if (translatedTuple == legacyToNewBwdDiffInst)
                return (legacyToNewBwdDiffInst);

            SLANG_ASSERT(as<IRMakeTuple>(translatedTuple));
            switch (inst->getOp())
            {
            case kIROp_BackwardPrimalFromLegacyBwdDiffFunc:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(0));
            case kIROp_BackwardRematFromLegacyBwdDiffFunc:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(1));
            case kIROp_BackwardPropagateFromLegacyBwdDiffFunc:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(2));
            case kIROp_BackwardContextFromLegacyBwdDiffFunc:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(3));
            case kIROp_BackwardMinimalContextFromLegacyBwdDiffFunc:
                return memoize(as<IRMakeTuple>(translatedTuple)->getOperand(4));
            default:
                SLANG_UNEXPECTED("unhandled legacy backward differentiation case");
                break;
            }
        }
        break;
    case kIROp_IdentityRemat:
        return memoize(maybeTranslateIdentityRemat(inst));
    default:
        break;
    }

    return translationResult;
}

IRInst* TranslationContext::maybeTranslateIdentityRemat(IRInst* inst)
{
    // Identity remat: MinimalContext == BwdCallable, so remat is the identity.
    // Build a function that takes (MinCtx, <original params>) and returns MinCtx.
    IRBuilder subBuilder(inst->getModule());
    subBuilder.setInsertBefore(inst);

    DifferentiableTypeConformanceContext ctx(&autodiffContext);
    auto funcType = cast<IRFuncType>(ctx.resolveType(&subBuilder, inst->getFullType()));
    SLANG_ASSERT(funcType->getParamCount() > 0);
    if (funcType->getParamCount() == 0)
        return inst;

    IRBuilder funcBuilder(subBuilder);
    auto func = funcBuilder.createFunc();
    func->setFullType(funcType);

    funcBuilder.setInsertInto(func);
    auto block = funcBuilder.emitBlock();
    funcBuilder.setInsertInto(block);

    // Emit parameters.
    List<IRParam*> params;
    for (UIndex i = 0; i < funcType->getParamCount(); ++i)
        params.add(funcBuilder.emitParam(funcType->getParamType(i)));

    // Return the first parameter (the MinimalContext).
    SLANG_ASSERT(params[0]->getDataType() == funcType->getResultType());
    funcBuilder.emitReturn(params[0]);

    return func;
}

static IRInst* specializeWitnessLookup(IRLookupWitnessMethod* lookupInst)
{
    // We can only specialize in the case where the lookup
    // is being done on a concrete witness table, and not
    // the result of a `specialize` instruction or other
    // operation that will yield such a table.
    //
    auto witnessTable = as<IRWitnessTable>(lookupInst->getWitnessTable());
    if (!witnessTable)
        return lookupInst;

    // Because we have a concrete witness table, we can
    // use it to look up the IR value that satisfies
    // the given interface requirement.
    //
    auto requirementKey = lookupInst->getRequirementKey();
    auto satisfyingVal = findWitnessTableEntry(witnessTable, requirementKey);

    lookupInst->replaceUsesWith(satisfyingVal);
    lookupInst->removeAndDeallocate();

    return satisfyingVal;
}

// Resolve any specialization and translations.
IRInst* _resolveInstRec(TranslationContext* ctx, IRInst* inst)
{
    if (!inst)
        return nullptr;

    // Don't attempt to resolve insts that are potentially recursive.
    if (as<IRInterfaceType>(inst) || as<IRWitnessTable>(inst))
    {
        return inst;
    }

    // IRParam is a function-scope value, not a type or specialization construct.
    // It can appear as an operand of ExtractExistentialType when interface-typed
    // entry-point params remain at function scope (e.g. CUDA compute).
    if (as<IRParam>(inst))
        return inst;

    IRBuilder builder(ctx->getModule());
    IRWeakUse* instRef = builder.getWeakUse(inst);

    // Make sure all operands are resolved.
    for (UInt i = 0; i < inst->getOperandCount(); ++i)
    {
        auto operand = inst->getOperand(i);
        ctx->resolveInst(operand);
    }

    // Extract effective inst post-resolution. (the inst may have changed).
    IRInst* instWithCanonicalOperands = instRef->getOperand(0);

    if (isEvaluableOpCode(instWithCanonicalOperands->getOp()))
    {
        if (auto constFoldedResult = tryConstantFoldInst(
                ctx->getModule(),
                ctx->getTargetProgram(),
                instWithCanonicalOperands))
        {
            instWithCanonicalOperands->replaceUsesWith(constFoldedResult);
            return constFoldedResult;
        }
        else
        {
            SLANG_UNEXPECTED(
                "Something went wrong.. a global inst with evaluable opcode should have been "
                "constant folded");
        }
    }
    else
    {
        switch (instWithCanonicalOperands->getOp())
        {
        case kIROp_SizeOf:
        case kIROp_AlignOf:
        case kIROp_GetArrayLength:
            if (tryReplaceInstUsesWithSimplifiedValue(
                    ctx->getTargetProgram(),
                    ctx->getModule(),
                    instWithCanonicalOperands))
            {
                return instRef->getOperand(0);
            }
            break;
        default:
            break;
        }
    }

    // At this point, we've resolved anything that can be translated & not in the global scope (i.e.
    // things like arithmetic operations)
    //
    // If the instruction is not at module scope, it cannot be resolved further.
    // This can happen when a generic is specialized with an existential/interface type,
    // producing function-local instructions that reach this resolution logic.
    // Return the instruction as-is and let later passes handle the diagnostic.
    //
    if (!as<IRModuleInst>(instWithCanonicalOperands->getParent()))
        return instWithCanonicalOperands;

    // TODO: Group these.
    if (as<IRTranslateBase>(instWithCanonicalOperands) ||
        as<IRTranslatedTypeBase>(instWithCanonicalOperands) ||
        as<IRForwardDiffFuncType>(instWithCanonicalOperands) ||
        as<IRBwdCallableFuncType>(instWithCanonicalOperands) ||
        as<IRApplyForBwdFuncType>(instWithCanonicalOperands) ||
        as<IRBackwardDiffFuncType>(instWithCanonicalOperands) ||
        as<IRDifferentialOrNoneType>(instWithCanonicalOperands))
    {
        auto translateInst = ctx->maybeTranslateInst(instWithCanonicalOperands);
        instWithCanonicalOperands->replaceUsesWith(translateInst);
        return translateInst;
    }

    // Assume at this point that we have a specializable inst with resolved operands.
    auto entry = builder.fetchCompilerDictionaryEntry(
        ctx->getModule()->getTranslationDict(),
        instWithCanonicalOperands);

    if (auto specializedInst = entry->getValue())
    {
        instWithCanonicalOperands->replaceUsesWith(specializedInst);
        return specializedInst;
    }

    auto memoize = [&](IRInst* resultInst)
    {
        builder.setCompilerDictionaryEntryValue(entry, resultInst);
        return resultInst;
    };

    switch (instWithCanonicalOperands->getOp())
    {
    case kIROp_Specialize:
        {
            if (!isSetSpecializedGeneric(instWithCanonicalOperands))
            {
                auto specInst = cast<IRSpecialize>(instWithCanonicalOperands);
                auto specResult =
                    specializeGeneric(ctx->getSpecializationContext(), specInst, false);

                if (specResult && as<IRGlobalValueWithCode>(specResult))
                {
                    // If we ended up with something that has code,
                    // specialization may have opened up simplification opportunities.
                    //

                    // Specialize any child instructions. This handles any non-hoistable
                    // instructions and peephole-style opportunities.
                    // TODO: Should this just run both specialization and peephole in a loop until
                    // we reach a fixed point?
                    specializeChildInsts(ctx->getSpecializationContext(), specResult);

                    // Fold any constants within the specialized code.
                    applySparseConditionalConstantPropagation(
                        specResult,
                        ctx->getTargetProgram(),
                        ctx->getSink(),
                        ctx);

                    if (!unrollLoopsInFunc(
                            ctx->getTargetProgram(),
                            ctx->getModule(),
                            as<IRGlobalValueWithCode>(specResult),
                            ctx->getSink()))
                        return nullptr;
                }

                auto currentSpecInst = as<IRSpecialize>(instRef->getOperand(0));
                if (specResult && currentSpecInst && specResult != currentSpecInst)
                    currentSpecInst->replaceUsesWith(specResult);

                // No need to memoize since specializeGeneric will already have memoized this.
                return specResult;
            }
            break;
        }
    case kIROp_LookupWitnessMethod:
        return memoize(
            specializeWitnessLookup(cast<IRLookupWitnessMethod>(instWithCanonicalOperands)));
    }

    // Only `set` insts are cached (the O(N) hot path; the other kinds reaching this fall-through
    // are non-monotonic). See `resolvedStructuralFixedPoints` for the whitelist rationale.
    if (as<IRSetBase>(instWithCanonicalOperands))
        ctx->recordStructuralFixedPoint(instWithCanonicalOperands);
    return instWithCanonicalOperands;
}

IRInst* TranslationContext::resolveInst(IRInst* inst)
{
    // Fast path: a recorded structural fixed point resolves to itself with no side
    // effects, so skip the (potentially O(operandCount)) operand re-walk. A null `inst`
    // needs no explicit guard: it can never have been recorded (`recordStructuralFixedPoint`
    // asserts `IRSetBase`), so the lookup just misses and the slow path below returns
    // nullptr as before. The entry is only valid while the inst remains attached to the
    // module; use SLANG_RELEASE_ASSERT (not SLANG_ASSERT, which compiles to an assume in
    // release) so a future caller that passes an inst removed/deallocated since it was
    // recorded fails loudly in every build rather than reading a stale pointer.
    if (resolvedStructuralFixedPoints.contains(inst))
    {
        SLANG_RELEASE_ASSERT(inst->getParent() && as<IRModuleInst>(inst->getParent()));
        return inst;
    }

    IRBuilder builder(irModule);
    while (auto resolvedInst = _resolveInstRec(this, inst))
    {
        if (resolvedInst == inst)
        {
            return resolvedInst;
        }

        inst = resolvedInst;
    }
    return nullptr;
}

}; // namespace Slang
