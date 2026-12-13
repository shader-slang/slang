// slang-ir-lower-defer.cpp

// This pass replaces every `IRDefer` by copies of the deferred code.
//
// A `defer` statement is a `defer(body, merge, scopeEnd)` terminator: `body` is the first block
// of the deferred code, `merge` is the block where the code behind the statement continues, and
// `scopeEnd` is the end block of the enclosing scope. The deferred code has to run whenever
// control leaves the region of the `defer`: the blocks that run while it is pending, which are
// `merge` and the blocks that `merge` dominates, without the blocks behind `scopeEnd`. The pass
// copies the body in front of every exit of the region (an `Abort`, a `return`, `discard` or
// `throw`, or a branch to a block outside the region), replaces the `defer` by a branch to
// `merge`, and removes the body.
//
// The pass lowers the `defer`s of a function in postorder of their blocks. A `defer` is then
// lowered after the `defer`s behind it, whose copies end up in front of its own and run first,
// and after the `defer`s inside its body. A function can have thousands of `defer`s, because
// every local variable that may hold a class reference is one, so the pass reuses its control
// flow analysis from one `defer` to the next (see `DeferLoweringContext`).

#include "slang-ir-lower-defer.h"

#include "slang-ir-dominators.h"
#include "slang-ir-inst-pass-base.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{

struct DeferLoweringContext : InstPassBase
{
    DiagnosticSink* diagnosticSink;

    /// What we know about a scope that `defer`s of the function belong to, which the end block
    /// of the scope identifies.
    struct DeferScope : RefObject
    {
        /// The end block of the scope and the blocks that `findSuccessorBlocks` reaches from it.
        HashSet<IRBlock*> blocksAfterScope;

        /// The merge block of the `defer` of the scope that was lowered last, or null when the
        /// exits of that `defer` cannot be reused.
        IRBlock* lastMergeBlock = nullptr;

        /// The blocks that the body of the `defer` with `lastMergeBlock` was copied into.
        List<IRBlock*> lastExitBlocks;
    };

    // We compute the dominator tree and the postorder of a function once, and keep them while we
    // lower its `defer`s, because lowering a `defer` whose body is a single block removes that
    // block and nothing else: the body is copied into existing blocks, and the block of the
    // `defer` branches to the merge block that the body branched to. The blocks that remain
    // dominate each other and follow each other in postorder as before. We compute both again
    // only after a block was split to hold a body of several blocks, or after an unreachable
    // merge block became reachable.

    /// The dominator tree of the function, or null when it has to be computed again.
    RefPtr<IRDominatorTree> dom;

    /// The position of each block in the postorder that `dom` was computed for.
    Dictionary<IRBlock*, Index> postorderIndices;

    /// The blocks that were removed since `dom` was computed, which `dom` still lists.
    HashSet<IRBlock*> removedBlocks;

    /// The scopes of the `defer`s that are not lowered yet, by their end block.
    Dictionary<IRBlock*, RefPtr<DeferScope>> scopes;

    /// The number of `defer`s that are not lowered yet, by the scope block they name.
    Dictionary<IRBlock*, Index> pendingDeferCounts;

    /// The blocks that contain an `Abort`.
    HashSet<IRBlock*> blocksWithAbort;

    /// Whether a block that had no `Abort` received one while the current `defer` was inlined.
    bool didAddAbortToBlock = false;

    DeferLoweringContext(IRModule* inModule)
        : InstPassBase(inModule)
    {
    }

    void inlineSingleBlockDefer(IRInst* beforeInst, IRBlock* deferBlock, IRBuilder* builder)
    {
        builder->setInsertBefore(beforeInst);
        IRCloneEnv env;
        for (IRInst* inst : deferBlock->getChildren())
        {
            // Copy everything except the terminator; the terminator should only
            // be a jump to mergeBlock, which isn't needed after inlining.
            if (!as<IRTerminatorInst>(inst))
                cloneInst(&env, builder, inst);
        }

        // The copy of an `Abort` makes the block that receives it one that contains an `Abort`.
        if (blocksWithAbort.contains(deferBlock) &&
            blocksWithAbort.add(as<IRBlock>(beforeInst->getParent())))
        {
            didAddAbortToBlock = true;
        }
    }

    // Inline the blocks for a `defer` before `beforeInst`, preserving the remaining
    // instructions in `targetBlock` after the inlined cleanup. If the cleanup has
    // multiple blocks, this splices cloned defer blocks after `targetBlock`, branches
    // from `targetBlock` to the first clone, moves `beforeInst` and following
    // instructions to the cloned block that originally branched to `mergeBlock`, and
    // returns that new last block so callers can keep mapping the old scope exit.
    IRBlock* inlineDefer(
        IRInst* beforeInst,
        IRBlock* targetBlock,
        const List<IRBlock*>& deferBlocks,
        IRBlock* mergeBlock,
        IRBuilder* builder)
    {
        // The single-block inlining case is simple, we can just dump the
        // instructions at the target position, in the existing block.
        if (deferBlocks.getCount() == 1)
        {
            inlineSingleBlockDefer(beforeInst, deferBlocks.getFirst(), builder);
            return targetBlock;
        }

        // Otherwise, we'll have to splice the blocks in.
        IRCloneEnv env;
        builder->setInsertAfter(targetBlock);
        auto lastBlock = targetBlock;

        // Clone blocks first
        for (auto block : deferBlocks)
        {
            auto clonedBlock = builder->createBlock();
            builder->addInst(clonedBlock);
            env.mapOldValToNew[block] = clonedBlock;
            if (blocksWithAbort.contains(block))
                blocksWithAbort.add(clonedBlock);
        }

        // Then, clone instructions, but mapping old blocks to new blocks.
        for (auto block : deferBlocks)
        {
            auto clonedBlock = as<IRBlock>(env.mapOldValToNew.getValue(block));
            builder->setInsertInto(clonedBlock);
            for (auto inst : block->getChildren())
            {
                auto endBranch = as<IRUnconditionalBranch>(inst);
                if (endBranch && endBranch->getTargetBlock() == mergeBlock)
                {
                    lastBlock = clonedBlock;
                }
                else
                    cloneInst(&env, builder, inst);
            }
        }

        // Move old instructions to the last block's end. The last defer block
        // shouldn't have a terminator at this point yet.
        while (beforeInst)
        {
            auto nextInst = beforeInst->getNextInst();
            beforeInst->insertAtEnd(lastBlock);
            beforeInst = nextInst;
        }

        // `beforeInst` is the exit of `targetBlock`, which is the first `Abort` of a block that
        // contains one, so the instructions that stay in `targetBlock` contain no `Abort`.
        if (blocksWithAbort.contains(targetBlock))
        {
            blocksWithAbort.remove(targetBlock);
            blocksWithAbort.add(lastBlock);
        }

        // Make target block jump to the cloned blocks.
        builder->setInsertInto(targetBlock);
        auto mainBlock = as<IRBlock>(env.mapOldValToNew.getValue(deferBlocks[0]));
        builder->emitBranch(mainBlock);

        return lastBlock;
    }

    /// Compute the dominator tree and the postorder of `func`, and drop what was derived from
    /// the previous ones.
    void analyzeControlFlow(IRGlobalValueWithCode* func)
    {
        dom = computeDominatorTree(func);

        postorderIndices.clear();
        Index postorderIndex = 0;
        for (IRBlock* block : getPostorder(func))
            postorderIndices.add(block, postorderIndex++);

        removedBlocks.clear();
        scopes.clear();
    }

    /// Return `block` and the blocks that control reaches from it without entering a block that
    /// comes after `block` in postorder, so that the back edge of a loop around `block` does not
    /// lead the search into the code in front of `block`.
    HashSet<IRBlock*> findSuccessorBlocks(IRBlock* block)
    {
        HashSet<IRBlock*> successorBlocksSet;
        List<IRBlock*> successorWorkList;
        successorWorkList.add(block);

        Index limitIndex = -1;
        postorderIndices.tryGetValue(block, limitIndex);
        while (successorWorkList.getCount() > 0)
        {
            IRBlock* predecessor = successorWorkList.getLast();
            successorWorkList.removeLast();
            if (successorBlocksSet.contains(predecessor))
                continue;

            Index predecessorIndex = -1;
            postorderIndices.tryGetValue(predecessor, predecessorIndex);
            // Does not succeed if it is after the given block in postorder.
            if (predecessorIndex > limitIndex)
                continue;

            successorBlocksSet.add(predecessor);
            for (IRBlock* successor : predecessor->getSuccessors())
                successorWorkList.add(successor);
        }
        return successorBlocksSet;
    }

    /// Return the scope that ends at `scopeEndBlock`.
    DeferScope* getDeferScope(IRBlock* scopeEndBlock)
    {
        RefPtr<DeferScope> scope;
        if (!scopes.tryGetValue(scopeEndBlock, scope))
        {
            scope = new DeferScope();
            scope->blocksAfterScope = findSuccessorBlocks(scopeEndBlock);
            scopes.add(scopeEndBlock, scope);
        }
        return scope;
    }

    /// Return the blocks of the body of a `defer`: all blocks that `firstDeferBlock` dominates
    /// and `mergeBlock` does not.
    List<IRBlock*> getDeferBlocks(IRBlock* firstDeferBlock, IRBlock* mergeBlock)
    {
        List<IRBlock*> deferBlocks;
        deferBlocks.add(firstDeferBlock);

        // A block that only branches to `mergeBlock` dominates nothing that `mergeBlock` does not
        // dominate. Most `defer`s have such a body, and `firstDeferBlock` dominates all the code
        // behind the `defer`, so we do not walk the blocks it dominates for them.
        auto terminator = firstDeferBlock->getTerminator();
        if (terminator->getOp() == kIROp_UnconditionalBranch &&
            terminator->getOperand(0) == mergeBlock)
        {
            return deferBlocks;
        }

        for (IRBlock* block : dom->getProperlyDominatedBlocks(firstDeferBlock))
        {
            if (removedBlocks.contains(block))
                continue;
            if (!dom->properlyDominates(mergeBlock, block) && block != mergeBlock)
                deferBlocks.add(block);
        }
        return deferBlocks;
    }

    /// Return whether `block` is in the region of the `defer` with `mergeBlock`: the blocks that
    /// run while the `defer` is pending, which are `mergeBlock` and the blocks that it dominates
    /// and that are not behind the end of `scope`.
    bool isInDeferRegion(IRBlock* block, IRBlock* mergeBlock, DeferScope* scope)
    {
        if (block == mergeBlock)
            return true;

        // `properlyDominates` holds for every unreachable `block`, but no code runs in one.
        if (dom->isUnreachable(block))
            return false;
        return dom->properlyDominates(mergeBlock, block) &&
               !scope->blocksAfterScope.contains(block);
    }

    /// Return the instruction of `block` at which control leaves the region of the `defer` with
    /// `mergeBlock`, or null if `block` does not leave the region.
    IRInst* findExitOfDeferRegion(IRBlock* block, IRBlock* mergeBlock, DeferScope* scope)
    {
        // `Abort` is represented as a normal intrinsic until target-specific
        // legalization, but it exits shader execution. Inline deferred work
        // before the abort itself so SPIR-V legalization does not strip it
        // together with the unreachable instructions after the abort.
        if (blocksWithAbort.contains(block))
        {
            for (IRInst* inst : block->getChildren())
            {
                if (inst->getOp() == kIROp_Abort)
                    return inst;
            }
        }

        auto terminator = block->getTerminator();
        SLANG_ASSERT(terminator);
        switch (terminator->getOp())
        {
        case kIROp_Return:
        case kIROp_Discard:
        case kIROp_Throw:
            return terminator;
        case kIROp_UnconditionalBranch:
            {
                auto targetBlock = as<IRBlock>(terminator->getOperand(0));
                if (!isInDeferRegion(targetBlock, mergeBlock, scope))
                    return terminator;
            }
            break;
        case kIROp_ConditionalBranch:
            {
                auto trueBlock = as<IRBlock>(terminator->getOperand(1));
                auto falseBlock = as<IRBlock>(terminator->getOperand(2));
                if (!isInDeferRegion(trueBlock, mergeBlock, scope) ||
                    !isInDeferRegion(falseBlock, mergeBlock, scope))
                {
                    return terminator;
                }
            }
            break;
        default:
            break;
        }
        return nullptr;
    }

    /// Return whether the region of the `defer` with `mergeBlock` contains the region of the
    /// `defer` of `scope` that was lowered last.
    bool doesDeferRegionContainLastRegion(IRBlock* mergeBlock, DeferScope* scope)
    {
        auto lastMergeBlock = scope->lastMergeBlock;
        if (!lastMergeBlock)
            return false;

        // The `defer`s of a scope inside the body of a `defer` are lowered before that body is
        // removed, so a scope that has a `defer` left does not refer to a removed block.
        SLANG_ASSERT(!removedBlocks.contains(lastMergeBlock));
        return isInDeferRegion(lastMergeBlock, mergeBlock, scope);
    }

    /// Return the exits of the region of the `defer` with `mergeBlock`, which is registered in
    /// `scope`: the instructions in front of which the body of the `defer` has to run.
    List<IRInst*> findExitsOfDeferRegion(IRBlock* mergeBlock, DeferScope* scope)
    {
        // Consider:
        //
        //     {
        //         defer { a(); }
        //         if (x) return;
        //         defer { b(); }
        //         if (y) return;
        //     }
        //
        // We lower `defer { b(); }` first. Its region is the code behind it, which control leaves
        // at the second `return` and at the end of the scope. The region of `defer { a(); }` is
        // larger and contains that region. A block of the smaller region that does not leave it
        // does not leave the larger region either, and a block that leaves the smaller region
        // leaves the larger one unless it branches to a block that only the larger one contains.
        // So we check the exits of the previous `defer` again, and look for more exits only in
        // the blocks that the previous region does not contain: here the blocks of
        // `if (x) return;`. We would otherwise visit the blocks behind each `defer` of a scope,
        // which makes the work for N `defer`s grow with N times the size of the scope.
        List<IRInst*> exits;
        IRBlock* lastMergeBlock = nullptr;
        if (doesDeferRegionContainLastRegion(mergeBlock, scope))
        {
            lastMergeBlock = scope->lastMergeBlock;
            for (IRBlock* block : scope->lastExitBlocks)
            {
                if (auto exit = findExitOfDeferRegion(block, mergeBlock, scope))
                    exits.add(exit);
            }
        }

        // The blocks that `mergeBlock` dominates are its descendants in the dominator tree.
        // The tree still lists the bodies of the `defer`s that were lowered since it was
        // computed, and the blocks that such a body dominated hang below it.
        List<IRBlock*> dominatedBlocks;
        dominatedBlocks.add(mergeBlock);
        while (dominatedBlocks.getCount() != 0)
        {
            IRBlock* block = dominatedBlocks.getLast();
            dominatedBlocks.removeLast();
            if (block == lastMergeBlock)
                continue;

            if (block == mergeBlock ||
                (!removedBlocks.contains(block) && !scope->blocksAfterScope.contains(block)))
            {
                if (auto exit = findExitOfDeferRegion(block, mergeBlock, scope))
                    exits.add(exit);
            }

            for (IRBlock* dominatedBlock : dom->getImmediatelyDominatedBlocks(block))
                dominatedBlocks.add(dominatedBlock);
        }
        return exits;
    }

    /// Lower every `defer` in `func`: copy its body in front of each exit of its region and
    /// replace the `defer` by a branch to its merge block. When `func` has a `defer`, the
    /// analyses that the module holds for `func` are invalidated.
    void processFunc(IRGlobalValueWithCode* func)
    {
        // Iterating over `defer` instructions in postorder (effectively
        // reverse, as successors occur before predecessors) allows us to
        // expand them in the correct order, including nested `defer`s.
        List<IRBlock*> postorderBlocks = getPostorder(func);
        List<IRDefer*> unhandledDefers;

        dom = nullptr;
        pendingDeferCounts.clear();
        blocksWithAbort.clear();
        for (IRBlock* block : postorderBlocks)
        {
            for (auto child = block->getLastChild(); child; child = child->getPrevInst())
            {
                if (auto defer = as<IRDefer>(child))
                {
                    unhandledDefers.add(defer);
                    pendingDeferCounts[defer->getScopeBlock()]++;
                }
                else if (child->getOp() == kIROp_Abort)
                {
                    blocksWithAbort.add(block);
                }
            }
        }
        if (unhandledDefers.getCount() == 0)
            return;

        IRBuilder builder(module);
        Dictionary<IRBlock*, IRBlock*> mapOldScopeToNew;
        for (IRDefer* defer : unhandledDefers)
        {
            IRBlock* firstDeferBlock = defer->getDeferBlock();
            IRBlock* mergeBlock = defer->getMergeBlock();
            IRBlock* scopeBlock = defer->getScopeBlock();
            IRBlock* scopeEndBlock = scopeBlock;
            mapOldScopeToNew.tryGetValue(scopeBlock, scopeEndBlock);
            IRBlock* parentBlock = as<IRBlock>(defer->getParent());

            if (!dom)
                analyzeControlFlow(func);

            // Enumerate defer block range. That is, all blocks dominated by
            // parentBlock and not dominated by mergeBlock.
            List<IRBlock*> deferBlocks = getDeferBlocks(firstDeferBlock, mergeBlock);

            // All jumps from blocks in scope to blocks out of scope are to be
            // preceded by a copy of the deferBlocks.
            DeferScope* scope = getDeferScope(scopeEndBlock);
            List<IRInst*> exits = findExitsOfDeferRegion(mergeBlock, scope);

            List<IRBlock*> exitBlocks;
            bool didSplitBlock = false;
            didAddAbortToBlock = false;
            for (IRInst* exit : exits)
            {
                auto block = as<IRBlock>(exit->getParent());
                exitBlocks.add(block);

                auto newEnd = inlineDefer(exit, block, deferBlocks, mergeBlock, &builder);
                if (newEnd != block)
                {
                    mapOldScopeToNew[block] = newEnd;
                    didSplitBlock = true;
                }
            }

            // When the body of the `defer` does not reach `mergeBlock`, the branch that replaces
            // the `defer` makes `mergeBlock` reachable.
            bool didChangeReachability =
                dom->isUnreachable(mergeBlock) != dom->isUnreachable(parentBlock);

            // Replace defer with unconditional branch to mergeBlock. Defer
            // blocks should now be orphaned, and we can remove them too.
            defer->removeAndDeallocate();
            builder.setInsertInto(parentBlock);
            builder.emitBranch(mergeBlock);

            for (IRBlock* deferBlock : deferBlocks)
            {
                deferBlock->removeAndDeallocate();
                removedBlocks.add(deferBlock);
                blocksWithAbort.remove(deferBlock);
            }

            // A block that received an `Abort` leaves every region that contains it, also a
            // region that it did not leave when we recorded the exits of that region, so the
            // exits that the scopes recorded are not complete any more.
            if (didAddAbortToBlock)
            {
                for (auto& [_, otherScope] : scopes)
                    otherScope->lastMergeBlock = nullptr;
            }
            scope->lastMergeBlock = mergeBlock;
            scope->lastExitBlocks = _Move(exitBlocks);

            // The blocks behind the end of a scope can be most of the function, so we keep
            // them only while a `defer` of the scope is left.
            if (--pendingDeferCounts[scopeBlock] == 0)
                scopes.remove(scopeEndBlock);

            // Computing the analysis again for the next `defer` also drops the records of the
            // scopes, which name the blocks from before the split.
            if (didSplitBlock || didChangeReachability)
                dom = nullptr;
        }

        // Some blocks got removed and added, so mark analysis of the
        // function with defer as outdated.
        module->invalidateAnalysisForInst(func);
    }

    void processModule()
    {
        processInstsOfType<IRFunc>(kIROp_Func, [&](IRFunc* func) { processFunc(func); });
    }
};

void lowerDefer(IRModule* module, DiagnosticSink* sink)
{
    DeferLoweringContext context(module);
    context.diagnosticSink = sink;
    return context.processModule();
}

} // namespace Slang
