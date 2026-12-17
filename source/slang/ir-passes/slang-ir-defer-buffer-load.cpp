#include "slang-ir-defer-buffer-load.h"

#include "slang-ir-dominators.h"
#include "slang-ir-redundancy-removal.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{

// Generally, we want to specialize arguments that are large in size, or arguments that
// are arrays or composite type that contains arrays.
// This is because:
// 1. Struct types without arrays will eventually be SROA's into registers and then effectively
//    DCE'd, so they usually won't cause performance issues. In fact, front loading structs
//    and reusing the loaded value instead of repetitively loading from constant memory is
//    usually beneficial to performance. However large struct values can be SROA'd into a large
//    number of registers, causing slow downstream compilation. Therefore we should avoid/defer
//    loading them into registers if we can.
// 2. Arrays usually cannot be SROA'd into individual registers, which usually leads to
//    large register consumption if they ever get loaded, so we want to defer loading array
//    typed values as much as possible.

// If the argument data is bigger than this threshold, it is considered a large object
// and we will try to specialize it even if it doesn't contain arrays.
static const int kBufferLoadElementSizeSpecializationThreshold = 128;

// If the argument data is smaller than this threshold, it is considered a tiny object
// and we will not consider specializing it, even if it contains arrays.
static const int kBufferLoadElementSizeSpecializationMinThreshold = 16;

static bool isCompositeTypeContainingArrays(IRType* type)
{
    if (auto structType = as<IRStructType>(type))
    {
        for (auto field : structType->getFields())
        {
            if (const auto arrayType = as<IRArrayTypeBase>(field->getFieldType()); arrayType)
            {
                return true;
            }
            if (auto subStructType = as<IRStructType>(field->getFieldType()))
            {
                if (isCompositeTypeContainingArrays(subStructType))
                    return true;
            }
        }
    }
    else if (as<IRArrayTypeBase>(type))
    {
        return true;
    }
    return false;
}

bool isTypePreferrableToDeferLoad(CodeGenContext* codeGenContext, IRType* type)
{
    // If parameter is a pointer/reference, we should consider specialize it.
    if (as<IROutParamTypeBase>(type) || as<IRRefParamType>(type) || as<IRBorrowInParamType>(type))
        return true;

    // We only want to defer loading values that are "large enough" that
    // we expect them to be expensive to pass by value.
    //
    IRSizeAndAlignment sizeAlignment = {};
    if (SLANG_FAILED(
            getNaturalSizeAndAlignment(codeGenContext->getTargetReq(), type, &sizeAlignment)))
    {
        // If type contains fields that we don't know how to compute natural size
        // for, default to specialize if it contains arrays.
        return isCompositeTypeContainingArrays(type);
    }

    // If the argument is very small, don't bother specializing.
    if (sizeAlignment.size <= kBufferLoadElementSizeSpecializationMinThreshold)
        return false;

    // If the argument is somewhat small, don't specialize, unless it contains
    // arrays.
    if (sizeAlignment.size <= kBufferLoadElementSizeSpecializationThreshold)
    {
        // We generally do not specialize for small values, except it contains
        // arrays that usually present a challenge for the SROA pass to eliminate
        // unnecessary loads.
        if (!isCompositeTypeContainingArrays(type))
            return false;
    }
    return true;
}

// Returns true if memory loaded by `loadInst` is not modified before `userInst` after it is
// loaded.
// This method currently implements a conservative approach that observes all
// instructions between 'loadInst' and 'userInst', searching from all blocks
// between them. It checks for instructions that could potentially write to
// addresses that could potentially alias with the address used in 'loadInst'.
bool isMemoryLocationUnmodifiedBetweenLoadAndUser(
    TargetRequest* target,
    IRInst* loadInst,
    IRInst* userInst)
{
    auto func = getParentFunc(loadInst);
    if (!func)
        return false;

    auto dom = loadInst->getModule()->findOrCreateDominatorTree(func);

    IRBlock* rootBlock = as<IRBlock>(loadInst->getParent());
    IRBlock* userBlock = as<IRBlock>(userInst->getParent());

    // Collect all blocks that are dominated by rootBlock and are
    // ancestors/transitive predecessors of userBlock.
    HashSet<IRBlock*> searchBlocks;
    List<IRBlock*> blockWorkList;
    blockWorkList.add(userBlock);
    bool userIsOwnPredecessor = false;

    while (blockWorkList.getCount() > 0)
    {
        IRBlock* block = blockWorkList.getLast();
        blockWorkList.removeLast();

        // If the userBlock is re-encountered, that means that it's its own
        // predecessor and there's a loop. In that case, we'll need to consider
        // the whole userBlock instead of just the instructions up to userInst.
        if (block == userBlock && searchBlocks.getCount() > 0)
            userIsOwnPredecessor = true;

        // There's a bit of nuance here. Because 'userInst' must be a direct user
        // of 'loadInst', 'loadInst' must dominate 'userInst'. It therefore
        // follows that all blocks that can run between 'loadInst' and
        // 'userInst' must also be dominated by 'loadInst'.
        if (!dom->dominates(rootBlock, block) || searchBlocks.contains(block))
            continue;

        searchBlocks.add(block);

        // We do not care about the predecessors of the root block; they cannot
        // possibly modify the value of the load, because they occur before the
        // load. These can still be dominated by the rootBlock if we're in a
        // loop (potentially referencing previous iteration's load), which is
        // why we need to explicitly skip them here.
        if (block == rootBlock)
            continue;

        for (IRBlock* predecessor : block->getPredecessors())
            blockWorkList.add(predecessor);
    }

    for (IRBlock* block : searchBlocks)
    {
        // If we're in the rootBlock, we don't care about instructions prior
        // to the load instruction.
        IRInst* startInst = block == rootBlock ? loadInst->getNextInst() : block->getFirstInst();
        for (IRInst* inst = startInst; inst; inst = inst->getNextInst())
        {
            // We found userInst, later instructions don't matter unless there's
            // a loop.
            if (inst == userInst && !userIsOwnPredecessor)
                break;

            // No side effects, so can't write to memory.
            if (!inst->mightHaveSideEffects())
                continue;

            // A debug instruction reports a side effect so that dead-code elimination keeps it,
            // but it describes the program and writes no memory that the program reads.
            if (isDebugInfoInst(inst))
                continue;

            // If we see any inst that has a side effect, check if it is a simple
            // case that we can rule out the possibility of modifying the memory
            // location.
            switch (inst->getOp())
            {
            case kIROp_Store:
                {
                    auto storedDest = inst->getOperand(0);
                    if (canAddressesPotentiallyAlias(
                            target,
                            func,
                            loadInst->getOperand(0),
                            storedDest))
                        return false;
                    continue;
                }
            case kIROp_UnconditionalBranch:
            case kIROp_ConditionalBranch:
            case kIROp_Switch:
            case kIROp_TargetSwitch:
            case kIROp_Return:
            case kIROp_Yield:
            case kIROp_Throw:
            case kIROp_Defer:
            case kIROp_Unreachable:
            case kIROp_MissingReturn:
            case kIROp_IfElse:
            case kIROp_Loop:
                // These instructions don't have memory side effects, but do
                // still count as having other side effects (control flow).
                break;
            default:
                // For any other case, conservatively assume the memory location may be modified.
                return false;
            }
        }
    }

    // Found no instructions that could possibly modify the memory location.
    return true;
}

struct DeferBufferLoadContext
{
    CodeGenContext* codeGenContext;

    // Shared across every function in the module and never cleared for this pass's lifetime (see
    // `IRDeadCodeEliminationOptions::calleeSideEffectCache` in slang-ir-dce.h for the authoritative
    // staleness contract this depends on). Safe because
    // this pass never mutates callee purity -- it only rewrites load shape and moves per-load
    // decorations, never touching a callee's `IRAnnotation`s or purity decorations. Also safe on
    // key lifetime: entries are keyed by the callee `IRInst*` itself, this pass never frees a
    // call's callee (only rewritten loads/`GetElement`/`FieldExtract` insts are freed), and IR
    // insts are bump-arena allocated, so a cached pointer can never be re-observed as a different,
    // later-allocated inst. `deferBufferLoad` below re-derives every cached entry from scratch and
    // asserts agreement in debug builds, so a future violation of the purity half of this is
    // caught rather than silently miscompiling.
    Dictionary<IRInst*, bool> calleeSideEffectCache;

    void deferBufferLoadInst(IRBuilder& builder, List<IRInst*>& workList, IRInst* loadInst)
    {
        bool failDueToAttributeFound = false;
        for (auto attr : loadInst->getAllAttrs())
        {
            if (as<IRAlignedAttr>(attr) || as<IRMemoryScopeAttr>(attr))
            {
                failDueToAttributeFound = true;
                break;
            }
        }

        // Don't defer the load anymore if the type is simple.
        if (failDueToAttributeFound ||
            !isTypePreferrableToDeferLoad(codeGenContext, loadInst->getDataType()))
        {
            return;
        }

        auto rootAddr = getRootAddr(loadInst->getOperand(0));
        bool isImmutableBufferLoad = isPointerToImmutableLocation(rootAddr);

        // Don't defer the load if there are uses that are not getElement or fieldExtract.
        // Because in this case we need to use the entire loaded value, and further deferring
        // the load down any access chain will introduce redundant loads.
        for (auto use = loadInst->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            switch (user->getOp())
            {
            case kIROp_GetElement:
            case kIROp_FieldExtract:
                // Can we defer the load to load only the requested element right before
                // the element extract inst?
                // If the buffer is immutable, we can always do that.
                // If it is not, we need to make sure there is no other instructions that can modify
                // the buffer between the load and the use.
                //
                if (isImmutableBufferLoad)
                    continue;
                if (isMemoryLocationUnmodifiedBetweenLoadAndUser(
                        codeGenContext->getTargetReq(),
                        loadInst,
                        user))
                    continue;
                return;
            default:
                // If we see any other use the laod instruction, we assume the entire loaded value
                // is needed, and we can't defer the load anymore.
                return;
            }
        }

        // If we reach here, it means all uses are getElement or fieldExtract, and
        // it is safe to defer the load down the access chain.

        if (loadInst->getOp() == kIROp_StructuredBufferLoad)
        {
            // Convert the structuredBufferLoad to a regular load to reuse
            // the same logic for deferring regular loads.
            builder.setInsertBefore(loadInst);
            auto bufferPtr = builder.emitRWStructuredBufferGetElementPtr(
                loadInst->getOperand(0),
                loadInst->getOperand(1));
            auto sbLoad = builder.emitLoad(bufferPtr);
            loadInst->transferDecorationsTo(sbLoad);
            loadInst->replaceUsesWith(sbLoad);
            loadInst->removeAndDeallocate();
            loadInst = sbLoad;
        }

        // Otherwise, look for all uses and try to defer the load before actual use of the value.
        ShortList<IRInst*> pendingWorkList;
        bool needMaterialize = false;
        traverseUses(
            loadInst,
            [&](IRUse* use)
            {
                auto user = use->getUser();

                switch (user->getOp())
                {
                case kIROp_GetElement:
                case kIROp_FieldExtract:
                    {
                        // If we see a getElement or fieldExtract, we defer the load by
                        // replacing the getElement/fieldExtract with a load of the
                        // elementAddr/fieldAddr.
                        builder.setInsertBefore(user);
                        auto basePtr = loadInst->getOperand(0);
                        IRInst* gepArg = user->getOperand(1);
                        auto elementPtr = builder.emitElementAddress(
                            basePtr,
                            makeArrayViewSingle<IRInst*>(gepArg));
                        auto newLoad = builder.emitLoad(elementPtr);
                        user->transferDecorationsTo(newLoad);
                        user->replaceUsesWith(newLoad);
                        user->removeAndDeallocate();

                        // Now add the new load to work list to try to defer it further.
                        pendingWorkList.add(newLoad);
                    }
                    break;
                default:
                    needMaterialize = true;
                    return;
                }
            });

        // Append to worklist in reverse order so we process the uses in natural appearance
        // order.
        for (Index i = pendingWorkList.getCount() - 1; i >= 0; i--)
            workList.add(pendingWorkList[i]);
    }

    void deferBufferLoadInFunc(IRFunc* func)
    {
        removeRedundancyInFunc(func, false, &calleeSideEffectCache);

        List<IRInst*> workList;

        // Discover all load instructions and add to work list.

        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                switch (inst->getOp())
                {
                case kIROp_Load:
                case kIROp_StructuredBufferLoad:
                    // Note: We don't handle `kIROp_StructuredBufferLoadStatus` here because
                    // it also writes to the status code out parameter, which we can't defer.
                    workList.add(inst);
                    break;
                }
            }
        }

        // Iteratively process the work list until it is empty.
        IRBuilder builder(func);
        for (Index i = 0; i < workList.getCount(); i++)
        {
            auto inst = workList[i];
            deferBufferLoadInst(builder, workList, inst);
        }
    }

    void deferBufferLoad(IRGlobalValueWithCode* inst)
    {
        if (auto func = as<IRFunc>(inst))
        {
            deferBufferLoadInFunc(func);
        }
        else if (auto generic = as<IRGeneric>(inst))
        {
            auto inner = findGenericReturnVal(generic);
            if (auto innerFunc = as<IRFunc>(inner))
                deferBufferLoadInFunc(innerFunc);
        }
    }
};

void deferBufferLoad(IRModule* module, CodeGenContext* codeGenContext)
{
    DeferBufferLoadContext context;
    context.codeGenContext = codeGenContext;
    for (auto childInst : module->getGlobalInsts())
    {
        if (auto code = as<IRGlobalValueWithCode>(childInst))
        {
            context.deferBufferLoad(code);
        }
    }

#ifdef _DEBUG
    // Pin the invariant `calleeSideEffectCache`'s doc comment claims but does not enforce: this
    // pass never changes a cached callee's purity. Re-derive each cached entry from scratch
    // (bypassing the cache) and assert it still agrees -- a future edit to this pass that starts
    // creating/removing `IRAnnotation`s or purity decorations would flip a cached entry stale and
    // trip this, instead of silently letting `canInstHaveSideEffectAtAddress` forward a load/store
    // across a now-impure call. Debug-only: re-deriving is exactly the linear-scan cost the cache
    // exists to avoid, so this cannot run in release builds without reintroducing the complexity
    // this PR fixes.
    for (const auto& [callee, cachedSideEffect] : context.calleeSideEffectCache)
    {
        SLANG_ASSERT(doesCalleeHaveSideEffect(callee) == cachedSideEffect);
    }
#endif
}

} // namespace Slang
