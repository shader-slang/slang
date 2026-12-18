#include "slang-ir-specialize-address-space.h"

#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{
struct AddressSpaceContext : public AddressSpaceSpecializationContext
{
    IRModule* module;

    Dictionary<IRInst*, AddressSpace> mapInstToAddrSpace;
    InitialAddressSpaceAssigner* addrSpaceAssigner;
    HashSet<IRFunc*> functionsToConsiderRemoving;
    DiagnosticSink* sink = nullptr;

    // Key results by the actual specialization. A missing entry means its return
    // instructions haven't supplied a concrete space yet, even if its signature has one.
    Dictionary<IRFunc*, AddressSpace> resultAddrSpaces;
    HashSet<IRFunc*> scheduledCallees;
    HashSet<IRInst*> diagnosedAddrSpaceConflicts;

    AddressSpaceContext(
        IRModule* inModule,
        InitialAddressSpaceAssigner* inAddrSpaceAssigner,
        DiagnosticSink* inSink)
        : module(inModule), addrSpaceAssigner(inAddrSpaceAssigner), sink(inSink)
    {
    }

    AddressSpace getAddressSpaceFromVarType(IRInst* type)
    {
        return addrSpaceAssigner->getAddressSpaceFromVarType(type);
    }

    AddressSpace getLeafInstAddressSpace(IRInst* inst)
    {
        return addrSpaceAssigner->getLeafInstAddressSpace(inst);
    }

    AddressSpace getAddrSpace(IRInst* inst) override
    {
        auto addrSpace = mapInstToAddrSpace.tryGetValue(inst);
        if (addrSpace)
            return *addrSpace;
        return AddressSpace::Generic;
    }

    List<IRFunc*> workList;

    struct FuncSpecializationKey
    {
    private:
        IRFunc* func;
        List<AddressSpace> argAddrSpaces;
        HashCode hashCode;

    public:
        IRFunc* getFunc() const { return func; }
        ArrayView<AddressSpace> getArgAddrSpaces() const { return argAddrSpaces.getArrayView(); }

        FuncSpecializationKey() = default;

        FuncSpecializationKey(IRFunc* func, List<AddressSpace> argAddrSpaces)
            : func(func), argAddrSpaces(argAddrSpaces)
        {
            Hasher hasher;
            hasher.addHash(Slang::getHashCode(func));
            for (auto addrSpace : argAddrSpaces)
            {
                hasher.addHash((HashCode)addrSpace);
            }
            hashCode = hasher.getResult();
        }

        bool operator==(const FuncSpecializationKey& key) const
        {
            if (func != key.func)
                return false;
            if (argAddrSpaces.getCount() != key.argAddrSpaces.getCount())
                return false;
            for (Index i = 0; i < argAddrSpaces.getCount(); i++)
            {
                if (argAddrSpaces[i] != key.argAddrSpaces[i])
                    return false;
            }
            return true;
        }

        HashCode getHashCode() const { return hashCode; }
    };

    Dictionary<FuncSpecializationKey, IRFunc*> functionSpecializations;

    // Maps each clone created by `specializeFunc` to the unspecialized function it was cloned
    // from. Invariant: a `FuncSpecializationKey` is always built from an unspecialized function,
    // so a call that already targets a specialization is keyed through this map (see
    // `getUnspecializedFunc`), and one lookup is enough.
    //
    // A call can already target a specialization when its caller is processed because:
    // - a caller is processed again when a callee's result address space becomes known;
    // - a function that was processed before it is cloned passes its rewritten calls on to the
    //   clone.
    // Keying such a call on the unspecialized function finds the existing specialization
    // instead of specializing the specialization.
    Dictionary<IRFunc*, IRFunc*> specializationOrigin;

    // Returns the unspecialized function `func` was cloned from, or `func` itself if it is not a
    // specialization.
    IRFunc* getUnspecializedFunc(IRFunc* func)
    {
        if (auto origin = specializationOrigin.tryGetValue(func))
            return *origin;
        return func;
    }

    // Clones `key.getFunc()` with its pointer parameters retyped to the key's address spaces,
    // records the clone in `functionSpecializations` (under `key`) and in `specializationOrigin`,
    // and returns it. `key.getFunc()` must be an unspecialized function, never a clone.
    IRFunc* specializeFunc(const FuncSpecializationKey& key)
    {
        auto func = key.getFunc();
        SLANG_ASSERT(!specializationOrigin.containsKey(func));
        IRCloneEnv cloneEnv;
        IRBuilder builder(module);

        // First, clone the function body.
        builder.setInsertBefore(func);
        auto specializedFunc = as<IRFunc>(cloneInst(&cloneEnv, &builder, func));

        // Update the parameter types with new address spaces in the specialized function. A
        // `groupshared` parameter's full type wraps its pointer type in the group-shared rate, as
        // in `RateQualified(GroupShared, RefParam(T))`, so we read and replace the data type
        // inside the rate.
        //
        Index paramIndex = 0;
        for (auto param : specializedFunc->getParams())
        {
            auto paramType = param->getDataType();
            auto ptrType = as<IRPtrTypeBase>(paramType);
            if (ptrType)
            {
                auto paramAddrSpace = key.getArgAddrSpaces()[paramIndex];
                auto newParamType = builder.getPtrType(
                    ptrType->getOp(),
                    ptrType->getValueType(),
                    ptrType->getAccessQualifier(),
                    paramAddrSpace,
                    ptrType->getDataLayout());
                setDataType(param, newParamType);
                mapInstToAddrSpace[param] = paramAddrSpace;
            }
            paramIndex++;
        }

        // Update the function type.
        fixUpFuncType(specializedFunc);

        functionSpecializations[key] = specializedFunc;
        specializationOrigin[specializedFunc] = func;
        return specializedFunc;
    }

    bool updateAddrSpace(IRInst* inst, AddressSpace space)
    {
        if (space == AddressSpace::Generic || getAddrSpace(inst) == space)
            return false;
        mapInstToAddrSpace[inst] = space;
        return true;
    }

    // A function's return paths must agree on the pointer address space for this target.
    // The same rule applies to block arguments and writes to a local pointer variable.
    struct PointerJoin
    {
        AddressSpace space = AddressSpace::Generic;
        bool conflict = false;
    };

    // Normalize even the first concrete input. For example, a Metal function returning a
    // user pointer on one path and a buffer element on another must infer Global in either
    // order, even when one of the two paths is still waiting for a callee to resolve.
    void addToJoin(PointerJoin& joined, AddressSpace incoming)
    {
        if (joined.conflict || incoming == AddressSpace::Generic)
            return;

        auto space = addrSpaceAssigner->getAddressSpaceForJoin(incoming);
        if (joined.space == AddressSpace::Generic)
            joined.space = space;
        else if (joined.space != space)
        {
            joined.space = AddressSpace::Generic;
            joined.conflict = true;
        }
    }

    // We need at least one concrete address space to propagate the result.
    // Other inputs may still be unresolved.
    bool canUseJoinedAddressSpace(IRInst* owner, const PointerJoin& joined)
    {
        if (!joined.conflict)
            return joined.space != AddressSpace::Generic;

        // A diagnostic sink controls reporting only. A debug variable mirrors a real
        // variable and must never reject a program or duplicate a diagnostic.
        if (sink && owner->getOp() != kIROp_DebugVar && diagnosedAddrSpaceConflicts.add(owner))
            sink->diagnose(Diagnostics::InconsistentPointerAddressSpace{
                .inst = owner,
                .location = owner->sourceLoc});
        return false;
    }

    // A predecessor may resolve in a later iteration, so recheck all incoming values.
    AddressSpace resolvePhiAddrSpace(IRInst* param)
    {
        PointerJoin joined;
        for (auto arg : getPhiArgs(param))
            addToJoin(joined, getAddrSpace(arg));
        return canUseJoinedAddressSpace(param, joined) ? joined.space : AddressSpace::Generic;
    }

    // Only form the key once the pointer arguments have resolved. A genuinely generic
    // argument can still participate alongside a concrete one on other targets.
    bool processCall(IRCall* call, IRFunc* callee)
    {
        List<AddressSpace> argSpaces;
        bool specialize = false;
        for (UInt i = 0; i < call->getArgCount(); ++i)
        {
            auto arg = call->getArg(i);
            auto space = getAddrSpace(arg);
            if (space == AddressSpace::Generic && as<IRPtrTypeBase>(arg->getDataType()) &&
                getAddressSpaceFromVarType(arg->getDataType()) != AddressSpace::Generic)
                return false;
            argSpaces.add(space);
            specialize |= space != AddressSpace::Generic;
        }

        if (specialize)
        {
            FuncSpecializationKey key(getUnspecializedFunc(callee), argSpaces);
            auto existing = functionSpecializations.tryGetValue(key);
            auto target = existing ? *existing : specializeFunc(key);
            if (target != callee)
            {
                IRBuilder builder(call);
                builder.setInsertBefore(call);
                call = as<IRCall>(builder.replaceOperand(call->getOperands(), target));
                functionsToConsiderRemoving.add(callee);
                callee = target;
            }
        }
        if (scheduledCallees.add(callee))
            workList.add(callee);

        if (as<IRPtrTypeBase>(callee->getResultType()))
        {
            if (auto resolved = resultAddrSpaces.tryGetValue(callee))
                return updateAddrSpace(call, *resolved);
            return false;
        }
        return updateAddrSpace(call, getAddressSpaceFromVarType(call->getDataType()));
    }

    // Process the body until its local facts stabilize, then publish one result for all
    // returns. Callers only consume published results, so in read(bar(&buf[i])) we never
    // specialize read for the provisional Device type of bar's result.
    bool processFunction(IRFunc* func)
    {
        PointerJoin result;
        bool changed = true;
        while (changed)
        {
            changed = false;
            result = {};
            for (auto block : func->getBlocks())
            {
                bool isFirstBlock = block == func->getFirstBlock();
                for (auto inst : block->getChildren())
                {
                    // Use declared spaces for leaves. A call, a derived address or a load
                    // of a local pointer slot gets its space from its producer instead.
                    switch (inst->getOp())
                    {
                    case kIROp_Param:
                        if (!isFirstBlock)
                        {
                            changed |= updateAddrSpace(inst, resolvePhiAddrSpace(inst));
                            continue;
                        }
                        break;
                    case kIROp_GetElementPtr:
                    case kIROp_FieldAddress:
                    case kIROp_GetOffsetPtr:
                        changed |= updateAddrSpace(inst, getAddrSpace(inst->getOperand(0)));
                        continue;
                    case kIROp_Var:
                    case kIROp_DebugVar:
                        changed |= reconcilePointerSlotWithStoredValue(inst);
                        break;
                    case kIROp_Load:
                        // A pointer loaded from a local slot follows the values stored there.
                        if (as<IRPtrTypeBase>(inst->getDataType()) &&
                            as<IRVar>(as<IRLoad>(inst)->getPtr()))
                            continue;
                        break;
                    case kIROp_Return:
                        // A function can have several return paths but only one result type.
                        // Collect their address spaces here. Defer updating the signature until
                        // we've processed the whole body and checked for conflicts.
                        if (as<IRPtrTypeBase>(func->getResultType()))
                            addToJoin(result, getAddrSpace(inst->getOperand(0)));
                        continue;
                    case kIROp_Call:
                        {
                            auto call = as<IRCall>(inst);
                            auto callee = as<IRFunc>(call->getCallee());
                            if (callee && callee->getFirstBlock())
                            {
                                changed |= processCall(call, callee);
                                continue;
                            }
                            // A declaration has no returns to inspect. Trust its signature.
                            break;
                        }
                    }

                    if (mapInstToAddrSpace.containsKey(inst))
                        continue;
                    auto space = getAddressSpaceFromVarType(inst->getDataType());
                    if (space == AddressSpace::Generic)
                    {
                        if (inst->getOp() == kIROp_BitCast)
                            space = getAddrSpace(inst->getOperand(0));
                        else if (
                            inst->getOp() == kIROp_Var || inst->getOp() == kIROp_Load ||
                            inst->getOp() == kIROp_RWStructuredBufferGetElementPtr)
                            addrSpaceAssigner->tryAssignAddressSpace(inst, space);
                    }
                    changed |= updateAddrSpace(inst, space);
                }
            }
        }

        // A newly resolved callee may reveal a conflict on a different return path.
        // Check the previously inferred space along with this visit's returns. If they
        // agree, callers already have the result and need no further work.
        auto previous = resultAddrSpaces.tryGetValue(func);
        if (previous)
            addToJoin(result, *previous);
        if (!canUseJoinedAddressSpace(func, result) || previous)
            return false;

        // Save the first known return address space and update the signature if needed.
        resultAddrSpaces[func] = result.space;
        auto ptr = as<IRPtrTypeBase>(func->getResultType());
        if (!ptr->hasAddressSpace() || ptr->getAddressSpace() != result.space)
        {
            IRBuilder builder(func);
            fixUpFuncType(
                func,
                builder.getPtrType(
                    ptr->getOp(),
                    ptr->getValueType(),
                    ptr->getAccessQualifier(),
                    result.space,
                    ptr->getDataLayout()));
        }

        // Return true so processModule() puts each caller back on the work list.
        // For example, suppose we are processing `foo` and `bar` calls it.
        //
        //     void bar() { int* x = foo(); }
        //
        // When we first visited `bar`, `foo` had no entry in resultAddrSpaces.
        // So processCall() left the address space of `%x` unknown.
        //
        // Now processModule() finds the call instruction `%x = call foo()` and adds
        // its parent function, `bar`, to the work list for the next round.
        // When we visit `bar` again, processCall() uses the result we just saved
        // for `foo` to set the address space of `%x`. We need this second visit
        // even if the signature of `foo` stayed the same.
        return true;
    }

    static void setDataType(IRInst* inst, IRType* dataType)
    {
        auto rate = inst->getRate();
        if (!rate)
        {
            inst->setFullType(dataType);
            return;
        }

        IRBuilder builder(inst);
        builder.setInsertBefore(inst);
        auto newType = builder.getRateQualifiedType(rate, dataType);
        inst->setFullType(newType);
    }

    void applyAddressSpaceToInstType()
    {
        for (auto [inst, addrSpace] : mapInstToAddrSpace)
        {
            auto ptrType = as<IRPtrTypeBase>(inst->getDataType());
            if (ptrType)
            {
                if (ptrType->getAddressSpace() != addrSpace)
                {
                    IRBuilder builder(inst);
                    auto newType = builder.getPtrType(
                        ptrType->getOp(),
                        ptrType->getValueType(),
                        ptrType->getAccessQualifier(),
                        addrSpace,
                        ptrType->getDataLayout());
                    setDataType(inst, newType);
                }
            }
        }
    }

    // Infer the contained pointer space from the stored values, including results
    // arriving in later rounds. Preserve the address space of the slot itself.
    bool reconcilePointerSlotWithStoredValue(IRInst* slot)
    {
        auto slotType = as<IRPtrTypeBase>(slot->getDataType());
        if (!slotType)
            return false;
        auto contained = as<IRPtrTypeBase>(slotType->getValueType());
        if (!contained)
            return false;

        PointerJoin stored;
        bool hasStore = false;
        for (auto use = slot->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (auto store = as<IRStore>(user))
            {
                if (store->getPtr() == slot)
                {
                    hasStore = true;
                    addToJoin(stored, getAddrSpace(store->getVal()));
                }
            }
            else if (auto debugValue = as<IRDebugValue>(user))
            {
                if (debugValue->getDebugVar() == slot)
                {
                    hasStore = true;
                    addToJoin(stored, getAddrSpace(debugValue->getValue()));
                }
            }
        }
        // An indirect write (for example, an out parameter) has no local value to join.
        if (!hasStore)
            addToJoin(stored, getAddressSpaceFromVarType(contained));
        if (!canUseJoinedAddressSpace(slot, stored))
            return false;
        auto space = stored.space;
        if (!contained->hasAddressSpace() || contained->getAddressSpace() != space)
        {
            IRBuilder builder(slot);
            auto newContained = builder.getPtrType(
                contained->getOp(),
                contained->getValueType(),
                contained->getAccessQualifier(),
                space,
                contained->getDataLayout());
            setDataType(slot, builder.getPtrTypeWithAddressSpace(newContained, slotType));
        }
        bool changed = false;
        for (auto use = slot->firstUse; use; use = use->nextUse)
            if (auto load = as<IRLoad>(use->getUser()))
                if (load->getPtr() == slot)
                    changed |= updateAddrSpace(load, space);
        return changed;
    }

    void processModule()
    {
        for (auto globalInst : module->getGlobalInsts())
        {
            auto addrSpace = getLeafInstAddressSpace(globalInst);
            if (addrSpace != AddressSpace::Generic)
            {
                mapInstToAddrSpace[globalInst] = addrSpace;
            }
            if (auto func = as<IRFunc>(globalInst))
            {
                if (func->findDecoration<IREntryPointDecoration>())
                {
                    scheduledCallees.add(func);
                    workList.add(func);
                }
            }
        }

        // A newly known result wakes callers even if it has the declared address space.
        HashSet<IRFunc*> newWorkList;
        while (workList.getCount())
        {
            for (Index i = 0; i < workList.getCount(); i++)
            {
                auto func = workList[i];
                if (processFunction(func))
                {
                    for (auto use = func->firstUse; use; use = use->nextUse)
                    {
                        if (auto callInst = as<IRCall>(use->getUser()))
                        {
                            if (callInst->getCallee() == func)
                                newWorkList.add(getParentFunc(callInst));
                        }
                    }
                }
            }
            workList.clear();
            for (auto f : newWorkList)
                workList.add(f);
            newWorkList.clear();
        }

        applyAddressSpaceToInstType();

        for (IRFunc* func : functionsToConsiderRemoving)
        {
            SLANG_ASSERT(!func->findDecoration<IREntryPointDecoration>());
            if (!func->hasUses())
                func->removeAndDeallocate();
        }
    }
};

void specializeAddressSpace(
    IRModule* module,
    InitialAddressSpaceAssigner* addrSpaceAssigner,
    DiagnosticSink* sink)
{
    AddressSpaceContext context(module, addrSpaceAssigner, sink);
    context.processModule();
}

void propagateAddressSpaceFromInsts(List<IRInst*>&& workList)
{
    HashSet<IRInst*> visited;
    auto addUserToWorkList = [&](IRInst* inst)
    {
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (visited.add(user))
                workList.add(user);
        }
    };
    for (auto item : workList)
    {
        visited.add(item);
    }
    for (Index i = 0; i < workList.getCount(); i++)
    {
        auto inst = workList[i];
        IRBuilder builder(inst);
        auto instPtrType = as<IRPtrTypeBase>(inst->getDataType());
        if (!instPtrType)
            continue;
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            builder.setInsertBefore(user);
            switch (user->getOp())
            {
            case kIROp_Loop:
            case kIROp_UnconditionalBranch:
                {
                    auto branch = as<IRUnconditionalBranch>(user);
                    UIndex phiIndex = (UIndex)(use - branch->getArgs());
                    auto param = getParamAt(branch->getTargetBlock(), phiIndex);
                    if (!param)
                        continue;
                    user = param;
                    break;
                }
            }
            switch (user->getOp())
            {
            case kIROp_FieldAddress:
            case kIROp_GetElementPtr:
            case kIROp_GetOffsetPtr:
            case kIROp_Param:
                {
                    auto valueType = tryGetPointedToType(&builder, user->getDataType());
                    if (!valueType)
                        continue;
                    auto newType = builder.getPtrTypeWithAddressSpace(valueType, instPtrType);
                    if (newType != user->getDataType())
                    {
                        user->setFullType(newType);
                        addUserToWorkList(user);
                    }
                    break;
                }
            }
        }
    }
}

AddressSpace NoOpInitialAddressSpaceAssigner::getAddressSpaceFromVarType(IRInst* type)
{
    if (auto ptrType = as<IRPtrTypeBase>(type))
    {
        if (ptrType->hasAddressSpace())
            return ptrType->getAddressSpace();
    }
    return AddressSpace::Generic;
}

AddressSpace NoOpInitialAddressSpaceAssigner::getLeafInstAddressSpace(IRInst*)
{
    return AddressSpace::Generic;
}

} // namespace Slang
