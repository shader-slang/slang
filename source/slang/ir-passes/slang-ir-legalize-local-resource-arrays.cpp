// slang-ir-legalize-local-resource-arrays.cpp

// Consider a local array filled with global textures:
//
//     Texture2D<float> t[2];
//     t[0] = texA;
//     t[1] = texB;
//     return t[0].Load(0) + t[1].Load(0);
//
// On a target such as SPIR-V, the samples are legal but the function cannot keep textures
// in mutable local storage. Lowering the assignment and read of t[0] produces this IR:
//
//     store(getElementPtr(t, 0), texA)
//     a = load(getElementPtr(t, 0))
//
// Give index 0 its own variable t0. The same instructions now store to and load from t0
// directly, so SSA construction can replace a with texA. Index 1 works the same way.

#include "slang-ir-legalize-local-resource-arrays.h"

#include "slang-ir-use-uninitialized-values.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-target.h"

namespace Slang
{

/// Groups the addresses and accesses that refer to one constant index of one array.
struct ResourceArrayElement
{
    HashSet<IRBlock*> writingBlocks;
    Dictionary<IRBlock*, IRInst*> firstAccessInBlock;
    List<IRGetElementPtr*> addresses;
};

/// Returns the position of a load or store among the loads and stores in its block.
static Index getAccessOrder(IRInst* access, Dictionary<IRInst*, Index>& order)
{
    if (auto existing = order.tryGetValue(access))
        return *existing;

    // Use lists do not follow instruction order, so number accesses by walking the block
    // on the first lookup. Splitting preserves their order, so later lookups can reuse it.
    Index i = 0;
    for (auto inst : cast<IRBlock>(access->getParent())->getChildren())
        if (as<IRLoad>(inst) || as<IRStore>(inst))
            order.add(inst, i++);
    return order.getValue(access);
}

/// Splits an eligible local resource array into one scalar variable per accessed index.
/// Returns true if the array was split.
static bool trySplitResourceArray(
    IRVar* var,
    bool useD3DStorageRules,
    Dictionary<IRInst*, Index>& order)
{
    auto array = as<IRArrayType>(var->getDataType()->getValueType());
    if (!array)
        return false;
    auto elementType = array->getElementType();
    if (useD3DStorageRules)
    {
        // The D3D predicate also accepts nested arrays. Splitting their outer dimension
        // would still leave an array where we need a scalar resource.
        if (as<IRArrayTypeBase>(elementType) ||
            !isResourceValueOrArrayTypeSupportedForPerInvocationReplacement(elementType))
            return false;
    }
    // Khronos and WebGPU restrict local storage for this set of opaque element types.
    else if (!isImageSamplerOrAccelerationStructureType(elementType))
        return false;

    // A known extent lets us prove that each index denotes an actual array element.
    Int64 elementCount;
    if (!tryGetConstantIntLit(array->getElementCount(), elementCount))
        return false;

    Dictionary<IRIntegerValue, ResourceArrayElement> elements;
    bool hasStore = false;
    for (auto use = var->firstUse; use; use = use->nextUse)
    {
        // A whole-array use, such as passing the array to a function, still needs the
        // original variable. Check every use before committing to the split.
        auto address = as<IRGetElementPtr>(use->getUser());
        if (!address || use != address->getOperands())
            return false;

        // A runtime index could select several variables. An out-of-range constant has no
        // corresponding variable at all. Neither can be replaced by one scalar address.
        Int64 index;
        if (!tryGetConstantIntLit(address->getOperand(1), index) || index < 0 ||
            index >= elementCount)
            return false;

        // Separate address instructions can name the same element, even in different blocks.
        // Keep them together so stores through one address initialize loads through the others.
        auto& element = elements[index];
        element.addresses.add(address);
        for (auto u = address->firstUse; u; u = u->nextUse)
        {
            auto access = u->getUser();
            auto block = as<IRBlock>(access->getParent());
            // The initialization check orders instructions within basic blocks. An address
            // used inside another instruction is outside that analysis.
            if (!block)
                return false;
            if (auto store = as<IRStore>(access))
            {
                // Storing through the address writes the element. Storing the address as
                // the value lets another pointer reach the element later.
                if (u != &store->ptr)
                    return false;
                element.writingBlocks.add(block);
                hasStore = true;
            }
            // A load reads the element directly. Other uses, such as a call taking its
            // address, could read or write it beyond the accesses collected here.
            else if (!as<IRLoad>(access))
                return false;

            // Only a load before the first store can observe the value entering this block.
            auto& first = element.firstAccessInBlock[block];
            if (!first || getAccessOrder(access, order) < getAccessOrder(first, order))
                first = access;
        }
    }
    // Without an element store there is no assignment to expose to SSA construction.
    if (!hasStore)
        return false;

    for (auto& entry : elements)
    {
        auto& element = entry.second;
        // A block that loads and then stores belongs to both sets. Its load can observe an
        // unwritten element even though its store initializes the element for successors.
        HashSet<IRBlock*> readsBeforeWrite;
        for (auto& access : element.firstAccessInBlock)
            if (as<IRLoad>(access.second))
                readsBeforeWrite.add(access.first);
        // Consider "if (cond) t[0] = texA;" followed by a read of t[0]. Start at the
        // declaration with the element unwritten. The path through the store stops there,
        // but the other path reaches the read, so keep the array for the storage diagnostic.
        // If both branches write, both paths stop before the read and splitting is safe.
        if (canReachReadBeforeWrite(
                cast<IRBlock>(var->getParent()),
                element.writingBlocks,
                readsBeforeWrite))
            return false;
    }

    IRBuilder builder(var);
    builder.setInsertBefore(var);
    for (auto& entry : elements)
    {
        // Create a scalar only for an index the program actually uses.
        auto elementVar = builder.emitVar(elementType);
        elementVar->sourceLoc = var->sourceLoc;
        copyNameHintAndDebugDecorations(elementVar, var);

        // Redirecting the addresses keeps the loads and stores at their original program points.
        for (auto address : entry.second.addresses)
        {
            address->replaceUsesWith(elementVar);
            address->removeAndDeallocate();
        }
    }
    var->removeAndDeallocate();
    return true;
}

bool legalizeLocalResourceArrays(IRModule* module, TargetRequest* target)
{
    // Apply D3D storage restrictions when compiling to bytecode. HLSL source output can
    // express the original array and leaves its lowering to the downstream compiler.
    bool useD3DStorageRules = isD3DTarget(target) && target->getTarget() != CodeGenTarget::HLSL;
    if (!useD3DStorageRules && !isKhronosTarget(target) && !isWGPUTarget(target))
        return false;
    bool changed = false;
    for (auto global : module->getGlobalInsts())
    {
        auto func = as<IRFunc>(global);
        // A generic function body is nested under its generic, possibly several levels deep.
        if (auto generic = as<IRGeneric>(global))
            func = as<IRFunc>(findInnerMostGenericReturnVal(generic));
        if (!func)
            continue;
        Dictionary<IRInst*, Index> order;
        for (auto block : func->getBlocks())
        {
            // Collect the original variables first. Splitting removes the current variable
            // and inserts its replacements into this same block.
            List<IRVar*> vars;
            for (auto inst : block->getChildren())
                // Decide per local variable. A global descriptor binding can have the same
                // array type and still need its array representation for descriptor lookup.
                if (auto var = as<IRVar>(inst))
                    vars.add(var);
            for (auto var : vars)
                changed |= trySplitResourceArray(var, useD3DStorageRules, order);
        }
    }
    return changed;
}

} // namespace Slang
