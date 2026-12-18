// slang-ir-constexpr.cpp
#include "slang-ir-constexpr.h"

#include "slang-ir-dominators.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

struct PropagateConstExprContext
{
    IRModule* module;
    IRModule* getModule() { return module; }

    DiagnosticSink* sink;

    IRBuilder builder;

    InstWorkList workList;
    InstHashSet onWorkList;

    PropagateConstExprContext(IRModule* module)
        : module(module), workList(module), onWorkList(module)
    {
    }

    IRBuilder* getBuilder() { return &builder; }

    Session* getSession() { return module->getSession(); }

    DiagnosticSink* getSink() { return sink; }
};

bool isConstExpr(IRType* fullType)
{
    if (auto rateQualifiedType = as<IRRateQualifiedType>(fullType))
    {
        auto rate = rateQualifiedType->getRate();
        if (const auto constExprRate = as<IRConstExprRate>(rate); constExprRate)
            return true;
    }

    return false;
}

bool isConstExpr(IRInst* value)
{
    // Certain IR value ops are implicitly `constexpr`
    //
    // TODO: should we just go ahead and make that explicit
    // in the type system?
    switch (value->getOp())
    {
    case kIROp_IntLit:
    case kIROp_FloatLit:
    case kIROp_BoolLit:
    case kIROp_Func:
    case kIROp_DeclaredStructKey:
    case kIROp_BuiltinStructKey:
    case kIROp_WitnessTable:
    case kIROp_Generic:
    case kIROp_GlobalConstant:
        return true;
    case kIROp_Param:
        if (isGenericParam(value))
            return true;
        break;
    default:
        break;
    }

    if (isConstExpr(value->getFullType()))
        return true;

    return false;
}

bool opCanBeConstExpr(IROp op)
{
    switch (op)
    {
    case kIROp_IntLit:
    case kIROp_FloatLit:
    case kIROp_BoolLit:
    case kIROp_Param:
    case kIROp_Add:
    case kIROp_ConstexprAdd:
    case kIROp_Sub:
    case kIROp_ConstexprSub:
    case kIROp_Mul:
    case kIROp_ConstexprMul:
    case kIROp_Div:
    case kIROp_ConstexprDiv:
    case kIROp_IRem:
    case kIROp_ConstexprIRem:
    case kIROp_FRem:
    case kIROp_Neg:
    case kIROp_ConstexprNeg:
    case kIROp_Geq:
    case kIROp_ConstexprGeq:
    case kIROp_Leq:
    case kIROp_ConstexprLeq:
    case kIROp_Greater:
    case kIROp_ConstexprGreater:
    case kIROp_Less:
    case kIROp_ConstexprLess:
    case kIROp_Neq:
    case kIROp_ConstexprNeq:
    case kIROp_Eql:
    case kIROp_ConstexprEql:
    case kIROp_And:
    case kIROp_ConstexprAnd:
    case kIROp_Or:
    case kIROp_ConstexprOr:
    case kIROp_BitAnd:
    case kIROp_ConstexprBitAnd:
    case kIROp_BitOr:
    case kIROp_ConstexprBitOr:
    case kIROp_BitXor:
    case kIROp_ConstexprBitXor:
    case kIROp_BitNot:
    case kIROp_ConstexprBitNot:
    case kIROp_Not:
    case kIROp_ConstexprNot:
    case kIROp_Lsh:
    case kIROp_ConstexprShl:
    case kIROp_Rsh:
    case kIROp_ConstexprShr:
    case kIROp_ConstexprShlTargetDefined:
    case kIROp_ConstexprShrTargetDefined:
    case kIROp_ConstexprDivTargetDefined:
    case kIROp_ConstexprIRemTargetDefined:
    case kIROp_Select:
    case kIROp_ConstexprSelect:
    case kIROp_MakeVectorFromScalar:
    case kIROp_MakeVector:
    case kIROp_MakeMatrix:
    case kIROp_MakeMatrixFromScalar:
    case kIROp_MatrixReshape:
    case kIROp_MakeCoopVector:
    case kIROp_VectorReshape:
    case kIROp_CastFloatToInt:
    case kIROp_ConstexprCastFloatToInt:
    case kIROp_CastIntToFloat:
    case kIROp_ConstexprCastIntToFloat:
    case kIROp_IntCast:
    case kIROp_ConstexprIntCast:
    case kIROp_FloatCast:
    case kIROp_ConstexprFloatCast:
    case kIROp_CastIntToEnum:
    case kIROp_ConstexprCastIntToEnum:
    case kIROp_CastEnumToInt:
    case kIROp_ConstexprCastEnumToInt:
    case kIROp_EnumCast:
    case kIROp_ConstexprEnumCast:
    case kIROp_CastIntToPtr:
    case kIROp_CastPtrToInt:
    case kIROp_CastPtrToBool:
    case kIROp_PtrCast:
    case kIROp_Reinterpret:
    case kIROp_BitCast:
    case kIROp_BuiltinCast:
    case kIROp_MakeTuple:
    case kIROp_MakeDifferentialPair:
    case kIROp_MakeExistential:
    case kIROp_MakeExistentialWithRTTI:
    case kIROp_MakeOptionalNone:
    case kIROp_MakeOptionalValue:
    case kIROp_MakeConditionalValue:
    case kIROp_MakeResultError:
    case kIROp_MakeResultValue:
    case kIROp_MakeString:
    case kIROp_MakeUInt64:
    case kIROp_MakeArray:
    case kIROp_MakeArrayFromElement:
    case kIROp_Swizzle:
    case kIROp_GetElement:
    case kIROp_FieldExtract:
    case kIROp_UpdateElement:
    case kIROp_ExtractExistentialType:
    case kIROp_ExtractExistentialValue:
    case kIROp_ExtractExistentialWitnessTable:
    case kIROp_WrapExistential:
    case kIROp_GetResultError:
    case kIROp_GetResultValue:
    case kIROp_GetOptionalValue:
    case kIROp_GetConditionalValue:
    case kIROp_DifferentialPairGetDifferential:
    case kIROp_DifferentialPairGetPrimal:
    case kIROp_LookupWitnessMethod:
    case kIROp_Specialize:
    case kIROp_ExtractFirstFromPack:
    case kIROp_ExtractLastFromPack:
    case kIROp_TrimFirstOfPack:
    case kIROp_TrimLastOfPack:
    case kIROp_ShapeConcat:
    case kIROp_ShapePermute:
    case kIROp_ShapeSwap:
    case kIROp_ShapeReduce:
    case kIROp_PackBranch:
    case kIROp_IndexOfTypeInPack:
        // TODO: more cases
        return true;

    default:
        return false;
    }
}

bool opCanBeConstExprByForwardPass(IRInst* value)
{
    // TODO: handle call inst here.

    if (value->getOp() == kIROp_Param || value->getOp() == kIROp_Specialize)
    {
        return false;
    }
    return opCanBeConstExpr(value->getOp());
}

IRLoop* isLoopPhi(IRParam* param)
{
    IRBlock* bb = cast<IRBlock>(param->getParent());
    for (auto pred : bb->getPredecessors())
    {
        auto loop = as<IRLoop>(pred->getTerminator());
        if (loop)
        {
            return loop;
        }
    }
    return nullptr;
}

// Returns true when every use of `value` as a *value operand* is as a phi
// argument of an `IRLoop` or `IRUnconditionalBranch`.  Such "feeder" instructions
// exist only to deliver a value to a loop phi (the loop's initial value or the
// loop-back value); when the phi in question cannot actually be `constexpr`,
// the root cause lives at a downstream *consumer* of the phi and diagnosing at
// the feeder points the user at loop syntax that isn't the real bug.  See
// `validateConstExpr` and #11018.
//
// If `value` has any non-phi-feeder use, this returns false and we let
// `validateConstExpr` emit at `value->sourceLoc` as usual.
bool isOnlyUsedAsLoopPhiFeeder(IRInst* value)
{
    if (!value || !value->firstUse)
        return false;
    bool anyFeederUse = false;
    for (auto use = value->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        // An `IRLoop` is also an `IRUnconditionalBranch`, but its phi args start
        // at operand index 3 (after target/break/continue blocks).  A plain
        // `IRUnconditionalBranch` has phi args starting at operand 1.
        bool isArgUse = false;
        if (auto loop = as<IRLoop>(user))
        {
            auto args = loop->getArgs();
            auto argCount = loop->getArgCount();
            for (UInt i = 0; i < argCount; ++i)
            {
                if (args[i].get() == value)
                {
                    isArgUse = true;
                    break;
                }
            }
        }
        else if (auto branch = as<IRUnconditionalBranch>(user))
        {
            auto args = branch->getArgs();
            auto argCount = branch->getArgCount();
            for (UInt i = 0; i < argCount; ++i)
            {
                if (args[i].get() == value)
                {
                    isArgUse = true;
                    break;
                }
            }
        }
        if (!isArgUse)
            return false;
        anyFeederUse = true;
    }
    return anyFeederUse;
}

bool opCanBeConstExprByBackwardPass(IRInst* value)
{
    if (value->getOp() == kIROp_Param)
        return isLoopPhi(as<IRParam, IRDynamicCastBehavior::NoUnwrap>(value));
    if (opCanBeConstExpr(value->getOp()))
        return true;
    if (auto callInst = as<IRCall>(value))
    {
        return !callInst->mightHaveSideEffects();
    }
    return false;
}

void markConstExpr(PropagateConstExprContext* context, IRInst* value)
{
    Slang::markConstExpr(context->getBuilder(), value);
}

void maybeAddToWorkList(PropagateConstExprContext* context, IRInst* gv)
{
    if (!context->onWorkList.contains(gv))
    {
        context->workList.add(gv);
        context->onWorkList.add(gv);
    }
}

bool maybeMarkConstExprBackwardPass(PropagateConstExprContext* context, IRInst* value)
{
    if (isConstExpr(value))
        return false;

    if (!opCanBeConstExprByBackwardPass(value))
        return false;

    markConstExpr(context, value);

    // TODO: we should only allow function parameters to be
    // changed to be `constexpr` when we are compiling "application"
    // code, and not library code.
    // (Or eventually we'd have a rule that only non-`public` symbols
    // can have this kind of propagation applied).

    if (value->getOp() == kIROp_Param)
    {
        auto param = (IRParam*)value;
        auto block = (IRBlock*)param->parent;
        auto code = block->getParent();

        if (block == code->getFirstBlock())
        {
            // We've just changed a function parameter to
            // be `constexpr`. We need to remember that
            // fact so taht we can mark callers of this
            // function as `constexpr` themselves.

            for (auto u = code->firstUse; u; u = u->nextUse)
            {
                auto user = u->getUser();

                switch (user->getOp())
                {
                case kIROp_Call:
                    {
                        auto inst = (IRCall*)user;
                        auto caller = as<IRGlobalValueWithCode>(inst->getParent()->getParent());
                        maybeAddToWorkList(context, caller);
                    }
                    break;

                default:
                    break;
                }
            }
        }
    }

    return true;
}

// Produce an estimate on whether a loop is unrollable, by checking
// if there is at least one exit path where all the conditions along
// the control path has a constexpr condition.
bool isUnrollableLoop(IRLoop* loop)
{
    // A loop is unrollable if all exit conditions are constexpr.
    auto breakBlock = loop->getBreakBlock();
    auto func = getParentFunc(loop);
    auto domTree = loop->getModule()->findOrCreateDominatorTree(func);
    List<IRBlock*> workList;
    bool result = false;
    for (auto pred : breakBlock->getPredecessors())
    {
        workList.clear();
        workList.add(pred);
        for (Index i = 0; i < workList.getCount(); i++)
        {
            auto block = workList[i];
            if (auto ifElse = as<IRConditionalBranch>(block->getTerminator()))
            {
                if (!isConstExpr(ifElse->getCondition()))
                    return false;
            }
            else if (as<IRSwitch>(block->getTerminator()))
            {
                if (!isConstExpr(ifElse->getCondition()))
                    return false;
            }
            auto idom = domTree->getImmediateDominator(block);
            if (idom && idom != loop->getParent())
                workList.add(idom);
        }
        // We found at least one exit path that is constexpr,
        // we will regard this loop as unrollable.
        result = true;
    }
    return result;
}

// Propagate `constexpr`-ness in a forward direction, from the
// operands of an instruction to the instruction itself.
bool propagateConstExprForward(PropagateConstExprContext* context, IRGlobalValueWithCode* code)
{
    bool anyChanges = false;
    for (;;)
    {
        bool changedThisIteration = false;
        for (auto bb = code->getFirstBlock(); bb; bb = bb->getNextBlock())
        {
            for (auto ii = bb->getFirstInst(); ii; ii = ii->getNextInst())
            {
                // Instruction already `constexpr`? Then skip it.
                if (isConstExpr(ii))
                    continue;

                // Is the operation one that we can actually make be constexpr?
                if (!opCanBeConstExprByForwardPass(ii))
                    continue;

                // Are all arguments `constexpr`?
                bool allArgsConstExpr = true;
                UInt argCount = ii->getOperandCount();
                for (UInt aa = 0; aa < argCount; ++aa)
                {
                    auto arg = ii->getOperand(aa);

                    if (!isConstExpr(arg))
                    {
                        allArgsConstExpr = false;
                        break;
                    }
                }
                if (!allArgsConstExpr)
                    continue;

                // Seems like this operation can/should be made constexpr
                markConstExpr(context, ii);
                changedThisIteration = true;
            }
        }

        if (!changedThisIteration)
            return anyChanges;

        anyChanges = true;
    }
}


// Propagate `constexpr`-ness in a backward direction, from an instruction
// to its operands.
bool propagateConstExprBackward(PropagateConstExprContext* context, IRGlobalValueWithCode* code)
{
    IRBuilder builder(context->getModule());
    builder.setInsertInto(code);

    bool anyChanges = false;
    for (;;)
    {
        // Note: we are walking the list of blocks and the instructions
        // in each block in reverse order, to maximize the chances that
        // we propagate multiple changes in a each pass.
        //
        // TODO: this should probably all be done with a work list instead,
        // but that requires being able to detect instructions vs. other
        // values.

        bool changedThisIteration = false;
        for (auto bb = code->getLastBlock(); bb; bb = bb->getPrevBlock())
        {
            for (auto ii = bb->getLastInst(); ii; ii = ii->getPrevInst())
            {
                if (isConstExpr(ii))
                {
                    // If this instruction is `constexpr`, then its operands should be too.
                    UInt argCount = ii->getOperandCount();
                    for (UInt aa = 0; aa < argCount; ++aa)
                    {
                        auto arg = ii->getOperand(aa);
                        if (isConstExpr(arg))
                            continue;

                        if (!opCanBeConstExprByBackwardPass(arg))
                            continue;

                        if (maybeMarkConstExprBackwardPass(context, arg))
                        {
                            changedThisIteration = true;
                        }
                    }
                }
                else if (ii->getOp() == kIROp_Call)
                {
                    // A non-constexpr call might be calling a function with one or
                    // more constexpr parameters. We should check if we can resolve
                    // the callee for this call statically, and if so try to propagate
                    // constexpr from the parameters back to the arguments.
                    auto callInst = (IRCall*)ii;
                    auto callee = callInst->getOperand(0);

                    // If we are calling a generic operation, then
                    // try to follow through the `specialize` chain
                    // and find the callee.
                    //
                    // TODO: This probably shouldn't be required,
                    // since we can hopefully use the type of the
                    // callee in all cases.
                    //
                    while (auto specInst = as<IRSpecialize>(callee))
                    {
                        auto genericInst = as<IRGeneric>(specInst->getBase());
                        if (!genericInst)
                            break;

                        auto returnVal = findGenericReturnVal(genericInst);
                        if (!returnVal)
                            break;

                        callee = returnVal;
                    }

                    auto calleeFunc = as<IRFunc>(callee);
                    auto calleeType = callee->getDataType();
                    if (auto caleeFuncType = as<IRFuncType>(calleeType))
                    {
                        UInt operandCount = callInst->getOperandCount();
                        UInt firstCallArg = 1;
                        UInt callArgCount = operandCount - firstCallArg;
                        auto paramCount = caleeFuncType->getParamCount();
                        SLANG_RELEASE_ASSERT(paramCount == callArgCount);
                        for (UInt pp = 0; pp < paramCount; ++pp)
                        {
                            auto paramType = caleeFuncType->getParamType(pp);
                            if (isConstExpr(paramType))
                            {
                                auto arg = callInst->getOperand(firstCallArg + pp);
                                if (maybeMarkConstExprBackwardPass(context, arg))
                                {
                                    changedThisIteration = true;
                                }
                                // If arg is not constexpr after this, meaning it can't be
                                // marked constexpr for some reason, but the param requires
                                // that. This is not expected.
                                if (!isConstExpr(arg))
                                {
                                    context->getSink()->diagnose(Diagnostics::ArgIsNotConstexpr{
                                        .argIndex = static_cast<int64_t>(pp + 1),
                                        .funcName = calleeFunc,
                                        .location = callInst->sourceLoc,
                                    });
                                    return false;
                                }
                            }
                        }
                    }
                }
            }

            if (bb != code->getFirstBlock())
            {
                // A parameter in anything butr the first block is
                // conceptually a phi node, which means its operands
                // are the corresponding values from the terminating
                // branch in a predecessor block.

                UInt paramCounter = 0;
                for (auto pp = bb->getFirstParam(); pp; pp = pp->getNextParam())
                {
                    UInt paramIndex = paramCounter++;

                    if (!isConstExpr(pp))
                        continue;

                    for (auto pred : bb->getPredecessors())
                    {
                        auto terminator = as<IRUnconditionalBranch>(pred->getLastInst());
                        if (!terminator)
                            continue;

                        SLANG_RELEASE_ASSERT(paramIndex < terminator->getArgCount());

                        auto operand = terminator->getArg(paramIndex);
                        if (maybeMarkConstExprBackwardPass(context, operand))
                        {
                            changedThisIteration = true;
                        }
                    }
                }
            }
        }

        if (!changedThisIteration)
            return anyChanges;

        anyChanges = true;
    }
}
// Validate use of `constexpr` within a function (in particular,
// diagnose places where a value that must be contexpr depends
// on a value that cannot be)
void validateConstExpr(PropagateConstExprContext* context, IRGlobalValueWithCode* code)
{
    for (auto bb = code->getFirstBlock(); bb; bb = bb->getNextBlock())
    {
        for (auto ii = bb->getFirstInst(); ii; ii = ii->getNextInst())
        {
            if (isConstExpr(ii))
            {
                // For an instruction that must be `constexpr`, we need to ensure that its
                // operands are all `constexpr`.  When backward propagation marks a whole
                // chain of instructions as requiring `constexpr` because a single demand
                // site (e.g. a call with a `constexpr` parameter) is rooted in a runtime
                // value, the chain can contain "feeder" instructions whose only purpose is
                // to deliver a value to a loop phi (the loop-init and loop-back insts).
                // Diagnosing at such feeder `ii`s points the user at loop syntax
                // (`-width`, `++y`) that isn't the true constexpr violation -- the true
                // violation is at a downstream consumer of the phi, and we'll diagnose
                // there separately.  Suppress feeder diagnostics to avoid the misleading
                // cascade described in #11018.
                const bool iiIsLoopPhiFeeder = isOnlyUsedAsLoopPhiFeeder(ii);

                UInt argCount = ii->getOperandCount();
                for (UInt aa = 0; aa < argCount; ++aa)
                {
                    auto arg = ii->getOperand(aa);
                    bool shouldDiagnose = !isConstExpr(arg);
                    if (!shouldDiagnose)
                    {
                        if (auto param = as<IRParam>(arg))
                        {
                            if (IRLoop* loopInst = isLoopPhi(param))
                            {
                                // If the param is a phi node in a loop that does not
                                // depend on non-constexpr values, we can make it constexpr
                                // by force unrolling the loop, if the loop is unrollable.
                                if (isUnrollableLoop(loopInst))
                                {
                                    if (!loopInst->findDecoration<IRForceUnrollDecoration>())
                                    {
                                        context->getBuilder()->addLoopForceUnrollDecoration(
                                            loopInst,
                                            0);
                                    }
                                    continue;
                                }
                                shouldDiagnose = true;
                            }
                        }
                    }
                    if (shouldDiagnose)
                    {
                        if (iiIsLoopPhiFeeder)
                        {
                            // See the comment above: this instruction exists only to feed
                            // a loop phi, so diagnosing at its source location would point
                            // the user at loop syntax rather than at the real constexpr
                            // demand.  A downstream consumer will surface the same
                            // violation with a more accurate source location.
                            break;
                        }

                        // Diagnose the failure.

                        context->getSink()->diagnose(
                            Diagnostics::NeedCompileTimeConstant{.location = ii->sourceLoc});

                        break;
                    }
                }
            }
        }
    }
}

void propagateInFunc(PropagateConstExprContext* context, IRGlobalValueWithCode* code)
{
    for (;;)
    {
        bool anyChange = false;
        if (propagateConstExprForward(context, code))
        {
            anyChange = true;
        }
        if (propagateConstExprBackward(context, code))
        {
            anyChange = true;
        }
        if (!anyChange)
            break;
    }
}

void propagateConstExpr(IRModule* module, DiagnosticSink* sink)
{
    PropagateConstExprContext context(module);
    context.sink = sink;
    context.builder = IRBuilder(module);

    // We need to propagate information both forward and backward.
    //
    // In the forward direction we need to check if all of the operands
    // to an instruction are `constexpr` *and* if the operation is
    // one that can conceptually be "promoted" to the constexpr rate.
    //
    // In the backward direction, if an instruction has already been
    // marked as needing to be `constexpr`, then its operands had
    // better be too.
    //
    // The backward direction needs to be interprocedural, because
    // a parameter to a function might be `constexpr`, so that callers
    // of that function would need to be marked too. If backwards
    // propagation in any of the callers leads to some of their
    // parameters being marked constexpr, then we would need to
    // revisit their callers.

    // We will build an initial work list with all of the global values in it.

    for (auto ii : module->getGlobalInsts())
    {
        maybeAddToWorkList(&context, ii);
    }

    // We will iterate applying propagation to one global value at a time
    // until we run out.
    while (context.workList.getCount())
    {
        auto gv = context.workList[0];
        context.workList.fastRemoveAt(0);
        context.onWorkList.remove(gv);

        switch (gv->getOp())
        {
        default:
            break;

        case kIROp_Generic:
            {
                auto gen = as<IRGeneric>(gv);
                gv = as<IRFunc>(findGenericReturnVal(gen));
                if (nullptr == gv)
                    break;
            }
            [[fallthrough]];
        case kIROp_Func:
        case kIROp_GlobalVar:
            {
                IRGlobalValueWithCode* code = (IRGlobalValueWithCode*)gv;
                propagateInFunc(&context, code);
            }
            break;
        }
    }

    // Okay, we've processed all our functions and found a steady state.
    // Now we need to try and issue diagnostics for any IR values where
    // we find that they are *required* to be `constexpr`, but *cannot*
    // be, for some reason.

    for (auto ii : module->getGlobalInsts())
    {
        switch (ii->getOp())
        {
        default:
            break;

        case kIROp_Func:
        case kIROp_GlobalVar:
            {
                IRGlobalValueWithCode* code = (IRGlobalValueWithCode*)ii;
                validateConstExpr(&context, code);
            }
            break;
        }
    }
}

} // namespace Slang
