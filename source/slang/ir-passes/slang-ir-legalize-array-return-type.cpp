#include "slang-ir-legalize-array-return-type.h"

#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{

void makeFuncReturnViaOutParam(IRBuilder& builder, IRFunc* func)
{
    auto funcType = as<IRFuncType>(func->getFullType());
    if (!funcType)
        return;
    auto arrayType = funcType->getResultType();
    builder.setInsertBefore(funcType);
    List<IRType*> paramTypes;
    for (UInt i = 0; i < funcType->getParamCount(); i++)
    {
        paramTypes.add(funcType->getParamType(i));
    }
    auto outParamType = builder.getOutParamType(funcType->getResultType());
    paramTypes.add(outParamType);

    auto newFuncType = builder.getFuncType(paramTypes, builder.getVoidType());
    func->setFullType(newFuncType);
    auto firstBlock = func->getFirstBlock();
    builder.setInsertInto(firstBlock);
    auto outParam = builder.emitParam(outParamType);

    // Collect return insts.
    List<IRReturn*> returnInsts;
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() == kIROp_Return)
            {
                returnInsts.add(as<IRReturn>(inst));
            }
        }
    }

    // Rewrite return inst into a store + return void.
    for (auto returnInst : returnInsts)
    {
        builder.setInsertBefore(returnInst);
        builder.emitStore(outParam, returnInst->getVal());
        builder.emitReturn();
        SLANG_RELEASE_ASSERT(!returnInst->hasUses());
        returnInst->removeAndDeallocate();
    }

    // Rewrite call sites.
    List<IRCall*> callSites;
    for (auto use = func->firstUse; use; use = use->nextUse)
    {
        if (auto call = as<IRCall>(use->getUser()))
        {
            if (call->getCallee() == func)
                callSites.add(call);
        }
    }
    for (auto call : callSites)
    {
        // `legalizeArrayReturnType` leaves a function that is called at module scope unchanged, so
        // every call is in a block, which can hold the instructions created below.
        SLANG_ASSERT(as<IRBlock>(call->getParent()));
        builder.setInsertBefore(call);
        auto tmpVar = builder.emitVar(arrayType);
        List<IRInst*> args;
        for (UInt i = 0; i < call->getArgCount(); i++)
        {
            args.add(call->getArg(i));
        }
        args.add(tmpVar);
        builder.emitCallInst(builder.getVoidType(), func, args);
        auto load = builder.emitLoad(tmpVar);
        call->replaceUsesWith(load);
        call->removeAndDeallocate();
    }
}

// Return true if `func` is called at module scope, where a call is the value of a global constant.
static bool isCalledAtModuleScope(IRFunc* func)
{
    for (auto use = func->firstUse; use; use = use->nextUse)
    {
        auto call = as<IRCall>(use->getUser());
        if (call && call->getCallee() == func && as<IRModuleInst>(call->getParent()))
            return true;
    }
    return false;
}

void legalizeArrayReturnType(IRModule* module)
{
    IRBuilder builder(module);

    for (auto inst : module->getGlobalInsts())
    {
        if (auto func = as<IRFunc>(inst))
        {
            if (func->getResultType()->getOp() == kIROp_ArrayType)
            {
                // A call at module scope is the value of a global constant, as in
                // `static const int kTable[3] = makeTable(1);`. Module scope has no order of
                // execution, so it cannot hold the temporary `var`, the call that writes to it and
                // the `load` that `makeFuncReturnViaOutParam` creates at a call site, and a
                // function that is called there keeps returning its array. Only the host-style CPU
                // targets keep such a call until this pass, and they can return an array by value.
                if (isCalledAtModuleScope(func))
                    continue;
                makeFuncReturnViaOutParam(builder, func);
            }
        }
    }
}
} // namespace Slang
