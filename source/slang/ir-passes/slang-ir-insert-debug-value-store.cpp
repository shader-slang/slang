#include "slang-ir-insert-debug-value-store.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
bool DebugValueStoreContext::isTypeKind(IRInst* inst)
{
    if (!inst)
        return true;
    switch (inst->getOp())
    {
    case kIROp_TypeKind:
    case kIROp_TypeType:
        return true;
    default:
        return false;
    }
}
bool DebugValueStoreContext::isDebuggableType(IRType* type)
{
    if (bool* result = m_mapTypeToDebugability.tryGetValue(type))
        return *result;

    // We record the type as not debuggable before we look into it, so that reaching the type
    // again ends the walk with that answer instead of repeating the walk without end. Lowering
    // asks about types whose walk comes back to them: `struct TA { TB tb; }` with
    // `struct TB { TA ta[2]; }` holds itself, which is an error that a later pass reports, and
    // the walk of `Chain<int>` for `struct Chain<T> { Marked<Chain<Chain<T>>> marked; }` looks
    // into the generic and into its type arguments, where it finds `Chain` again.
    m_mapTypeToDebugability[type] = false;

    bool debuggable = false;
    switch (type->getOp())
    {
    case kIROp_VoidType:
        break;
    case kIROp_StructType:
        {
            auto structType = static_cast<IRStructType*>(type);
            bool structDebuggable = true;
            for (auto field : structType->getFields())
            {
                if (!isDebuggableType(field->getFieldType()))
                {
                    structDebuggable = false;
                    break;
                }
            }
            debuggable = structDebuggable;
            break;
        }
    case kIROp_ArrayType:
    case kIROp_UnsizedArrayType:
        {
            auto arrayType = static_cast<IRArrayTypeBase*>(type);
            debuggable = isDebuggableType(arrayType->getElementType());
            break;
        }
    case kIROp_HLSLInputPatchType:
    case kIROp_HLSLOutputPatchType:
    case kIROp_HLSLTriangleStreamType:
        {
            auto elementType = as<IRType>(type->getOperand(0));
            debuggable = isDebuggableType(elementType);
            break;
        }
    case kIROp_VectorType:
    case kIROp_MatrixType:
    case kIROp_PtrType:
        debuggable = true;
        break;
    case kIROp_Param:
        // Assume generic parameters are debuggable.
        debuggable = true;
        break;
    case kIROp_Specialize:
        {
            auto specType = as<IRSpecialize>(type);
            auto specTypeDebuggable =
                isDebuggableType((IRType*)getResolvedInstForDecorations(specType));
            if (!specTypeDebuggable)
                break;
            for (UInt i = 0; i < specType->getArgCount(); i++)
            {
                auto arg = specType->getArg(i);
                if (isTypeKind(arg->getDataType()) &&
                    !isDebuggableType((IRType*)specType->getArg(i)))
                {
                    specTypeDebuggable = false;
                    break;
                }
            }
            debuggable = false; // specTypeDebuggable;
            break;
        }
    case kIROp_EnumType:
        {
            auto enumType = as<IREnumType>(type);
            debuggable = isDebuggableType(enumType->getTagType());
            break;
        }
    default:
        if (as<IRBasicType>(type))
            debuggable = true;
        break;
    }
    m_mapTypeToDebugability[type] = debuggable;
    return debuggable;
}

// True if `type` (after unwrapping attributed types) is a leaf opaque handle eligible for a
// source-level debug variable: a texture or a sampler-state-family type. Deliberately narrower than
// the broad isResourceType legalization classifier — no array unwrapping, no buffer / pointer-like
// / subpass / builtin-generic shapes — because only these leaf handles get a DebugLocalVariable
// with no backing OpVariable.
static bool isSupportedOpaqueDebugHandleType(IRType* type)
{
    type = (IRType*)unwrapAttributedType(type);
    return as<IRTextureTypeBase>(type) || as<IRSamplerStateTypeBase>(type);
}

// True if a function-local `var`/`let` of `type` should get a source-level DebugVar. Extends
// isDebuggableType (scalars/vectors/matrices and aggregates of those) with the supported opaque
// leaf handles: unlike plain data, a handle gets a DebugLocalVariable with no backing OpVariable
// and is bound to its lowered SSA value by a DebugValue. This is a type decision only; whether the
// concrete lowered value is a representable DebugValue operand is checked in SPIR-V legalization.
bool DebugValueStoreContext::isDebugVarTypeSupported(IRType* type)
{
    return isDebuggableType(type) || isSupportedOpaqueDebugHandleType(type);
}

void DebugValueStoreContext::insertDebugValueStore(IRFunc* func)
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
    auto params = collectParams(firstBlock);
    // The argument index of a parameter's debug variable is the parameter's position in the
    // function's IR signature, counting the parameters that get no debug variable. A pass that
    // changes the parameter list renumbers the variables with `remapDebugVarArgIndices`.
    Index paramIndex = -1;
    for (auto param : params)
    {
        paramIndex++;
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
        if (!isDebuggableType(paramType))
            continue;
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
                    if (!isDebugVarTypeSupported(varType))
                        continue;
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

    // Helper func to insert debugValue updates.
    auto setDebugValue = [&](IRInst* debugVar, IRInst* newValue, ArrayView<IRInst*> accessChain)
    {
        auto ptr = builder.emitElementAddress(debugVar, accessChain);
        builder.emitDebugValue(ptr, newValue);
    };
    for (auto block : func->getBlocks())
    {
        IRInst* nextInst = nullptr;
        for (auto inst = block->getFirstInst(); inst; inst = nextInst)
        {
            nextInst = inst->getNextInst();

            if (auto storeInst = as<IRStore>(inst))
            {
                List<IRInst*> accessChain;
                auto varInst = getRootAddr(storeInst->getPtr(), accessChain);
                IRInst* debugVar = nullptr;
                if (mapVarToDebugVar.tryGetValue(varInst, debugVar))
                {
                    builder.setInsertAfter(storeInst);
                    setDebugValue(debugVar, storeInst->getVal(), accessChain.getArrayView());
                }
            }
            else if (auto swizzledStore = as<IRSwizzledStore>(inst))
            {
                List<IRInst*> accessChain;
                auto varInst = getRootAddr(swizzledStore->getDest(), accessChain);
                IRInst* debugVar = nullptr;
                if (mapVarToDebugVar.tryGetValue(varInst, debugVar))
                {
                    builder.setInsertAfter(swizzledStore);
                    auto loadVal = builder.emitLoad(swizzledStore->getDest());
                    setDebugValue(debugVar, loadVal, accessChain.getArrayView());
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
                    auto varInst = getRootAddr(arg, accessChain);
                    IRInst* debugVar = nullptr;
                    if (mapVarToDebugVar.tryGetValue(varInst, debugVar))
                    {
                        builder.setInsertAfter(callInst);
                        auto loadVal = builder.emitLoad(arg);
                        setDebugValue(debugVar, loadVal, accessChain.getArrayView());
                    }
                }
            }
        }
    }
}

void insertDebugValueStore(DebugValueStoreContext& context, IRModule* module)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        if (auto genericInst = as<IRGeneric>(globalInst))
        {
            if (auto func = as<IRFunc>(findGenericReturnVal(genericInst)))
            {
                context.insertDebugValueStore(func);
            }
        }
        else if (auto func = as<IRFunc>(globalInst))
        {
            context.insertDebugValueStore(func);
        }
    }
}

void remapDebugVarArgIndices(IRFunc* func, ArrayView<Index> newArgIndices)
{
    // An inlined callee's parameter variables also carry argument indices, but those refer to the
    // callee's parameter list, so we renumber only the variables scoped to `func` itself.
    auto debugFuncDecoration = func->findDecoration<IRDebugFuncDecoration>();
    if (!debugFuncDecoration)
        return;
    auto debugFunc = debugFuncDecoration->getDebugFunc();

    List<IRDebugVar*> paramDebugVars;
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            auto debugVar = as<IRDebugVar>(inst);
            if (debugVar && debugVar->getScope() == debugFunc && debugVar->getArgIndex())
                paramDebugVars.add(debugVar);
        }
    }

    IRBuilder builder(func);
    for (auto debugVar : paramDebugVars)
    {
        auto oldIndex = Index(cast<IRIntLit>(debugVar->getArgIndex())->getValue());
        SLANG_RELEASE_ASSERT(oldIndex >= 0 && oldIndex < newArgIndices.getCount());
        auto newIndex = newArgIndices[oldIndex];
        if (newIndex >= 0)
        {
            if (newIndex != oldIndex)
            {
                builder.setInsertBefore(debugVar);
                debugVar->setArgIndex(builder.getIntValue(builder.getUIntType(), newIndex));
            }
            continue;
        }

        // The parameter no longer exists, but the value that replaced it, such as the global
        // resource that specialization substitutes for a resource parameter, still describes the
        // source variable, so the variable lives on as a local one: we drop its argument index in
        // place, which keeps its identity for the passes that map or clone debug variables.
        debugVar->clearArgIndexOperand();
    }
}

void remapDebugVarArgIndices(IRFunc* func, ArrayView<IRParam*> originalParams)
{
    auto params = collectParams(func);
    List<Index> newArgIndices;
    for (auto param : originalParams)
        newArgIndices.add(params.indexOf(param));
    remapDebugVarArgIndices(func, newArgIndices.getArrayView());
}

void remapDebugVarArgIndices(IRFunc* func, ArrayView<IRInst*> oldParamReplacements)
{
    // A replacement that is not a parameter, such as the global resource that specialization
    // substitutes for a resource parameter, becomes null and so ends its argument index.
    List<IRParam*> replacementParams;
    for (auto replacement : oldParamReplacements)
        replacementParams.add(as<IRParam>(replacement));
    remapDebugVarArgIndices(func, replacementParams.getArrayView());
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
