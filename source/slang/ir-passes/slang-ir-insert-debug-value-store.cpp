#include "slang-ir-insert-debug-value-store.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
void expandDebugValuePackBindings(IRInst* packValue, ArrayView<IRInst*> elements)
{
    // Consider `out expand each T values` specialized with T = (uint, float).
    // Parameter expansion produces two reference parameters. Bind those references to the
    // source pack's element fragments directly, so debug metadata does not require a runtime
    // aggregate containing OutParam values. The fragment types retain each scalar parameter's
    // reference convention, just like an ordinary scalar reference parameter's debug binding.
    List<IRDebugValue*> bindings;
    for (auto use = packValue->firstUse; use; use = use->nextUse)
        if (auto binding = as<IRDebugValue>(use->getUser()))
            if (binding->getValue() == packValue)
                bindings.add(binding);

    IRBuilder builder(packValue);
    for (auto binding : bindings)
    {
        builder.setInsertBefore(binding);
        for (Index i = 0; i < elements.getCount(); ++i)
        {
            auto element = elements[i];
            auto fragment = builder.emitElementAddress(
                builder.getPtrType(element->getFullType()),
                binding->getDebugVar(),
                builder.getIntValue(builder.getIntType(), i));
            auto update = builder.emitDebugValue(fragment, element);
            copyNameHintAndDebugDecorations(update, binding);
        }
        binding->removeAndDeallocate();
    }
}

/// Reuses the types of the original address chain when describing a variable fragment.
/// Consider a store to `Pair<uint>.x` before specialization: lowering already computed the field
/// address type, while rediscovering it from the generic struct would require specialization.
static void emitDebugValueUpdate(
    IRBuilder& builder,
    IRInst* debugVar,
    IRInst* newValue,
    const List<IRInst*>& accessChain,
    const List<IRInst*>& accessTypes)
{
    auto ptr = builder.emitElementAddress(
        debugVar,
        accessChain.getArrayView(),
        accessTypes.getArrayView());
    builder.emitDebugValue(ptr, newValue);
}

/// Records source variables before SSA promotion erases their storage and assignments.
/// All declared types participate; specialization and target lowering preserve their
/// representation.
static void insertDebugValueStore(IRFunc* func)
{
    IRBuilder builder(func);
    Dictionary<IRInst*, IRInst*> mapVarToDebugVar;
    auto firstBlock = func->getFirstBlock();
    if (!firstBlock)
        return;
    auto funcDebugLoc = func->findDecoration<IRDebugLocationDecoration>();
    if (!funcDebugLoc)
        return;
    auto funcDebugDecor = func->findDecoration<IRDebugFuncDecoration>();
    SLANG_RELEASE_ASSERT(funcDebugDecor && "function has DebugLocation but no DebugFunc");
    auto debugFunc = funcDebugDecor->getDebugFunc();
    List<IRInst*> params;
    for (auto param : firstBlock->getParams())
    {
        params.add(param);
    }
    Index paramIndex = 0;
    for (auto param : params)
    {
        builder.setInsertBefore(firstBlock->getFirstOrdinaryInst());
        auto paramType = param->getDataType();
        bool isRefParam = false;
        if (auto outType = as<IROutParamTypeBase>(paramType))
        {
            isRefParam = true;
            paramType = outType->getValueType();
        }
        else if (auto ptrType = as<IRBorrowInParamType>(param->getDataType()))
        {
            isRefParam = true;
            paramType = ptrType->getValueType();
        }
        else if (auto refType = as<IRRefParamType>(param->getDataType()))
        {
            isRefParam = true;
            paramType = refType->getValueType();
        }
        auto debugVar = builder.emitDebugVar(
            paramType,
            funcDebugLoc->getSource(),
            funcDebugLoc->getLine(),
            funcDebugLoc->getCol(),
            debugFunc,
            builder.getIntValue(builder.getUIntType(), paramIndex));
        copyNameHintAndDebugDecorations(debugVar, param);

        // A reference parameter's variable lives in the storage that the parameter refers to, so
        // we declare that location; a debugger that reads the storage then sees every write to it,
        // including writes through other references. We still record the values written through
        // the parameter below, because they describe the variable wherever the location does not
        // survive: a backend may be unable to refer to the address, and once a call is inlined,
        // SSA promotion can remove the caller's storage along with the declaration.
        if (isRefParam)
            builder.emitDebugDeclare(debugVar, param);

        mapVarToDebugVar[param] = debugVar;

        // Map any in-param proxy vars to the debug var.
        bool hasProxyVar = false;
        for (auto use = param->firstUse; use; use = use->nextUse)
        {
            if (auto inParamProxyVarDecor = as<IRInParamProxyVarDecoration>(use->getUser()))
            {
                mapVarToDebugVar[inParamProxyVarDecor->parent] = debugVar;
                hasProxyVar = true;
            }
        }

        // Store the initial value of the parameter into the debug var. An `out` parameter has no
        // initial value, because the storage it refers to is uninitialized on entry.
        IRInst* paramVal = nullptr;
        if (!isRefParam)
        {
            paramVal = param;
        }
        else if (
            as<IRBorrowInOutParamType>(param->getDataType()) ||
            as<IRBorrowInParamType>(param->getDataType()) ||
            as<IRRefParamType>(param->getDataType()))
        {
            paramVal = builder.emitLoad(param);
        }

        if (paramVal && !hasProxyVar)
        {
            builder.emitDebugValue(debugVar, paramVal);
        }
        paramIndex++;
    }

    for (auto block : func->getBlocks())
    {
        IRInst* nextInst = nullptr;
        for (auto inst = block->getFirstInst(); inst; inst = nextInst)
        {
            nextInst = inst->getNextInst();
            if (auto varInst = as<IRVar>(inst))
            {
                if (auto debugLoc = varInst->findDecoration<IRDebugLocationDecoration>())
                {
                    auto varType = tryGetPointedToType(&builder, varInst->getDataType());
                    builder.setInsertBefore(varInst);
                    auto debugVar = builder.emitDebugVar(
                        varType,
                        debugLoc->getSource(),
                        debugLoc->getLine(),
                        debugLoc->getCol(),
                        debugLoc->getScope());
                    copyNameHintAndDebugDecorations(debugVar, varInst);
                    mapVarToDebugVar[varInst] = debugVar;
                }
            }
        }
    }

    // Collect all stores and insert debug value insts to update debug vars.

    for (auto block : func->getBlocks())
    {
        IRInst* nextInst = nullptr;
        for (auto inst = block->getFirstInst(); inst; inst = nextInst)
        {
            nextInst = inst->getNextInst();

            if (auto storeInst = as<IRStore>(inst))
            {
                List<IRInst*> accessChain;
                List<IRInst*> accessTypes;
                auto varInst = getRootAddr(storeInst->getPtr(), accessChain, &accessTypes);
                IRInst* debugVar = nullptr;
                if (mapVarToDebugVar.tryGetValue(varInst, debugVar))
                {
                    builder.setInsertAfter(storeInst);
                    emitDebugValueUpdate(
                        builder,
                        debugVar,
                        storeInst->getVal(),
                        accessChain,
                        accessTypes);
                }
            }
            else if (auto swizzledStore = as<IRSwizzledStore>(inst))
            {
                List<IRInst*> accessChain;
                List<IRInst*> accessTypes;
                auto varInst = getRootAddr(swizzledStore->getDest(), accessChain, &accessTypes);
                IRInst* debugVar = nullptr;
                if (mapVarToDebugVar.tryGetValue(varInst, debugVar))
                {
                    builder.setInsertAfter(swizzledStore);
                    auto loadVal = builder.emitLoad(swizzledStore->getDest());
                    emitDebugValueUpdate(builder, debugVar, loadVal, accessChain, accessTypes);
                }
            }
            else if (auto callInst = as<IRCall>(inst))
            {
                auto funcValue = getResolvedInstForDecorations(callInst->getCallee());
                if (!funcValue)
                    continue;
                for (UInt i = 0; i < callInst->getArgCount(); i++)
                {
                    auto arg = callInst->getArg(i);
                    if (!as<IRPtrTypeBase>(arg->getDataType()))
                        continue;
                    List<IRInst*> accessChain;
                    List<IRInst*> accessTypes;
                    auto varInst = getRootAddr(arg, accessChain, &accessTypes);
                    IRInst* debugVar = nullptr;
                    if (mapVarToDebugVar.tryGetValue(varInst, debugVar))
                    {
                        builder.setInsertAfter(callInst);
                        auto loadVal = builder.emitLoad(arg);
                        emitDebugValueUpdate(builder, debugVar, loadVal, accessChain, accessTypes);
                    }
                }
            }
        }
    }
}

void insertDebugValueStore(IRModule* module)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        if (auto genericInst = as<IRGeneric>(globalInst))
        {
            if (auto func = as<IRFunc>(findGenericReturnVal(genericInst)))
            {
                insertDebugValueStore(func);
            }
        }
        else if (auto func = as<IRFunc>(globalInst))
        {
            insertDebugValueStore(func);
        }
    }
}

/// Removes every `DebugValue` that records a value of the debug variable at `debugVarAddr`, which
/// is a `DebugVar` or an access chain into one, together with the access chains that only those
/// `DebugValue`s used.
static void removeDebugValuesOfDebugVar(IRInst* debugVarAddr)
{
    List<IRInst*> users;
    for (auto use = debugVarAddr->firstUse; use; use = use->nextUse)
        users.add(use->getUser());
    for (auto user : users)
    {
        if (auto debugValue = as<IRDebugValue>(user))
        {
            if (debugValue->getDebugVar() == debugVarAddr)
                debugValue->removeAndDeallocate();
        }
        else if (
            (as<IRFieldAddress>(user) || as<IRGetElementPtr>(user)) &&
            user->getOperand(0) == debugVarAddr)
        {
            removeDebugValuesOfDebugVar(user);
            if (!user->hasUses())
                user->removeAndDeallocate();
        }
    }
}

/// Chooses, for each debug variable that has a `DebugDeclare`, between the two descriptions that
/// insertDebugValueStore gives a reference parameter: the declaration of the storage that the
/// variable lives in, and the `DebugValue`s that record what is written through the parameter.
/// Both exist in the IR because the declared address does not always survive to emission: SSA
/// promotion removes the caller's storage of an inlined parameter, and a backend may be unable to
/// name an address such as a dynamically indexed buffer element.
///
/// We choose for the variable as a whole. If `isDeclarationExpressible` accepts every declaration
/// of the variable, we keep the declarations and remove all of its `DebugValue`s. If it rejects
/// any one of them, we remove all of the declarations and keep the `DebugValue`s.
///
/// We prefer the declarations because a debugger that reads the declared storage sees every write
/// to it, including a write through another reference, whereas a `DebugValue` is a snapshot of one
/// write through this parameter. The values are redundant once the declarations describe the
/// variable, and removing them lets dead-code elimination remove the loads that only they used.
void resolveDebugDeclares(
    IRModule* module,
    const Func<bool, IRDebugDeclare*>& isDeclarationExpressible)
{
    List<IRDebugVar*> debugVars;
    for (auto globalInst : module->getGlobalInsts())
    {
        auto code = as<IRGlobalValueWithCode>(globalInst);
        if (!code)
            continue;
        for (auto block : code->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (auto debugVar = as<IRDebugVar>(inst))
                    debugVars.add(debugVar);
            }
        }
    }

    for (auto debugVar : debugVars)
    {
        List<IRDebugDeclare*> declares;
        bool expressible = true;
        for (auto use = debugVar->firstUse; use; use = use->nextUse)
        {
            auto debugDeclare = as<IRDebugDeclare>(use->getUser());
            if (!debugDeclare)
                continue;
            SLANG_RELEASE_ASSERT(debugDeclare->getDebugVar() == debugVar);
            declares.add(debugDeclare);
            expressible = expressible && isDeclarationExpressible(debugDeclare);
        }
        if (declares.getCount() == 0)
            continue;
        if (expressible)
        {
            removeDebugValuesOfDebugVar(debugVar);
        }
        else
        {
            for (auto debugDeclare : declares)
                debugDeclare->removeAndDeallocate();
        }
    }
}

} // namespace Slang
