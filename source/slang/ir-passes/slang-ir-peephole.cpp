#include "slang-ir-peephole.h"

#include "core/slang-math.h"
#include "slang-ir-dominators.h"
#include "slang-ir-inst-pass-base.h"
#include "slang-ir-sccp.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/slang-target-program.h"

namespace Slang
{
// The block-param rule (`trySimplifyBlockParam` and the helpers it calls) uses these terms:
//
// - An *undefined* value is an `IRUndefined`: a `LoadFromUninitializedMemory` or a `Poison`. Any
//   other value is *defined*.
// - A *frozen* value is a `LoadFromUninitializedMemory`. Like LLVM's `freeze(undef)`, it yields one
//   arbitrary but fixed value that is not poison, and distinct frozen values may differ.
// - A frozen input of a param is *observed elsewhere* when it has a non-debug use other than the
//   argument that a branch passes to that param. Only frozen inputs are checked, because a `Poison`
//   is infectious and no use of it has to agree with the param.
// - To *refine* a frozen value is to replace all of its uses with one chosen value, which
//   `slang-ir-insts.lua` permits ("an optimization pass may freely decide on a particular value to
//   use and replace all uses of the instruction with that value").
// - *Correlation* holds when `p == a` is true on the `a` edge of `p = phi(a, ...)`. *Loop
//   stability* holds when `p = phi(entry: a, backedge: p)` sees the same `a` on every iteration.

/// Return whether every use of `value` other than a debug-info use is as the argument that a branch
/// into `block` passes to the param at `paramIndex`.
///
/// For a frozen value, such uses do not observe which arbitrary value it yields except through that
/// one param, so the param may be replaced by an independent fresh value without breaking
/// correlation. Passing the same value to another param slot, on the same branch or another one,
/// is another observing use.
static bool isUsedOnlyAsArgForParam(IRInst* value, IRBlock* block, UInt paramIndex)
{
    for (auto use = value->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        if (isDebugInfoInst(user))
            continue;
        auto branch = as<IRUnconditionalBranch>(user);
        if (!branch || branch->getTargetBlock() != block)
            return false;
        if (paramIndex >= branch->getArgCount() || use != branch->getArgs() + paramIndex)
            return false;
    }
    return true;
}

struct PeepholeContext : InstPassBase
{
    PeepholeContext(IRModule* inModule)
        : InstPassBase(inModule)
    {
    }

    bool changed = false;
    FloatingPointMode floatingPointMode = FloatingPointMode::Precise;
    bool removeOldInst = true;
    bool isInGeneric = false;
    bool isPrelinking = false;
    bool useFastAnalysis = false;

    TargetProgram* targetProgram;

    /// Replace the uses of `param` with `value` if `value` is visible at `param`, and return
    /// whether we did.
    ///
    /// A value outside every block (a constant, a global, a `Poison`) is visible whenever `param`
    /// is nested in its parent. A value defined in a block is visible only if it dominates `param`,
    /// which we check only when `useFastAnalysis` is off.
    bool tryForwardParam(IRParam* param, IRInst* value)
    {
        if (!param->hasUses())
            return false;
        if (!as<IRBlock>(value->getParent()) && isChildInstOf(param, value->getParent()))
        {
            param->replaceUsesWith(value);
            return true;
        }
        if (useFastAnalysis)
            return false;
        auto parentFunc = getParentFunc(param);
        if (!parentFunc)
            return false;
        auto domTree = parentFunc->getModule()->findOrCreateDominatorTree(parentFunc);
        if (!domTree->dominates(value, param))
            return false;
        param->replaceUsesWith(value);
        return true;
    }

    /// Return whether every use of `input`, a `LoadFromUninitializedMemory`, may instead use
    /// `value`.
    ///
    /// `input` yields one arbitrary value that is not poison, so `value` must never be poison, must
    /// be fixed for as long as `input` is, and must be visible at each use of `input`. A value that
    /// merely dominates `input` can still be poison on some path, as `select(c, 1, poison)` is when
    /// `c` is false. Refining to it would turn a path that only observed `input` into poison. We
    /// therefore accept only two kinds of value, both defined outside any function body and thus
    /// fixed for the whole invocation:
    ///
    /// - A literal constant. `Poison` is its own opcode, not an `IRConstant`. A constant whose type
    ///   is local to a function is hoisted into that function's body, so it is excluded.
    /// - A global shader parameter, which is set outside the shader and has one value per
    ///   invocation. A specialization constant with a default value is excluded: the default is a
    ///   lowered expression that may itself be poison, and it is the value used when the
    ///   application does not override it.
    bool canRefineUninitializedValueTo(IRInst* input, IRInst* value)
    {
        if (auto globalParam = as<IRGlobalParam>(value))
        {
            if (globalParam->findDecoration<IRDefaultValueDecoration>())
                return false;
        }
        else if (!as<IRConstant>(value) || getParentFunc(value))
        {
            return false;
        }
        for (auto use = input->firstUse; use; use = use->nextUse)
        {
            if (!isChildInstOf(use->getUser(), value->getParent()))
                return false;
        }
        return true;
    }

    /// Forward `param`, whose incoming `values` are `definedValue` and undefined values, to
    /// `definedValue`. A frozen input that is observed elsewhere is also refined to
    /// `definedValue`, so that those uses still agree with `param` on the edge that passes the
    /// input.
    ///
    /// Prelinking runs forward without refining, so that the front end's uninitialized-use check
    /// still sees each uninitialized value. That loses correlation for an observed input: for
    /// `t = phi(5, a)` with `a` also read elsewhere, `t` becomes `5` while `a` stays independent.
    /// This is a known limitation, tracked in https://github.com/shader-slang/slang/issues/13727,
    /// so the correlation that `trySimplifyBlockParam` keeps holds only outside prelinking.
    bool tryForwardDefinedValue(
        IRParam* param,
        IRBlock* block,
        UInt paramIndex,
        ShortList<IRInst*> const& values,
        IRInst* definedValue)
    {
        if (!param->hasUses())
            return false;
        ShortList<IRInst*> observedInputs;
        for (auto value : values)
        {
            if (as<IRLoadFromUninitializedMemory>(value) &&
                !isUsedOnlyAsArgForParam(value, block, paramIndex))
                observedInputs.add(value);
        }
        if (!isPrelinking)
        {
            for (auto input : observedInputs)
            {
                if (!canRefineUninitializedValueTo(input, definedValue))
                    return false;
            }
        }
        if (!tryForwardParam(param, definedValue))
            return false;
        if (!isPrelinking)
        {
            for (auto input : observedInputs)
                input->replaceUsesWith(definedValue);
        }
        return true;
    }

    /// Simplify `param`, a block param, using the values that the predecessors of its block pass
    /// to it, and return whether any uses were replaced. The param itself is never removed.
    ///
    /// Consider:
    ///
    ///     int p;
    ///     if (c) { int a; p = a; } else { int b; p = b; }
    ///
    /// On the `a` edge `p` equals `a`, so replacing `p` with an independent fresh value is only
    /// valid when nothing else observes `a` or `b`. We collect the distinct incoming values,
    /// ignoring `param` itself (a loop back edge), and decide by how many there are and how many
    /// of them are defined:
    ///
    /// - No value (an unreachable block, or a param fed only by itself): the param is kept.
    /// - One distinct value: it is forwarded, including a frozen value that every edge shares. A
    ///   loop header that receives `a` from the entry and itself from the back edge thus sees the
    ///   same `a` on every iteration, and no value is created in the header. Prelinking keeps the
    ///   param when that value is undefined.
    /// - Two or more distinct defined values: the param is kept.
    /// - One defined value `d` among undefined ones: `tryForwardDefinedValue` forwards the param
    ///   to `d`. Outside prelinking, it also refines each frozen input that is observed elsewhere
    ///   to `d`, which keeps correlation: `p == a` becomes `d == d`. If
    ///   `canRefineUninitializedValueTo` rejects that refinement, the param is kept.
    /// - Only undefined values: outside prelinking, and when no frozen input is observed
    ///   elsewhere, the param becomes one fresh `LoadFromUninitializedMemory` in the function's
    ///   entry block. That block runs once per invocation and dominates every use, so the value is
    ///   stable across loop iterations. Without this, phi elimination would create a local of the
    ///   param's type, which Khronos targets reject for a texture. The param is kept if its type
    ///   is defined inside the function, because the entry block cannot refer to it.
    ///
    /// Forwarding also requires the value to be visible at `param` (`tryForwardParam`), and a
    /// param without uses is never changed.
    ///
    /// Prelinking keeps undefined values apart because the front end's uninitialized-use check
    /// runs after the prelinking runs and reports each undefined value separately.
    ///
    /// Slang's SSA form has no critical edges, so every predecessor of a block with params ends
    /// in an unconditional branch that passes one argument per param.
    bool trySimplifyBlockParam(IRParam* param)
    {
        auto block = as<IRBlock>(param->getParent());
        if (!block)
            return false;
        auto code = as<IRGlobalValueWithCode>(block->getParent());
        if (!code)
            return false;
        auto paramIndexInBlock = getParamIndexInBlock(param);
        SLANG_ASSERT(paramIndexInBlock >= 0);
        auto paramIndex = UInt(paramIndexInBlock);

        ShortList<IRInst*> values;
        IRInst* definedValue = nullptr;
        for (auto pred : block->getPredecessors())
        {
            auto branch = cast<IRUnconditionalBranch>(pred->getTerminator());
            SLANG_ASSERT(branch->getArgCount() > paramIndex);
            auto arg = branch->getArg(paramIndex);
            if (arg == param || values.contains(arg))
                continue;
            if (!as<IRUndefined>(arg))
            {
                if (definedValue)
                    return false;
                definedValue = arg;
            }
            values.add(arg);
        }
        if (values.getCount() == 0)
            return false;

        if (values.getCount() == 1)
        {
            if (isPrelinking && !definedValue)
                return false;
            return tryForwardParam(param, values[0]);
        }

        if (definedValue)
            return tryForwardDefinedValue(param, block, paramIndex, values, definedValue);

        if (isPrelinking)
            return false;
        for (auto value : values)
        {
            if (as<IRLoadFromUninitializedMemory>(value) &&
                !isUsedOnlyAsArgForParam(value, block, paramIndex))
                return false;
        }

        // The fresh value is placed in the entry block, so its type must not be defined inside
        // this function's body.
        auto type = param->getFullType();
        if (isChildInstOf(type, code) || !param->hasUses())
            return false;
        IRBuilder builder(module);
        IRBuilderSourceLocRAII srcLocRAII(&builder, param->sourceLoc);
        builder.setInsertBefore(code->getFirstBlock()->getFirstOrdinaryInst());
        auto undefinedValue = builder.emitLoadFromUninitializedMemory(type);
        copyNameHintAndDebugDecorations(undefinedValue, param);
        param->replaceUsesWith(undefinedValue);
        return true;
    }

    void maybeRemoveOldInst(IRInst* inst)
    {
        if (removeOldInst)
            inst->removeAndDeallocate();
    }

    /// Return the texture type of a combined texture-sampler of type `combinedType`, that is the
    /// same texture type with its combined flag cleared. It is the type that `__getTexture()`
    /// returns.
    IRType* getTextureTypeOfCombined(IRBuilder& builder, IRTextureTypeBase* combinedType)
    {
        List<IRInst*> operands;
        for (UInt i = 0; i < combinedType->getOperandCount(); i++)
            operands.add(combinedType->getOperand(i));
        auto isCombined = combinedType->getIsCombinedInst();
        operands[kCoreModule_TextureIsCombinedParameterIndex] =
            builder.getIntValue(isCombined->getDataType(), 0);
        return builder.getType(combinedType->getOp(), operands.getCount(), operands.getBuffer());
    }

    bool tryFoldElementExtractFromUpdateInst(IRInst* inst)
    {
        bool isAccessChainEqual = false;
        bool isAccessChainNotEqual = false;
        List<IRInst*> chainKey;
        IRInst* chainNode = inst;
        for (;;)
        {
            switch (chainNode->getOp())
            {
            case kIROp_FieldExtract:
            case kIROp_GetElement:
                chainKey.add(chainNode->getOperand(1));
                chainNode = chainNode->getOperand(0);
                continue;
            }
            break;
        }
        chainKey.reverse();
        if (auto updateInst = as<IRUpdateElement>(chainNode))
        {
            // If we see an extract(updateElement(x, accessChain, val), accessChain), then
            // we can replace the inst with val.

            if (updateInst->getAccessKeyCount() > (UInt)chainKey.getCount())
                return false;

            isAccessChainEqual = true;
            for (UInt i = 0; i < updateInst->getAccessKeyCount(); i++)
            {
                if (updateInst->getAccessKey(i) != chainKey[i])
                {
                    isAccessChainEqual = false;
                    if (as<IRStructKey>(chainKey[i]))
                    {
                        isAccessChainNotEqual = true;
                        break;
                    }
                    else
                    {
                        if (auto constIndex1 = as<IRIntLit>(updateInst->getAccessKey(i)))
                        {
                            if (auto constIndex2 = as<IRIntLit>(chainKey[i]))
                            {
                                if (constIndex1->getValue() != constIndex2->getValue())
                                {
                                    isAccessChainNotEqual = true;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if (isAccessChainEqual)
            {
                auto remainingKeys = chainKey.getArrayView(
                    updateInst->getAccessKeyCount(),
                    chainKey.getCount() - updateInst->getAccessKeyCount());
                if (remainingKeys.getCount() == 0)
                {
                    inst->replaceUsesWith(updateInst->getElementValue());
                    maybeRemoveOldInst(inst);
                    return true;
                }
                else if (remainingKeys.getCount() > 0)
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                    builder.setInsertBefore(inst);
                    auto newValue =
                        builder.emitElementExtract(updateInst->getElementValue(), remainingKeys);
                    inst->replaceUsesWith(newValue);
                    maybeRemoveOldInst(inst);
                    return true;
                }
            }
            else if (isAccessChainNotEqual)
            {
                // If we see an extract(updateElement(x, accessChain, val), accessChain2), where
                // accessChain!=accessChain2, then we can replace the inst with extract(x,
                // accessChain2).
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                auto newInst =
                    builder.emitElementExtract(updateInst->getOldValue(), chainKey.getArrayView());
                inst->replaceUsesWith(newInst);
                maybeRemoveOldInst(inst);
                return true;
            }
        }
        return false;
    }

    bool hasNestedFlattenablePackOperand(IRInst* packLikeInst)
    {
        for (UInt i = 0; i < packLikeInst->getOperandCount(); i++)
        {
            auto op = packLikeInst->getOperand(i);
            switch (op->getOp())
            {
            case kIROp_MakeValuePack:
            case kIROp_Expand:
            case kIROp_TypePack:
            case kIROp_ExpandTypeOrVal:
            case kIROp_TrimFirstOfPack:
            case kIROp_TrimLastOfPack:
            case kIROp_ShapeConcat:
            case kIROp_ShapePermute:
            case kIROp_ShapeSwap:
            case kIROp_ShapeReduce:
                return true;
            default:
                break;
            }
        }
        return false;
    }

    bool isConcreteShapePack(IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_MakeValuePack:
        case kIROp_MakeTuple:
            return !hasNestedFlattenablePackOperand(inst);
        default:
            return false;
        }
    }

    // Rewrites a numeric cast of a vector or matrix built from scalar literals into the same
    // vector or matrix built from casted literals, and returns whether it rewrote `inst`.
    //
    // Consider this module-scope constant, compiled with the default column-major layout:
    //
    //     static const row_major float2x2 m = float2x2(0, 1, 2, 3);
    //
    // Lowering produces `floatCast(makeMatrix(0.0f, 1.0f, 2.0f, 3.0f))`, because the initializer
    // has the default layout and the declaration does not. Scalar casts of literals are folded by
    // SCCP, but SCCP does not look through `makeVector` and `makeMatrix`, so the cast survives.
    // The CPP and CUDA emitters then keep both instructions as separate globals, and the
    // `__device__` initializer of the cast is dynamic, which NVRTC rejects.
    //
    // We rewrite the cast as `makeMatrix(floatCast(0.0f), ...)` of the destination type. SCCP
    // folds the scalar casts, so the result is one constant that every target can emit in place.
    // We handle only operands that are all scalar literals, in which case each operand is one
    // element and the cast applies to each element independently.
    bool tryFoldCastOfConstantVectorOrMatrix(IRInst* inst)
    {
        auto source = inst->getOperand(0);
        if (source->getOp() != kIROp_MakeVector && source->getOp() != kIROp_MakeMatrix)
            return false;
        if (!as<IRVectorType>(inst->getDataType()) && !as<IRMatrixType>(inst->getDataType()))
            return false;
        auto destType = inst->getDataType();
        auto destElementType = as<IRMatrixType>(destType) ? getMatrixElementType(destType)
                                                          : getVectorElementType(destType);

        for (UInt i = 0; i < source->getOperandCount(); i++)
        {
            if (!as<IRConstant>(source->getOperand(i)))
                return false;
        }

        IRBuilder builder(module);
        IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
        builder.setInsertBefore(inst);
        List<IRInst*> elements;
        for (UInt i = 0; i < source->getOperandCount(); i++)
        {
            auto element = source->getOperand(i);
            elements.add(builder.emitIntrinsicInst(destElementType, inst->getOp(), 1, &element));
        }
        auto result = builder.emitIntrinsicInst(
            inst->getDataType(),
            source->getOp(),
            elements.getCount(),
            elements.getBuffer());
        inst->replaceUsesWith(result);
        maybeRemoveOldInst(inst);
        return true;
    }

    bool tryOptimizeArithmeticInst(IRInst* inst)
    {
        bool allowUnsafeOptimizations =
            (floatingPointMode == FloatingPointMode::Fast ||
             isIntegralScalarOrCompositeType(inst->getDataType()));

        auto tryReplace = [&](IRInst* replacement) -> bool
        {
            if (replacement->getFullType() != inst->getFullType())
            {
                // If the operand type is different from result type,
                // we try to convert for some known cases.
                if (auto vectorType = as<IRVectorType>(inst->getFullType()))
                {
                    if (vectorType->getElementType() != replacement->getFullType())
                        return false;
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    replacement =
                        builder.emitMakeVectorFromScalar(inst->getFullType(), replacement);
                }
                else
                {
                    return false;
                }
            }

            inst->replaceUsesWith(replacement);
            maybeRemoveOldInst(inst);
            return true;
        };

        switch (inst->getOp())
        {
        case kIROp_Add:
        case kIROp_ConstexprAdd:
            if (isZero(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(1));
            }
            else if (isZero(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(0));
            }
            break;
        case kIROp_Sub:
        case kIROp_ConstexprSub:
            if (isZero(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (inst->getOperand(0) == inst->getOperand(1))
            {
                IRBuilder builder(inst);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                return tryReplace(builder.emitDefaultConstruct(inst->getDataType()));
            }
            break;
        case kIROp_Mul:
        case kIROp_ConstexprMul:
            if (isOne(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(1));
            }
            else if (isOne(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (allowUnsafeOptimizations && isZero(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (allowUnsafeOptimizations && isZero(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(1));
            }
            break;
        case kIROp_Div:
        case kIROp_ConstexprDiv:
            if (allowUnsafeOptimizations && isZero(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (isOne(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(0));
            }
            break;
        case kIROp_And:
        case kIROp_ConstexprAnd:
            if (isZero(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (isZero(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(1));
            }
            else if (isOne(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (isOne(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(1));
            }
            break;
        case kIROp_Or:
        case kIROp_ConstexprOr:
            if (isZero(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(1));
            }
            else if (isZero(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(0));
            }
            else if (isOne(inst->getOperand(1)))
            {
                return tryReplace(inst->getOperand(1));
            }
            else if (isOne(inst->getOperand(0)))
            {
                return tryReplace(inst->getOperand(0));
            }
            break;
        }
        return false;
    }

    void processInst(IRInst* inst)
    {
        if (as<IRGlobalValueWithCode>(inst))
        {
            if (auto fpModeDecor = inst->findDecoration<IRFloatingPointModeOverrideDecoration>())
                floatingPointMode = fpModeDecor->getFloatingPointMode();
        }

        switch (inst->getOp())
        {
        case kIROp_AlignOf:
        case kIROp_SizeOf:
            {
                if (!targetProgram)
                    break;

                // Save the alignment information and exit early if it is invalid
                IRSizeAndAlignment sizeAlignment;
                IRType* baseType = nullptr;
                if (auto t = as<IRType>(inst->getOperand(0)))
                    baseType = t;
                else
                    baseType = inst->getOperand(0)->getDataType();

                IRTypeLayoutRules* layoutRules = IRTypeLayoutRules::getNatural();

                if (inst->getOperandCount() >= 2)
                {
                    auto layoutOp = inst->getOperand(1)->getOp();

                    auto ruleName =
                        getTypeLayoutRuleNameFromOp(layoutOp, IRTypeLayoutRuleName::Natural);

                    if (!ruleName.has_value())
                        break;

                    layoutRules = IRTypeLayoutRules::get(ruleName.value());
                }

                // Special handling for DescriptorHandleType - its size/alignment is
                // target-dependent
                if (as<IRDescriptorHandleType>(baseType))
                {
                    bool hasBindlessTextureNV =
                        targetProgram->getTargetReq()->getTargetCaps().implies(
                            CapabilityAtom::spvBindlessTextureNV);
                    bool useUint64 =
                        isDescriptorHandleRepresentedAsUInt64(baseType, hasBindlessTextureNV);

                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                    builder.setInsertBefore(inst);

                    // Get the underlying type based on the handle's representation:
                    // - uint64_t for texture/sampler kinds under spvBindlessTextureNV
                    // - uint2 otherwise
                    IRType* underlyingType;
                    if (useUint64)
                    {
                        underlyingType = builder.getUInt64Type();
                    }
                    else
                    {
                        auto uintType = builder.getUIntType();
                        underlyingType = builder.getVectorType(uintType, 2);
                    }

                    // A handle's size/alignment must match its underlying representation under the
                    // requested layout rule, not always the natural rule: a `uint2` handle has
                    // std430/std140 alignment 8 but natural alignment 4.
                    IRSizeAndAlignment sizeAlign;
                    if (SLANG_FAILED(getSizeAndAlignment(
                            targetProgram->getTargetReq(),
                            layoutRules,
                            underlyingType,
                            &sizeAlign)))
                        break;

                    IRIntegerValue value =
                        (inst->getOp() == kIROp_AlignOf) ? sizeAlign.alignment : sizeAlign.size;

                    auto resultVal = builder.getIntValue(inst->getDataType(), value);
                    inst->replaceUsesWith(resultVal);
                    maybeRemoveOldInst(inst);
                    changed = true;
                    break;
                }

                if (SLANG_FAILED(getSizeAndAlignment(
                        targetProgram->getTargetReq(),
                        layoutRules,
                        baseType,
                        &sizeAlignment)))
                    break;
                if (sizeAlignment.size == IRSizeAndAlignment::kIndeterminateSize)
                    break;

                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                builder.setInsertBefore(inst);
                IRInst* resultVal = nullptr;
                if (inst->getOp() == kIROp_AlignOf)
                    resultVal = builder.getIntValue(inst->getDataType(), sizeAlignment.alignment);
                else
                    resultVal = builder.getIntValue(inst->getDataType(), sizeAlignment.size);
                inst->replaceUsesWith(resultVal);
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_GetArrayLength:
            if (auto arrayType = as<IRArrayType>(inst->getOperand(0)->getDataType()))
            {
                inst->replaceUsesWith(arrayType->getElementCount());
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_GetResultError:
            if (inst->getOperand(0)->getOp() == kIROp_MakeResultError)
            {
                inst->replaceUsesWith(inst->getOperand(0)->getOperand(0));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_GetResultValue:
            if (inst->getOperand(0)->getOp() == kIROp_MakeResultValue)
            {
                inst->replaceUsesWith(inst->getOperand(0)->getOperand(0));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_IsResultError:
            if (inst->getOperand(0)->getOp() == kIROp_MakeResultError)
            {
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                inst->replaceUsesWith(builder.getBoolValue(true));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            else if (inst->getOperand(0)->getOp() == kIROp_MakeResultValue)
            {
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                inst->replaceUsesWith(builder.getBoolValue(false));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_GetTupleElement:
            switch (inst->getOperand(0)->getOp())
            {
            case kIROp_MakeTuple:
            case kIROp_MakeValuePack:
            case kIROp_MakeWitnessPack:
            case kIROp_TypePack:
                {
                    auto base = inst->getOperand(0);
                    auto element = inst->getOperand(1);

                    // Bail if any operand is a nested pack or expand —
                    // the flattening peephole must run first.
                    if (hasNestedFlattenablePackOperand(base))
                        break;

                    if (auto intLit = as<IRIntLit>(element))
                    {
                        UInt index = (UInt)intLit->value.intVal;
                        if (index < base->getOperandCount())
                        {
                            inst->replaceUsesWith(base->getOperand(index));
                            maybeRemoveOldInst(inst);
                            changed = true;
                        }
                    }
                    break;
                }
            default:
                break;
            }
            break;
        case kIROp_ExtractFirstFromPack:
        case kIROp_ExtractLastFromPack:
            {
                auto base = inst->getOperand(0);
                bool useLast = inst->getOp() == kIROp_ExtractLastFromPack;
                IRInst* replacement = nullptr;

                bool isValueLikePack =
                    base->getOp() == kIROp_MakeValuePack || base->getOp() == kIROp_MakeTuple;
                bool isTypeLikePack =
                    base->getOp() == kIROp_TypePack || base->getOp() == kIROp_TupleType;
                bool isWitnessLikePack = base->getOp() == kIROp_MakeWitnessPack;

                if ((isValueLikePack || isTypeLikePack || isWitnessLikePack) &&
                    !hasNestedFlattenablePackOperand(base) && base->getOperandCount() > 0)
                {
                    auto index = useLast ? base->getOperandCount() - 1 : 0;
                    replacement = base->getOperand(index);
                }

                if (replacement)
                {
                    inst->replaceUsesWith(replacement);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_TrimFirstOfPack:
        case kIROp_TrimLastOfPack:
            {
                auto base = inst->getOperand(0);
                bool trimLast = inst->getOp() == kIROp_TrimLastOfPack;

                auto buildSlicedPack = [&](IRInst* packInst, IROp typeOp, IROp packOp) -> IRInst*
                {
                    if (hasNestedFlattenablePackOperand(packInst))
                        return nullptr;

                    UInt operandCount = packInst->getOperandCount();
                    UInt start = trimLast ? 0u : (operandCount > 0 ? 1u : 0u);
                    UInt end = trimLast && operandCount > 0 ? operandCount - 1 : operandCount;
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                    builder.setInsertBefore(inst);

                    ShortList<IRInst*> slicedOperands;
                    ShortList<IRType*> slicedTypes;
                    for (UInt i = start; i < end; ++i)
                    {
                        auto operand = packInst->getOperand(i);
                        slicedOperands.add(operand);
                        slicedTypes.add(
                            (IRType*)(packOp == kIROp_Invalid ? operand : operand->getFullType()));
                    }

                    IRType* resultType = typeOp == kIROp_TupleType
                                             ? static_cast<IRType*>(builder.getTupleType(
                                                   slicedTypes.getCount(),
                                                   slicedTypes.getArrayView().getBuffer()))
                                             : static_cast<IRType*>(builder.getTypePack(
                                                   slicedTypes.getCount(),
                                                   slicedTypes.getArrayView().getBuffer()));

                    if (packOp == kIROp_Invalid)
                        return resultType;

                    return builder.emitIntrinsicInst(
                        resultType,
                        packOp,
                        slicedOperands.getCount(),
                        slicedOperands.getArrayView().getBuffer());
                };

                IRInst* replacement = nullptr;
                switch (base->getOp())
                {
                case kIROp_MakeValuePack:
                    replacement = buildSlicedPack(base, kIROp_TypePack, kIROp_MakeValuePack);
                    break;
                case kIROp_MakeTuple:
                    replacement = buildSlicedPack(base, kIROp_TupleType, kIROp_MakeTuple);
                    break;
                case kIROp_TypePack:
                    replacement = buildSlicedPack(base, kIROp_TypePack, kIROp_Invalid);
                    break;
                case kIROp_TupleType:
                    replacement = buildSlicedPack(base, kIROp_TupleType, kIROp_Invalid);
                    break;
                case kIROp_MakeWitnessPack:
                    replacement = buildSlicedPack(base, kIROp_TypePack, kIROp_MakeWitnessPack);
                    break;
                default:
                    break;
                }

                if (replacement)
                {
                    inst->replaceUsesWith(replacement);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_ShapeConcat:
            {
                auto leftPack = inst->getOperand(0);
                auto rightPack = inst->getOperand(1);
                auto axis = inst->getOperand(2);

                if (isConcreteShapePack(leftPack) && isConcreteShapePack(rightPack) &&
                    leftPack->getOperandCount() == rightPack->getOperandCount())
                {
                    Int64 axisValue = 0;
                    if (tryGetConstantIntLit(axis, axisValue) && axisValue >= 0 &&
                        (UInt)axisValue < leftPack->getOperandCount())
                    {
                        IRBuilder builder(module);
                        IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                        builder.setInsertBefore(inst);

                        ShortList<IRInst*> resultElements;
                        bool canFold = true;
                        for (UInt i = 0; i < leftPack->getOperandCount(); ++i)
                        {
                            auto leftElement = leftPack->getOperand(i);
                            auto rightElement = rightPack->getOperand(i);
                            if (i == (UInt)axisValue)
                            {
                                resultElements.add(builder.emitAdd(
                                    as<IRType>(leftElement->getDataType()),
                                    leftElement,
                                    rightElement));
                            }
                            else if (areKnownEqualShapeElements(leftElement, rightElement))
                            {
                                resultElements.add(leftElement);
                            }
                            else
                            {
                                canFold = false;
                                break;
                            }
                        }

                        if (canFold)
                        {
                            if (auto replacement = emitPackLike(
                                    module,
                                    inst,
                                    resultElements.getArrayView().arrayView))
                            {
                                inst->replaceUsesWith(replacement);
                                maybeRemoveOldInst(inst);
                                changed = true;
                            }
                        }
                    }
                }
            }
            break;
        case kIROp_ShapePermute:
            {
                auto valuePack = inst->getOperand(0);
                auto orderPack = inst->getOperand(1);
                if (isConcreteShapePack(valuePack) && isConcreteShapePack(orderPack) &&
                    valuePack->getOperandCount() == orderPack->getOperandCount())
                {
                    List<bool> seen;
                    seen.setCount(valuePack->getOperandCount());
                    for (Index i = 0; i < seen.getCount(); ++i)
                        seen[i] = false;

                    ShortList<IRInst*> resultElements;
                    bool canFold = true;
                    for (UInt i = 0; i < orderPack->getOperandCount(); ++i)
                    {
                        Int64 orderIndex = 0;
                        if (!tryGetConstantIntLit(orderPack->getOperand(i), orderIndex) ||
                            orderIndex < 0 || (UInt)orderIndex >= valuePack->getOperandCount() ||
                            seen[(Index)orderIndex])
                        {
                            canFold = false;
                            break;
                        }

                        seen[(Index)orderIndex] = true;
                        resultElements.add(valuePack->getOperand((UInt)orderIndex));
                    }

                    if (canFold)
                    {
                        if (auto replacement =
                                emitPackLike(module, inst, resultElements.getArrayView().arrayView))
                        {
                            inst->replaceUsesWith(replacement);
                            maybeRemoveOldInst(inst);
                            changed = true;
                        }
                    }
                }
            }
            break;
        case kIROp_ShapeSwap:
            {
                auto valuePack = inst->getOperand(0);
                auto dim0 = inst->getOperand(1);
                auto dim1 = inst->getOperand(2);

                if (isConcreteShapePack(valuePack))
                {
                    Int64 dim0Value = 0;
                    Int64 dim1Value = 0;
                    if (tryGetConstantIntLit(dim0, dim0Value) &&
                        tryGetConstantIntLit(dim1, dim1Value))
                    {
                        if (dim0Value == dim1Value)
                        {
                            inst->replaceUsesWith(valuePack);
                            maybeRemoveOldInst(inst);
                            changed = true;
                            break;
                        }

                        if (dim0Value >= 0 && dim1Value >= 0 &&
                            (UInt)dim0Value < valuePack->getOperandCount() &&
                            (UInt)dim1Value < valuePack->getOperandCount())
                        {
                            ShortList<IRInst*> resultElements;
                            for (UInt i = 0; i < valuePack->getOperandCount(); ++i)
                            {
                                if (i == (UInt)dim0Value)
                                    resultElements.add(valuePack->getOperand((UInt)dim1Value));
                                else if (i == (UInt)dim1Value)
                                    resultElements.add(valuePack->getOperand((UInt)dim0Value));
                                else
                                    resultElements.add(valuePack->getOperand(i));
                            }

                            if (auto replacement = emitPackLike(
                                    module,
                                    inst,
                                    resultElements.getArrayView().arrayView))
                            {
                                inst->replaceUsesWith(replacement);
                                maybeRemoveOldInst(inst);
                                changed = true;
                            }
                        }
                    }
                }
            }
            break;
        case kIROp_ShapeReduce:
            {
                auto valuePack = inst->getOperand(0);
                auto axis = inst->getOperand(1);

                if (isConcreteShapePack(valuePack))
                {
                    Int64 axisValue = 0;
                    if (tryGetConstantIntLit(axis, axisValue) && axisValue >= 0 &&
                        (UInt)axisValue < valuePack->getOperandCount())
                    {
                        IRBuilder builder(module);
                        IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                        builder.setInsertBefore(inst);

                        ShortList<IRInst*> resultElements;
                        for (UInt i = 0; i < valuePack->getOperandCount(); ++i)
                        {
                            if (i == (UInt)axisValue)
                            {
                                resultElements.add(builder.getIntValue(
                                    as<IRType>(valuePack->getOperand(i)->getDataType()),
                                    1));
                            }
                            else
                            {
                                resultElements.add(valuePack->getOperand(i));
                            }
                        }

                        if (auto replacement =
                                emitPackLike(module, inst, resultElements.getArrayView().arrayView))
                        {
                            inst->replaceUsesWith(replacement);
                            maybeRemoveOldInst(inst);
                            changed = true;
                        }
                    }
                }
            }
            break;
        case kIROp_MakeTuple:
        case kIROp_MakeValuePack:
            {
                // Flatten nested MakeValuePack operands.
                bool hasNestedPack = false;
                for (UInt i = 0; i < inst->getOperandCount(); i++)
                {
                    if (as<IRMakeValuePack>(inst->getOperand(i)))
                    {
                        hasNestedPack = true;
                        break;
                    }
                }
                if (hasNestedPack)
                {
                    ShortList<IRInst*> flatOperands;
                    for (UInt i = 0; i < inst->getOperandCount(); i++)
                    {
                        auto operand = inst->getOperand(i);
                        if (auto nestedPack = as<IRMakeValuePack>(operand))
                        {
                            for (UInt j = 0; j < nestedPack->getOperandCount(); j++)
                                flatOperands.add(nestedPack->getOperand(j));
                        }
                        else
                        {
                            flatOperands.add(operand);
                        }
                    }
                    IRBuilder builder(module);
                    builder.setInsertBefore(inst);
                    IRInst* newInst = nullptr;
                    if (inst->getOp() == kIROp_MakeValuePack)
                        newInst = builder.emitMakeValuePack(
                            (UInt)flatOperands.getCount(),
                            flatOperands.getArrayView().getBuffer());
                    else
                        newInst = builder.emitMakeTuple(
                            (UInt)flatOperands.getCount(),
                            flatOperands.getArrayView().getBuffer());
                    inst->replaceUsesWith(newInst);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_MakeCoopVectorFromValuePack:
            {
                const auto pack = inst->getOperand(0);
                if (const auto packType = as<IRTypePack>(pack->getDataType()))
                {
                    IRBuilder builder(inst);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    List<IRInst*> args;
                    for (UInt j = 0; j < packType->getOperandCount(); ++j)
                    {
                        const auto e = builder.emitGetTupleElement(
                            cast<IRType>(packType->getOperand(j)),
                            pack,
                            j);
                        args.add(e);
                    }
                    const auto cvt = inst->getFullType();
                    const auto v = builder.emitMakeCoopVector(cvt, args.getCount(), args.begin());
                    inst->replaceUsesWith(v);
                    inst->removeAndDeallocate();
                }
            }
            break;
        case kIROp_FieldExtract:
            if (inst->getOperand(0)->getOp() == kIROp_MakeStruct)
            {
                auto field = as<IRFieldExtract>(inst)->field.get();
                Index fieldIndex = -1;
                auto structType = as<IRStructType>(inst->getOperand(0)->getDataType());
                if (structType)
                {
                    Index i = 0;
                    for (auto sfield : structType->getFields())
                    {
                        // skip the void field
                        if (as<IRVoidType>(sfield->getFieldType()))
                        {
                            continue;
                        }

                        if (sfield->getKey() == field)
                        {
                            fieldIndex = i;
                            break;
                        }
                        i++;
                    }
                    if (fieldIndex != -1 &&
                        fieldIndex < (Index)inst->getOperand(0)->getOperandCount())
                    {
                        inst->replaceUsesWith(inst->getOperand(0)->getOperand((UInt)fieldIndex));
                        maybeRemoveOldInst(inst);
                        changed = true;
                    }
                }
            }
            else
            {
                changed |= tryFoldElementExtractFromUpdateInst(inst);
            }
            break;
        case kIROp_GetElement:
            if (inst->getOperand(0)->getOp() == kIROp_MakeArray)
            {
                auto index = as<IRIntLit>(as<IRGetElement>(inst)->getIndex());
                if (!index)
                    break;
                auto opCount = inst->getOperand(0)->getOperandCount();
                if ((UInt)index->getValue() < opCount)
                {
                    inst->replaceUsesWith(inst->getOperand(0)->getOperand((UInt)index->getValue()));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            else if (inst->getOperand(0)->getOp() == kIROp_MakeVector)
            {
                auto index = as<IRIntLit>(as<IRGetElement>(inst)->getIndex());
                if (!index)
                    break;
                auto opCount = inst->getOperand(0)->getOperandCount();
                IRIntegerValue startIndex = 0;
                for (UInt i = 0; i < opCount; i++)
                {
                    auto element = inst->getOperand(0)->getOperand(i);
                    // An operand can be a vector or a Metal packed vector. Both have an element
                    // count, and the packed vector is converted to a vector by the `MakeVector`.
                    IRInst* elementCount = nullptr;
                    if (auto elementVecType = as<IRVectorType>(element->getDataType()))
                        elementCount = elementVecType->getElementCount();
                    else if (auto packedType = as<IRMetalPackedVectorType>(element->getDataType()))
                        elementCount = packedType->getElementCount();
                    if (elementCount)
                    {
                        auto vecSize = as<IRIntLit>(elementCount);
                        if (!vecSize)
                            break;
                        if (index->getValue() >= startIndex &&
                            index->getValue() < startIndex + vecSize->getValue())
                        {
                            IRBuilder builder(module);
                            IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                            builder.setInsertBefore(inst);
                            auto newElement = builder.emitElementExtract(
                                element,
                                builder.getIntValue(
                                    builder.getIntType(),
                                    index->getValue() - startIndex));
                            inst->replaceUsesWith(newElement);
                            maybeRemoveOldInst(inst);
                            changed = true;
                            break;
                        }
                        startIndex += vecSize->getValue();
                    }
                    else
                    {
                        if (startIndex == index->getValue())
                        {
                            inst->replaceUsesWith(element);
                            maybeRemoveOldInst(inst);
                            changed = true;
                            break;
                        }
                        startIndex++;
                    }
                }
            }
            else if (
                inst->getOperand(0)->getOp() == kIROp_MakeArrayFromElement ||
                inst->getOperand(0)->getOp() == kIROp_MakeVectorFromScalar)
            {
                inst->replaceUsesWith(inst->getOperand(0)->getOperand(0));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            else
            {
                changed |= tryFoldElementExtractFromUpdateInst(inst);
            }
            break;
        case kIROp_UpdateElement:
            {
                auto updateInst = as<IRUpdateElement>(inst);
                if (updateInst->getAccessKeyCount() != 1)
                    break;
                auto key = updateInst->getAccessKey(0);
                if (auto constIndex = as<IRIntLit>(key))
                {
                    auto oldVal = inst->getOperand(0);
                    if (oldVal->getOp() == kIROp_MakeArray ||
                        oldVal->getOp() == kIROp_MakeArrayFromElement)
                    {
                        auto arrayType = as<IRArrayType>(inst->getDataType());
                        if (!arrayType)
                            break;
                        auto arraySize = as<IRIntLit>(arrayType->getElementCount());
                        if (!arraySize)
                            break;
                        List<IRInst*> args;
                        for (IRIntegerValue i = 0; i < arraySize->getValue(); i++)
                        {
                            IRInst* arg = nullptr;
                            if (i < (IRIntegerValue)oldVal->getOperandCount())
                                arg = oldVal->getOperand((UInt)i);
                            else if (oldVal->getOperandCount() != 0)
                                arg = oldVal->getOperand(0);
                            else
                                break;
                            if (i == (IRIntegerValue)constIndex->getValue())
                                arg = updateInst->getElementValue();
                            args.add(arg);
                        }
                        if (args.getCount() == arraySize->getValue())
                        {
                            IRBuilder builder(module);
                            IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                            builder.setInsertBefore(inst);
                            auto makeArray = builder.emitMakeArray(
                                arrayType,
                                (UInt)args.getCount(),
                                args.getBuffer());
                            inst->replaceUsesWith(makeArray);
                            maybeRemoveOldInst(inst);
                            changed = true;
                        }
                    }
                    else
                    {
                        // Check if the updated value is a chain of `updateElement` instructions
                        // that updates every element in the same array, and if so we can replace
                        // the whole chain with a single `makeArray` instruction.
                        auto arrayType = as<IRArrayType>(inst->getDataType());
                        if (!arrayType)
                            break;
                        auto arraySize = as<IRIntLit>(arrayType->getElementCount());
                        if (!arraySize)
                            break;

                        List<IRInst*> args;
                        args.setCount((UInt)arraySize->getValue());
                        for (Index i = 0; i < args.getCount(); i++)
                            args[i] = nullptr;

                        for (auto updateElement = updateInst; updateElement;
                             updateElement = as<IRUpdateElement>(updateElement->getOldValue()))
                        {
                            auto subKey = updateElement->getAccessKey(0);
                            auto subConstIndex = as<IRIntLit>(subKey);
                            if (!subConstIndex)
                                break;
                            auto index = (Index)subConstIndex->getValue();
                            if (index >= args.getCount())
                                break;
                            // If we have already seen an update for this index, then we can't
                            // override it with an earlier update.
                            if (args[index])
                                continue;
                            args[index] = updateElement->getElementValue();
                        }

                        bool isComplete = true;
                        for (auto arg : args)
                        {
                            if (!arg)
                            {
                                isComplete = false;
                                break;
                            }
                        }
                        if (isComplete)
                        {
                            IRBuilder builder(module);
                            IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                            builder.setInsertBefore(inst);
                            auto makeArray = builder.emitMakeArray(
                                arrayType,
                                (UInt)args.getCount(),
                                args.getBuffer());
                            inst->replaceUsesWith(makeArray);
                            maybeRemoveOldInst(inst);
                            changed = true;
                        }
                    }
                }
                else if (const auto structKey = as<IRStructKey>(key); structKey)
                {
                    auto oldVal = inst->getOperand(0);
                    if (oldVal->getOp() == kIROp_MakeStruct)
                    {
                        // If we see updateElement(makeStruct(...), structKey, ...), we can
                        // replace it with a makeStruct that has the updated value.
                        auto structType = as<IRStructType>(inst->getDataType());
                        if (!structType)
                            break;
                        List<IRInst*> args;
                        UInt i = 0;
                        bool isValid = true;
                        for (auto field : structType->getFields())
                        {
                            IRInst* arg = nullptr;
                            if (i < oldVal->getOperandCount())
                                arg = oldVal->getOperand(i);
                            if (field->getKey() == key)
                                arg = updateInst->getElementValue();
                            if (arg)
                            {
                                args.add(arg);
                            }
                            else
                            {
                                isValid = false;
                                break;
                            }
                            i++;
                        }
                        if (isValid)
                        {
                            IRBuilder builder(module);
                            IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                            builder.setInsertBefore(inst);
                            auto makeStruct = builder.emitMakeStruct(
                                structType,
                                (UInt)args.getCount(),
                                args.getBuffer());
                            inst->replaceUsesWith(makeStruct);
                            maybeRemoveOldInst(inst);
                            changed = true;
                        }
                    }
                    else
                    {
                        // Check if the updated `oldVal` is a chain of updateElement insts that
                        // assigns values to every field of the struct, if so, we can just emit a
                        // makeStruct instead.
                        Dictionary<IRStructKey*, IRInst*> mapFieldKeyToVal;
                        for (auto updateElement = as<IRUpdateElement>(inst); updateElement;
                             updateElement = as<IRUpdateElement>(updateElement->getOldValue()))
                        {
                            if (updateElement->getAccessKeyCount() != 1)
                                break;
                            auto subStructKey = as<IRStructKey>(updateElement->getAccessKey(0));
                            if (!subStructKey)
                                break;

                            // If the key already exists, it means there is already a later update
                            // at this key. We need to be careful not to override it with an earlier
                            // value. AddIfNotExists will ensure this does not happen.
                            mapFieldKeyToVal.addIfNotExists(
                                subStructKey,
                                updateElement->getElementValue());
                        }

                        // Check if every field of the struct has a value assigned to it,
                        // while build up arguments for makeStruct inst at the same time.
                        auto structType = as<IRStructType>(inst->getDataType());
                        if (!structType)
                            break;
                        List<IRInst*> args;
                        bool isComplete = true;
                        for (auto field : structType->getFields())
                        {
                            IRInst* arg = nullptr;
                            if (mapFieldKeyToVal.tryGetValue(field->getKey(), arg))
                            {
                                args.add(arg);
                            }
                            else
                            {
                                isComplete = false;
                                break;
                            }
                        }

                        if (!isComplete)
                            break;

                        // Create a makeStruct inst using args.

                        IRBuilder builder(module);
                        IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                        builder.setInsertBefore(inst);
                        auto makeStruct = builder.emitMakeStruct(
                            structType,
                            (UInt)args.getCount(),
                            args.getBuffer());
                        inst->replaceUsesWith(makeStruct);
                        maybeRemoveOldInst(inst);
                        changed = true;
                    }
                }
            }
            break;
        case kIROp_CastPtrToBool:
            {
                auto ptr = inst->getOperand(0);
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                builder.setInsertBefore(inst);
                auto neq = builder.emitNeq(ptr, builder.getNullPtrValue(ptr->getDataType()));
                inst->replaceUsesWith(neq);
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_IsType:
            {
                auto isTypeInst = as<IRIsType>(inst);
                auto actualType = isTypeInst->getValue()->getDataType();
                if (isTypeEqual(actualType, (IRType*)isTypeInst->getTypeOperand()))
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto trueVal = builder.getBoolValue(true);
                    inst->replaceUsesWith(trueVal);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_Reinterpret:
        case kIROp_BitCast:
        case kIROp_IntCast:
        case kIROp_FloatCast:
            {
                if (isTypeEqual(inst->getOperand(0)->getDataType(), inst->getDataType()))
                {
                    inst->replaceUsesWith(inst->getOperand(0));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                else if (inst->getOp() == kIROp_IntCast || inst->getOp() == kIROp_FloatCast)
                {
                    changed |= tryFoldCastOfConstantVectorOrMatrix(inst);
                }
            }
            break;
        case kIROp_CastIntToFloat:
        case kIROp_CastFloatToInt:
            changed |= tryFoldCastOfConstantVectorOrMatrix(inst);
            break;
        case kIROp_CastUntypedResourceHandleToUInt:
            {
                // unwrap(wrap(x)) --> x for an untyped resource-heap handle: after the
                // descriptor-heap subscript and conversion ctor are inlined, the index
                // round-trips through the untyped handle, so collapse it back to the index.
                if (auto wrap = as<IRCastUIntToUntypedResourceHandle>(inst->getOperand(0)))
                {
                    inst->replaceUsesWith(wrap->getOperand(0));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_CastUntypedSamplerHandleToUInt:
            {
                // unwrap(wrap(x)) --> x for an untyped sampler-heap handle (see above).
                if (auto wrap = as<IRCastUIntToUntypedSamplerHandle>(inst->getOperand(0)))
                {
                    inst->replaceUsesWith(wrap->getOperand(0));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_CastDescriptorHandleToUInt2:
            {
                if (auto wrap = as<IRCastUInt2ToDescriptorHandle>(inst->getOperand(0)))
                {
                    inst->replaceUsesWith(wrap->getValue());
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_CastDescriptorHandleToUInt64:
            {
                if (auto wrap = as<IRCastUInt64ToDescriptorHandle>(inst->getOperand(0)))
                {
                    inst->replaceUsesWith(wrap->getValue());
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_UnpackAnyValue:
            {
                if (inst->getOperand(0)->getOp() == kIROp_PackAnyValue)
                {
                    if (isTypeEqual(
                            inst->getOperand(0)->getOperand(0)->getDataType(),
                            inst->getDataType()))
                    {
                        inst->replaceUsesWith(inst->getOperand(0)->getOperand(0));
                        maybeRemoveOldInst(inst);
                        changed = true;
                    }
                }
            }
            break;
        case kIROp_PackAnyValue:
            {
                // Pack(obj: anyValueN) : anyValueN --> obj
                if (isTypeEqual(inst->getOperand(0)->getDataType(), inst->getDataType()))
                {
                    inst->replaceUsesWith(inst->getOperand(0));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_GetOptionalValue:
            {
                if (inst->getOperand(0)->getOp() == kIROp_MakeOptionalValue)
                {
                    inst->replaceUsesWith(inst->getOperand(0)->getOperand(0));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_GetConditionalValue:
            {
                if (auto makeConditional = as<IRMakeConditionalValue>(inst->getOperand(0)))
                {
                    inst->replaceUsesWith(makeConditional->getValue());
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                else if (!as<IRConditionalType>(inst->getOperand(0)->getDataType()))
                {
                    IRBuilder builder(module);
                    builder.setInsertBefore(inst);

                    if (inst->getOperand(0)->getDataType() == inst->getDataType())
                        inst->replaceUsesWith(inst->getOperand(0));
                    else
                        inst->replaceUsesWith(builder.getPoison(inst->getDataType()));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_CombinedTextureSamplerGetTexture:
        case kIROp_CombinedTextureSamplerGetSampler:
            if (auto combined = as<IRMakeCombinedTextureSampler>(inst->getOperand(0)))
            {
                // `getTexture(makeCombinedTextureSampler(t, s))` is `t`, and `getSampler` of it is
                // `s`. The sampler can be extracted as a `SamplerState` or as a
                // `SamplerComparisonState`, and only `s` of the matching type can stand in for it.
                auto part = inst->getOp() == kIROp_CombinedTextureSamplerGetTexture
                                ? combined->getTexture()
                                : combined->getSampler();
                if (part->getFullType() == inst->getFullType())
                {
                    inst->replaceUsesWith(part);
                    maybeRemoveOldInst(inst);
                    changed = true;
                    break;
                }

                // An uninitialized combined texture-sampler is rewritten below to hold an
                // uninitialized `SamplerState`. A `SamplerComparisonState` view of that sampler is
                // also uninitialized, so it gets an uninitialized value of its own type.
                if (!as<IRLoadFromUninitializedMemory>(part))
                    break;
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                inst->replaceUsesWith(builder.emitLoadFromUninitializedMemory(inst->getFullType()));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            else if (as<IRPoison>(inst->getOperand(0)))
            {
                // The texture or sampler of a poison value is poison, as is a load through a
                // poison pointer.
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                inst->replaceUsesWith(builder.getPoison(inst->getFullType()));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_LoadFromUninitializedMemory:
            {
                // A never-written combined texture-sampler holds a never-written texture and a
                // never-written sampler. We expand it into `makeCombinedTextureSampler` of those
                // two values, so that the folds above extract them like the parts of any other
                // combined value, and every extraction of the texture sees the same texture.
                //
                // Only direct SPIR-V emission constructs a combined value from its parts. Other
                // targets either lower a combined value to a structure, in
                // `lowerCombinedTextureSamplers`, or keep it as one opaque value, and they have no
                // lowering for `makeCombinedTextureSampler`. Extractions from the structure of an
                // uninitialized value already see one texture.
                if (!targetProgram)
                    break;
                if (!targetProgram->shouldEmitSPIRVDirectly())
                    break;
                auto combinedType = as<IRTextureTypeBase>(inst->getDataType());
                if (!combinedType)
                    break;
                if (!combinedType->isCombined())
                    break;
                if (!inst->hasUses())
                    break;

                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                auto texture = builder.emitLoadFromUninitializedMemory(
                    getTextureTypeOfCombined(builder, combinedType));
                auto sampler = builder.emitLoadFromUninitializedMemory(
                    builder.getType(kIROp_SamplerStateType));
                inst->replaceUsesWith(
                    builder.emitMakeCombinedTextureSampler(inst->getFullType(), texture, sampler));
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_OptionalHasValue:
            {
                if (inst->getOperand(0)->getOp() == kIROp_MakeOptionalValue)
                {
                    auto getHasValue = as<IROptionalHasValue>(inst);
                    auto optionalType =
                        as<IROptionalType>(getHasValue->getOptionalOperand()->getDataType());
                    if (!optionalType)
                        break;
                    if (as<IROptionalType>(optionalType->getValueType()))
                    {
                        // HasValue(o : Optional<Optional<T>>) ==> HasValue(o.value).
                        IRBuilder builder(module);
                        IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                        builder.setInsertBefore(inst);
                        auto newVal = builder.emitOptionalHasValue(
                            builder.emitGetOptionalValue(getHasValue->getOptionalOperand()));
                        inst->replaceUsesWith(newVal);
                        maybeRemoveOldInst(inst);
                        changed = true;
                    }
                    else
                    {
                        IRBuilder builder(module);
                        IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                        builder.setInsertBefore(inst);
                        auto trueVal = builder.getBoolValue(true);
                        inst->replaceUsesWith(trueVal);
                        maybeRemoveOldInst(inst);
                        changed = true;
                    }
                }
                else if (inst->getOperand(0)->getOp() == kIROp_MakeOptionalNone)
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto falseVal = builder.getBoolValue(false);
                    inst->replaceUsesWith(falseVal);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_GetNativePtr:
            {
                if (inst->getOperand(0)->getOp() == kIROp_PtrLit)
                {
                    inst->replaceUsesWith(inst->getOperand(0));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_MakeExistential:
            {
                if (inst->getOperand(0)->getOp() == kIROp_ExtractExistentialValue)
                {
                    auto sourceExistential = inst->getOperand(0)->getOperand(0);
                    auto resultType = inst->getDataType();
                    auto sourceType = sourceExistential->getDataType();
                    // Detect interface-to-interface upcast, including when the
                    // interface types are generic specializations whose IR form
                    // is `Specialize(Generic(IInterface), ...)` rather than a
                    // plain `IRInterfaceType`.
                    auto rootInterface = [](IRType* t) -> IRInterfaceType*
                    {
                        while (auto spec = as<IRSpecialize>(t))
                            t = (IRType*)spec->getBase();
                        if (auto generic = as<IRGeneric>(t))
                            t = (IRType*)findGenericReturnVal(generic);
                        return as<IRInterfaceType>(t);
                    };
                    bool isInterfaceUpcast = rootInterface(resultType) &&
                                             rootInterface(sourceType) &&
                                             !isTypeEqual(resultType, sourceType);
                    if (!isInterfaceUpcast)
                    {
                        inst->replaceUsesWith(sourceExistential);
                        maybeRemoveOldInst(inst);
                        changed = true;
                    }
                }
            }
            break;
        case kIROp_LookupWitnessMethod:
            {
                if (inst->getOperand(0)->getOp() == kIROp_WitnessTable)
                {
                    // Don't fold witness lookups prelinking if the witness table is `extern`.
                    // These witness tables provides `default`s in case they are not
                    // explicitly specialized via other linked modules, therefore we don't want
                    // to resolve them too soon before linking.
                    if (isPrelinking &&
                        inst->getOperand(0)->findDecoration<IRUserExternDecoration>())
                        break;

                    auto wt = as<IRWitnessTable>(inst->getOperand(0));
                    auto key = inst->getOperand(1);
                    for (auto item : wt->getChildren())
                    {
                        if (auto entry = as<IRWitnessTableEntry>(item))
                        {
                            if (entry->getRequirementKey() == key)
                            {
                                auto value = entry->getSatisfyingVal();
                                inst->replaceUsesWith(value);
                                inst->removeAndDeallocate();
                                changed = true;
                                break;
                            }
                        }
                    }
                }
            }
            break;
        case kIROp_DefaultConstruct:
            {
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                // See if we can replace the default construct inst with concrete values.
                if (auto newCtor = builder.emitDefaultConstruct(inst->getFullType(), false))
                {
                    inst->replaceUsesWith(newCtor);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_BuiltinCast:
            {
                IRBuilder builder(module);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                // See if we can replace the default construct inst with concrete values.
                if (auto newCast =
                        builder.emitCast(inst->getFullType(), inst->getOperand(0), false))
                {
                    inst->replaceUsesWith(newCast);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                else
                {
                    // Handle common BuiltinCast cases that need to be lowered before emit.
                    // In particular, legalization for tessellation-factor builtins may require
                    // reshaping between vector and array representations (e.g. float4 <->
                    // float[4]).
                    auto val = inst->getOperand(0);
                    auto fromType = val->getDataType();
                    auto toType = inst->getFullType();

                    // vector -> array
                    if (auto fromVec = as<IRVectorType>(fromType))
                    {
                        if (auto toArr = as<IRArrayTypeBase>(toType))
                        {
                            if (isTypeEqual(fromVec->getElementType(), toArr->getElementType()))
                            {
                                auto fromCountLit = as<IRIntLit>(fromVec->getElementCount());
                                auto toCountLit = as<IRIntLit>(toArr->getElementCount());
                                if (fromCountLit && toCountLit &&
                                    fromCountLit->getValue() == toCountLit->getValue())
                                {
                                    List<IRInst*> elems;
                                    auto count = (UInt)fromCountLit->getValue();
                                    elems.setCount((Index)count);
                                    for (UInt i = 0; i < count; ++i)
                                    {
                                        elems[(Index)i] = builder.emitElementExtract(val, i);
                                    }
                                    auto newInst =
                                        builder.emitMakeArray(toType, count, elems.getBuffer());
                                    inst->replaceUsesWith(newInst);
                                    maybeRemoveOldInst(inst);
                                    changed = true;
                                }
                            }
                        }
                    }
                    // array -> vector
                    else if (auto fromArr = as<IRArrayTypeBase>(fromType))
                    {
                        if (auto toVec = as<IRVectorType>(toType))
                        {
                            if (isTypeEqual(fromArr->getElementType(), toVec->getElementType()))
                            {
                                auto fromCountLit = as<IRIntLit>(fromArr->getElementCount());
                                auto toCountLit = as<IRIntLit>(toVec->getElementCount());
                                if (fromCountLit && toCountLit &&
                                    fromCountLit->getValue() == toCountLit->getValue())
                                {
                                    List<IRInst*> elems;
                                    auto count = (UInt)fromCountLit->getValue();
                                    elems.setCount((Index)count);
                                    for (UInt i = 0; i < count; ++i)
                                    {
                                        elems[(Index)i] = builder.emitElementExtract(val, i);
                                    }
                                    auto newInst =
                                        builder.emitMakeVector(toType, count, elems.getBuffer());
                                    inst->replaceUsesWith(newInst);
                                    maybeRemoveOldInst(inst);
                                    changed = true;
                                }
                            }
                        }
                        else if (auto toArr = as<IRArrayType>(toType))
                        {
                            auto fromCountLit = as<IRIntLit>(fromArr->getElementCount());
                            auto toCountLit = as<IRIntLit>(toArr->getElementCount());
                            if (as<IRArrayType>(fromArr) && fromCountLit && toCountLit &&
                                fromCountLit->getValue() == toCountLit->getValue())
                            {
                                List<IRInst*> elems;
                                auto count = (UInt)toCountLit->getValue();
                                elems.setCount((Index)count);
                                for (UInt i = 0; i < count; ++i)
                                {
                                    elems[(Index)i] = builder.emitCast(
                                        toArr->getElementType(),
                                        builder.emitElementExtract(val, i));
                                }
                                auto newInst =
                                    builder.emitMakeArray(toType, count, elems.getBuffer());
                                inst->replaceUsesWith(newInst);
                                maybeRemoveOldInst(inst);
                                changed = true;
                            }
                        }
                    }
                }
            }
            break;
        case kIROp_VectorReshape:
            {
                auto fromType = as<IRVectorType>(inst->getOperand(0)->getDataType());
                if (!fromType)
                    break;
                auto resultType = as<IRVectorType>(inst->getDataType());
                if (!resultType)
                {
                    if (!fromType)
                    {
                        inst->replaceUsesWith(inst->getOperand(0));
                        maybeRemoveOldInst(inst);
                        changed = true;
                        break;
                    }
                    IRBuilder builder(inst);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                    builder.setInsertBefore(inst);
                    UInt index = 0;
                    // `resultType` is null on this path (the result is a scalar, not a
                    // vector), so use the inst's actual data type for the swizzle.
                    auto newInst =
                        builder.emitSwizzle(inst->getDataType(), inst->getOperand(0), 1, &index);
                    inst->replaceUsesWith(newInst);
                    maybeRemoveOldInst(inst);
                    changed = true;
                    break;
                }
                auto fromCount = as<IRIntLit>(fromType->getElementCount());
                if (!fromCount)
                    break;
                auto toCount = as<IRIntLit>(resultType->getElementCount());
                if (!toCount)
                    break;
                IRBuilder builder(inst);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                builder.setInsertBefore(inst);
                auto newInst = builder.emitVectorReshape(resultType, inst->getOperand(0));
                if (newInst != inst)
                {
                    inst->replaceUsesWith(newInst);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
            }
            break;
        case kIROp_MatrixReshape:
            {
                auto fromType = as<IRMatrixType>(inst->getOperand(0)->getDataType());
                auto resultType = as<IRMatrixType>(inst->getDataType());
                SLANG_ASSERT(fromType && resultType);
                auto fromRows = as<IRIntLit>(fromType->getRowCount());
                if (!fromRows)
                    break;
                auto fromCols = as<IRIntLit>(fromType->getColumnCount());
                if (!fromCols)
                    break;
                auto toRows = as<IRIntLit>(resultType->getRowCount());
                if (!toRows)
                    break;
                auto toCols = as<IRIntLit>(resultType->getColumnCount());
                if (!toCols)
                    break;
                List<IRInst*> rows;
                IRBuilder builder(inst);
                IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                builder.setInsertBefore(inst);
                auto toRowType = builder.getVectorType(
                    resultType->getElementType(),
                    resultType->getColumnCount());
                for (IRIntegerValue i = 0; i < toRows->getValue(); i++)
                {
                    if (i < fromRows->getValue())
                    {
                        auto originalRow = builder.emitElementExtract(inst->getOperand(0), i);
                        auto resizedRow = builder.emitVectorReshape(toRowType, originalRow);
                        rows.add(resizedRow);
                    }
                    else
                    {
                        auto zero = builder.emitDefaultConstruct(resultType->getElementType());
                        auto row = builder.emitMakeVectorFromScalar(toRowType, zero);
                        rows.add(row);
                    }
                }
                auto newInst =
                    builder.emitMakeMatrix(resultType, (UInt)rows.getCount(), rows.getBuffer());
                inst->replaceUsesWith(newInst);
                maybeRemoveOldInst(inst);
                changed = true;
            }
            break;
        case kIROp_Add:
        case kIROp_Mul:
        case kIROp_Sub:
        case kIROp_Div:
        case kIROp_ConstexprAdd:
        case kIROp_ConstexprMul:
        case kIROp_ConstexprSub:
        case kIROp_ConstexprDiv:
        case kIROp_ConstexprAnd:
        case kIROp_ConstexprOr:
        case kIROp_And:
        case kIROp_Or:
            changed |= tryOptimizeArithmeticInst(inst);
            break;
        case kIROp_Param:
            changed |= trySimplifyBlockParam(cast<IRParam>(inst));
            break;
        case kIROp_Swizzle:
            {
                // If we see a swizzle(scalar), we replace it with makeVectorFromScalar.
                if (as<IRBasicType>(inst->getOperand(0)->getDataType()))
                {
                    auto vectorType = as<IRVectorType>(inst->getDataType());
                    IRIntegerValue vectorSize = 1;
                    if (vectorType)
                    {
                        auto sizeLit = as<IRIntLit>(vectorType->getElementCount());
                        if (!sizeLit)
                            vectorSize = 0;
                        vectorSize = sizeLit->getValue();
                    }
                    if (vectorSize == 1)
                    {
                        inst->replaceUsesWith(inst->getOperand(0));
                        maybeRemoveOldInst(inst);
                        break;
                    }
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto newInst =
                        builder.emitMakeVectorFromScalar(vectorType, inst->getOperand(0));
                    inst->replaceUsesWith(newInst);
                    maybeRemoveOldInst(inst);
                    break;
                }
                // If we see a swizzle(makeVector) then we can replace it with the values from
                // makeVector.
                auto makeVector = inst->getOperand(0);
                if (makeVector->getOp() != kIROp_MakeVector)
                    break;
                auto swizzle = as<IRSwizzle>(inst);
                List<IRInst*> vals;
                auto vectorType = as<IRVectorType>(makeVector->getDataType());
                auto vectorSize = as<IRIntLit>(vectorType->getElementCount());
                if (!vectorSize)
                    break;
                if (makeVector->getOperandCount() != (UInt)vectorSize->getValue())
                    break;
                for (UInt i = 0; i < swizzle->getElementCount(); i++)
                {
                    auto index = swizzle->getElementIndex(i);
                    auto intLitIndex = as<IRIntLit>(index);
                    if (!intLitIndex)
                        return;
                    if (intLitIndex->getValue() < (Int)makeVector->getOperandCount())
                        vals.add(makeVector->getOperand((UInt)intLitIndex->getValue()));
                    else
                        return;
                }
                if (vals.getCount() == 1)
                {
                    inst->replaceUsesWith(vals[0]);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                else
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto newMakeVector = builder.emitMakeVector(
                        swizzle->getDataType(),
                        (UInt)vals.getCount(),
                        vals.getBuffer());
                    inst->replaceUsesWith(newMakeVector);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_TypeEquals:
            {
                auto getTypeFromOperand = [](IRInst* operand) -> IRType*
                {
                    if (as<IRTypeType>(operand->getFullType()) || !operand->getFullType() ||
                        as<IRTypeKind>(operand->getFullType()))
                        return (IRType*)operand;
                    return operand->getFullType();
                };
                auto left = getTypeFromOperand(inst->getOperand(0));
                auto right = getTypeFromOperand(inst->getOperand(1));
                if (isConcreteType(left) && isConcreteType(right))
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    bool result = left == right;
                    inst->replaceUsesWith(builder.getBoolValue(result));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_GetNaturalStride:
            {
                if (targetProgram)
                {
                    if (isInGeneric)
                        break;
                    auto type = inst->getOperand(0)->getDataType();
                    IRSizeAndAlignment sizeAlignment;
                    const auto res = getNaturalSizeAndAlignment(
                        targetProgram->getTargetReq(),
                        type,
                        &sizeAlignment);
                    if (!SLANG_SUCCEEDED(res))
                        break;
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto stride =
                        builder.getIntValue(inst->getDataType(), sizeAlignment.getStride());
                    inst->replaceUsesWith(stride);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_GetNaturalAlignment:
            {
                if (targetProgram)
                {
                    if (isInGeneric)
                        break;
                    auto type = inst->getOperand(0)->getDataType();
                    IRSizeAndAlignment sizeAlignment;
                    const auto res = getNaturalSizeAndAlignment(
                        targetProgram->getTargetReq(),
                        type,
                        &sizeAlignment);
                    if (!SLANG_SUCCEEDED(res))
                        break;

                    // The natural alignment we promise for the implicit single-argument
                    // `*Aligned` accessors is the largest power of two that divides the
                    // type's natural stride. For a power-of-two-sized aggregate (scalars,
                    // `vec2`, `vec4`, `half4`, ...) this is the full stride, so a single
                    // wide access is still possible; for a 3-component vector (stride
                    // `3 * scalarSize`, never a power of two) it collapses to the scalar
                    // alignment, which is the strongest *valid* (power-of-two) promise.
                    // The types these accessors accept are concrete and non-empty, so the stride
                    // is always positive; alignment 0 is the legalizer's "no promise" sentinel and
                    // must never be produced here.
                    IRIntegerValue stride = sizeAlignment.getStride();
                    SLANG_ASSERT(stride > 0);
                    IRIntegerValue alignment = Math::getLowestBit(stride);

                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto alignmentVal = builder.getIntValue(inst->getDataType(), alignment);
                    inst->replaceUsesWith(alignmentVal);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_IsInt:
        case kIROp_IsFloat:
        case kIROp_IsHalf:
        case kIROp_IsUnsignedInt:
        case kIROp_IsSignedInt:
        case kIROp_IsBool:
        case kIROp_IsVector:
        case kIROp_IsBindlessTextureNVEncodable:
            {
                // `IsVector` classifies the operand type itself: only a builtin `vector<E, N>` is a
                // vector, so a scalar or a matrix folds to false. The other predicates look through
                // one vector or matrix layer and classify the element type. Every predicate waits
                // until the element type is concrete, which keeps a still-generic `T` from folding.
                auto operandType = inst->getOperand(0)->getDataType();
                auto elementType = operandType;
                if (auto vectorType = as<IRVectorType>(elementType))
                    elementType = vectorType->getElementType();
                if (auto matType = as<IRMatrixType>(elementType))
                    elementType = matType->getElementType();
                if (isConcreteType(elementType))
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    bool result = false;
                    switch (inst->getOp())
                    {
                    case kIROp_IsInt:
                        result = isIntegralType(elementType);
                        break;
                    case kIROp_IsBool:
                        result = elementType->getOp() == kIROp_BoolType;
                        break;
                    case kIROp_IsFloat:
                        result = isFloatingType(elementType);
                        break;
                    case kIROp_IsHalf:
                        result = elementType->getOp() == kIROp_HalfType;
                        break;
                    case kIROp_IsUnsignedInt:
                        result = isIntegralType(elementType) && !getIntTypeSigned(elementType);
                        break;
                    case kIROp_IsSignedInt:
                        result = isIntegralType(elementType) && getIntTypeSigned(elementType);
                        break;
                    case kIROp_IsVector:
                        result = as<IRVectorType>(operandType) != nullptr;
                        break;
                    case kIROp_IsBindlessTextureNVEncodable:
                        result = isBindlessTextureNVEncodableResourceType(elementType);
                        break;
                    }
                    inst->replaceUsesWith(builder.getBoolValue(result));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_IsCoopFloat:
            {
                auto type = inst->getOperand(0)->getDataType();
                if (auto vectorType = as<IRVectorType>(type))
                    type = vectorType->getElementType();
                if (auto matType = as<IRMatrixType>(type))
                    type = matType->getElementType();
                if (isConcreteType(type))
                {
                    bool result = false;
                    if (isFloatingType(type))
                    {
                        result = true;
                    }
                    else
                    {
                        switch (type->getOp())
                        {
                        case kIROp_FloatE5M2Type:
                        case kIROp_FloatE4M3Type:
                        case kIROp_BFloat16Type:
                            result = true;
                            break;
                        }
                    }
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);
                    builder.setInsertBefore(inst);

                    inst->replaceUsesWith(builder.getBoolValue(result));
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_Load:
            {
                // An attempt to load from an undefined pointer value
                // is undefined behavior and the resulting value is poison
                // (the value should typically contaminate instructions that
                // use it, rendering them as poisonous).
                //
                if (as<IRUndefined>(as<IRLoad>(inst)->getPtr()))
                {
                    IRBuilder builder(module);
                    IRBuilderSourceLocRAII srcLocRAII(&builder, inst->sourceLoc);

                    builder.setInsertBefore(inst);
                    auto undef = builder.getPoison(inst->getDataType());
                    inst->replaceUsesWith(undef);
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_Store:
            {
                // Storing an undefined value writes nothing meaningful, so the
                // store can normally be dropped as a no-op -- with one
                // exception. A `LoadFromUninitializedMemory` value is the
                // compiler's record that the program read an uninitialized
                // location; the uninitialized-use checker (a later,
                // validation-only pass) needs this store to survive so it can
                // diagnose the read (e.g. `x = uninit;`). Plain poison /
                // synthesized `Undefined` values carry no such evidence, so
                // those stores are still elided.
                //
                // A preserved store can survive to codegen on textual targets
                // (HLSL/GLSL/CPU emit a store of the undefined value); on
                // SPIR-V the backend re-elides it. Either way it is benign: the
                // program genuinely copied an undefined value, so emitting an
                // undefined store faithfully preserves that meaning -- it is the
                // same value any later load of the destination would observe.
                auto storedVal = as<IRStore>(inst)->getVal();
                if (as<IRUndefined>(storedVal) && !as<IRLoadFromUninitializedMemory>(storedVal))
                {
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        case kIROp_DebugValue:
            {
                // Attempting to update the debug value of a variable with an
                // undefined value will be treated as a no-op (meaning that the
                // contents of the variable, as perceived by the user, will not
                // change).
                //
                // TODO: We should probably validate that this is a reasonable
                // behavior. In many cases a debugger user might like to have an
                // indication of when the contents of their variable are undefined.
                //
                if (as<IRUndefined>(as<IRDebugValue>(inst)->getValue()))
                {
                    maybeRemoveOldInst(inst);
                    changed = true;
                }
                break;
            }
        default:
            break;
        }
    }

    bool isConcreteType(IRType* type)
    {
        // The associatedtype is represented as a LookupWitnessMethod, so we will need to check the
        // type after the lookupWitnessMethod is fully specialized. This is to make something like
        // this to work: `if (IFoo.AssociatedType is int)`
        return type->parent->getOp() == kIROp_ModuleInst && !as<IRGlobalGenericParam>(type) &&
               !as<IRLookupWitnessMethod>(type);
    }

    bool processFunc(IRInst* func)
    {
        if (!useFastAnalysis)
            func->getModule()->invalidateAllAnalysis();

        bool lastIsInGeneric = isInGeneric;
        if (!isInGeneric)
            isInGeneric = as<IRGeneric>(func) != nullptr;

        bool result = false;
        for (;;)
        {
            changed = false;
            processChildInsts(func, [this](IRInst* inst) { processInst(inst); });
            if (changed)
                result = true;
            else
                break;
        }

        isInGeneric = lastIsInGeneric;

        return result;
    }

    bool processModule() { return processFunc(module->getModuleInst()); }
};

bool peepholeOptimize(TargetProgram* target, IRModule* module, PeepholeOptimizationOptions options)
{
    PeepholeContext context = PeepholeContext(module);
    context.targetProgram = target;
    context.isPrelinking = options.isPrelinking;
    context.useFastAnalysis =
        target ? target->getOptionSet().shouldPerformMinimumOptimizations() : true;
    return context.processModule();
}

bool peepholeOptimize(TargetProgram* target, IRInst* func)
{
    return peepholeOptimize(target, func, PeepholeOptimizationOptions());
}

bool peepholeOptimize(TargetProgram* target, IRInst* func, PeepholeOptimizationOptions options)
{
    PeepholeContext context = PeepholeContext(func->getModule());
    context.targetProgram = target;
    context.isPrelinking = options.isPrelinking;
    context.useFastAnalysis =
        target ? target->getOptionSet().shouldPerformMinimumOptimizations() : true;
    return context.processFunc(func);
}

bool peepholeOptimizeInst(TargetProgram* target, IRModule* module, IRInst* inst)
{
    PeepholeContext context = PeepholeContext(module);
    context.targetProgram = target;
    context.useFastAnalysis = true;
    context.processInst(inst);
    return context.changed;
}

bool peepholeOptimizeGlobalScope(TargetProgram* target, IRModule* module)
{
    PeepholeContext context = PeepholeContext(module);
    context.targetProgram = target;
    context.useFastAnalysis = true;
    bool result = false;
    for (;;)
    {
        context.changed = false;
        for (auto globalInst : module->getGlobalInsts())
            context.processInst(globalInst);
        result |= context.changed;
        if (!context.changed)
            break;
    }
    return result;
}

bool tryReplaceInstUsesWithSimplifiedValue(TargetProgram* target, IRModule* module, IRInst* inst)
{
    if (inst != tryConstantFoldInst(module, target, inst))
        return true;

    PeepholeContext context = PeepholeContext(inst->getModule());
    context.targetProgram = target;
    context.removeOldInst = false;
    context.useFastAnalysis = true;
    context.processInst(inst);
    return context.changed;
}

} // namespace Slang
