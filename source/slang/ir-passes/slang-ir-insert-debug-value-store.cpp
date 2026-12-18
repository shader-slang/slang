#include "slang-ir-insert-debug-value-store.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
/// Returns the type of the value that a parameter of type `paramType` passes, and sets
/// `outIsReference` when the parameter refers to that value's storage (`out`, `inout`, `borrow`
/// or `__ref`).
static IRType* getParameterValueType(IRType* paramType, bool& outIsReference)
{
    outIsReference = true;
    if (auto outType = as<IROutParamTypeBase>(paramType))
        return outType->getValueType();
    if (auto borrowType = as<IRBorrowInParamType>(paramType))
        return borrowType->getValueType();
    if (auto refType = as<IRRefParamType>(paramType))
        return refType->getValueType();
    outIsReference = false;
    return paramType;
}

/// Returns whether the storage that a reference parameter of type `paramType` refers to holds
/// a value on entry, which is the case for every reference convention except `out`.
static bool hasValueOnEntry(IRType* paramType)
{
    return !as<IROutParamType>(paramType);
}

namespace
{
/// How the debug information describes a source variable of a given type.
enum class DebugDescription
{
    /// Debug values record copies of the variable's values.
    Value,
    /// The type has storage but no copyable value, so only a declaration of the storage describes
    /// the variable, and we synthesize no load to record its value.
    StorageOnly,
    /// No debug variable describes the variable.
    None,
};

/// Classifies types by how the debug information can describe variables of them.
///
/// A mesh output such as `OutputVertices<V, 3>` is a write-only stage interface that GLSL
/// legalization replaces by per-element outputs, so it is neither a value nor ordinary storage.
/// A descriptor handle has a target-defined encoding that some backends, such as LLVM, materialize
/// only where the program itself reads it, so a copy kept alive for the debugger can be
/// unrepresentable. An atomic or a type marked non-copyable has storage but no value that a load
/// can copy; for example, WGSL cannot construct a struct that contains an `atomic<u32>`.
struct DebugDescriptionClassifier
{
    Dictionary<IRInst*, DebugDescription> m_descriptions;

    static DebugDescription combine(DebugDescription a, DebugDescription b)
    {
        return a > b ? a : b;
    }

    DebugDescription classify(IRType* type)
    {
        if (!type)
            return DebugDescription::Value;
        if (auto known = m_descriptions.tryGetValue(type))
            return *known;
        // A recursive reference to a type that is being classified adds nothing new.
        m_descriptions[type] = DebugDescription::Value;
        auto description = classifyUncached(type);
        m_descriptions[type] = description;
        return description;
    }

    DebugDescription classifyUncached(IRType* type)
    {
        if (as<IRMeshOutputType>(type) || as<IRDescriptorHandleType>(type))
            return DebugDescription::None;
        if (as<IRAtomicType>(type))
            return DebugDescription::StorageOnly;
        if (auto attributedType = as<IRAttributedType>(type))
            return classify(attributedType->getBaseType());
        if (auto arrayType = as<IRArrayTypeBase>(type))
            return classify(arrayType->getElementType());
        if (as<IRTupleType>(type) || as<IRTypePack>(type))
        {
            auto description = DebugDescription::Value;
            for (UInt i = 0; i < type->getOperandCount(); ++i)
                description = combine(description, classify((IRType*)type->getOperand(i)));
            return description;
        }

        // A specialized generic struct is classified by the field types of its generic body, in
        // which a field such as `Atomic<T>` already has its final kind.
        auto structType = as<IRStructType>(getResolvedInstForDecorations(type));
        if (!structType)
            return DebugDescription::Value;
        auto description = structType->findDecoration<IRNonCopyableTypeDecoration>()
                               ? DebugDescription::StorageOnly
                               : DebugDescription::Value;
        for (auto field : structType->getFields())
            description = combine(description, classify(field->getFieldType()));
        return description;
    }
};
} // namespace

void expandDebugValuePackBindings(IRInst* packValue, ArrayView<IRInst*> elements)
{
    // Consider `__ref expand each T values` specialized with T = (uint, float). Parameter
    // expansion produces one reference parameter per element, and each element's fragment of
    // the variable is described like a scalar reference parameter (see insertDebugValueStore):
    // the fragment is declared at the storage that its parameter refers to, and, when that
    // storage holds a value on entry, the value is recorded as well. The variable describes
    // values, so its type becomes the pack of the elements' value types, `(uint, float)`.
    // A by-value element binds its parameter's value directly.
    List<IRDebugValue*> bindings;
    for (auto use = packValue->firstUse; use; use = use->nextUse)
        if (auto binding = as<IRDebugValue>(use->getUser()))
            if (binding->getValue() == packValue)
                bindings.add(binding);

    IRBuilder builder(packValue);
    DebugDescriptionClassifier classifier;
    for (auto binding : bindings)
    {
        auto debugVar = as<IRDebugVar>(binding->getDebugVar());
        SLANG_RELEASE_ASSERT(debugVar && "a pack parameter binds its whole debug variable");

        List<IRType*> valueTypes;
        for (auto element : elements)
        {
            bool isReference = false;
            valueTypes.add(getParameterValueType(element->getFullType(), isReference));
        }
        builder.setInsertBefore(debugVar);
        debugVar->setFullType(
            builder.getPtrType(builder.getTypePack(valueTypes.getCount(), valueTypes.getBuffer())));

        builder.setInsertBefore(binding);
        for (Index i = 0; i < elements.getCount(); ++i)
        {
            auto element = elements[i];
            auto elementType = element->getFullType();
            bool isReference = false;
            auto valueType = getParameterValueType(elementType, isReference);
            auto fragment = builder.emitElementAddress(
                builder.getPtrType(valueType),
                debugVar,
                builder.getIntValue(builder.getIntType(), i));
            if (!isReference)
            {
                copyNameHintAndDebugDecorations(builder.emitDebugValue(fragment, element), binding);
                continue;
            }
            copyNameHintAndDebugDecorations(builder.emitDebugDeclare(fragment, element), binding);
            if (hasValueOnEntry(elementType) &&
                classifier.classify(valueType) == DebugDescription::Value)
            {
                auto update = builder.emitDebugValue(fragment, builder.emitLoad(element));
                copyNameHintAndDebugDecorations(update, binding);
            }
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
/// Every type that `DebugDescriptionClassifier` admits participates; specialization and target
/// lowering preserve their representation.
static void insertDebugValueStore(DebugDescriptionClassifier& classifier, IRFunc* func)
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
        bool isRefParam = false;
        auto paramType = getParameterValueType(param->getDataType(), isRefParam);
        auto description = classifier.classify(paramType);
        if (description == DebugDescription::None)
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
        // initial value, because the storage it refers to is uninitialized on entry, and a
        // reference to a type without a copyable value is described by its declaration alone.
        IRInst* paramVal = nullptr;
        if (!isRefParam)
        {
            paramVal = param;
        }
        else if (hasValueOnEntry(param->getDataType()) && description == DebugDescription::Value)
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
                    if (classifier.classify(varType) == DebugDescription::None)
                        continue;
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
                    auto argPtrType = as<IRPtrTypeBase>(arg->getDataType());
                    if (!argPtrType ||
                        classifier.classify(argPtrType->getValueType()) != DebugDescription::Value)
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
    DebugDescriptionClassifier classifier;
    for (auto globalInst : module->getGlobalInsts())
    {
        if (auto genericInst = as<IRGeneric>(globalInst))
        {
            if (auto func = as<IRFunc>(findGenericReturnVal(genericInst)))
            {
                insertDebugValueStore(classifier, func);
            }
        }
        else if (auto func = as<IRFunc>(globalInst))
        {
            insertDebugValueStore(classifier, func);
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

/// Collects the `DebugDeclare`s of the debug variable at `debugVarAddr`, which is a `DebugVar` or
/// an access chain into one, and of every fragment below it.
static void collectDebugDeclaresOfDebugVar(IRInst* debugVarAddr, List<IRDebugDeclare*>& declares)
{
    for (auto use = debugVarAddr->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        if (auto debugDeclare = as<IRDebugDeclare>(user))
        {
            if (debugDeclare->getDebugVar() == debugVarAddr)
                declares.add(debugDeclare);
        }
        else if (
            (as<IRFieldAddress>(user) || as<IRGetElementPtr>(user)) &&
            user->getOperand(0) == debugVarAddr)
        {
            collectDebugDeclaresOfDebugVar(user, declares);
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
        collectDebugDeclaresOfDebugVar(debugVar, declares);
        if (declares.getCount() == 0)
            continue;
        bool expressible = true;
        for (auto debugDeclare : declares)
            expressible = expressible && isDeclarationExpressible(debugDeclare);
        if (expressible)
        {
            // A declaration describes the part of the variable that it names, so only the values
            // recorded for that part become redundant.
            for (auto debugDeclare : declares)
                removeDebugValuesOfDebugVar(debugDeclare->getDebugVar());
        }
        else
        {
            for (auto debugDeclare : declares)
                debugDeclare->removeAndDeallocate();
        }
    }
}

} // namespace Slang
