// slang-ir-lower-defer.cpp

// This pass replaces every `defer` statement by copies of the deferred code at the places where
// control leaves the scope of the statement.
//
// Consider this example:
//
//     for (int i = 0; i < n; i++)
//     {
//         defer a();
//         if (skip(i))
//             continue;
//         {
//             defer b();
//             if (done(i))
//                 break;
//             y();
//         }
//         z();
//     }
//
// `a()` has to run wherever control leaves the body of the loop behind `defer a()`: at
// `continue`, at `break`, and at the outer closing brace. `b()` has to run wherever control
// leaves the inner braces behind `defer b()`: at `break`, where it runs before `a()`, and at the
// inner closing brace.
//
// The problem is that the IR has no braces. The example arrives here as the blocks below, where
// a `defer` statement is the terminator `defer(body, merge, scopeEnd)` and `body` is the first
// block of the deferred code:
//
//     entry:      loop(head, afterLoop, increment)
//     head:       ifElse(i < n, loopBody, afterLoop, loopBody)
//     loopBody:   defer(aBody, afterA, outerEnd)                     // defer a();
//     aBody:      a(); branch(afterA)
//     afterA:     ifElse(skip(i), doContinue, afterIf1, afterIf1)
//     doContinue: branch(increment)                                  // continue;
//     afterIf1:   defer(bBody, afterB, innerEnd)                     // defer b();
//     bBody:      b(); branch(afterB)
//     afterB:     ifElse(done(i), doBreak, afterIf2, afterIf2)
//     doBreak:    branch(afterLoop)                                  // break;
//     afterIf2:   y(); branch(innerEnd)
//     innerEnd:   z(); branch(outerEnd)                              // the inner `}`
//     outerEnd:   branch(increment)                                  // the outer `}`
//     increment:  i++; branch(head)
//     afterLoop:  ...
//
// `continue`, `break`, the end of `y()` and the end of `z()` are four branches that look alike,
// and nothing on a branch says which scopes it leaves. The pass finds that out by giving every
// block a position.
//
// The position of a block is the list of the `defer`s that are pending when control reaches the
// block: the `defer` statements that control has passed and whose scope it has not left. We
// write a position from its outermost `defer` to its innermost one. The positions in the
// example are:
//
//     []        entry, head, loopBody, outerEnd, increment, afterLoop
//     [a]       afterA, doContinue, afterIf1, innerEnd
//     [a, b]    afterB, doBreak, afterIf2
//
// The first block of a function is at `[]`, and the pass finds the other positions from the
// operands of the terminators:
//
// - A referenced block is a block operand of a terminator. It is a block that the terminator
//   goes to, or a block where the statement of the terminator continues, such as the targets of
//   `break` and `continue` in `loop(head, afterLoop, increment)`. A referenced block is at the
//   position of the terminator: `afterLoop` and `increment` are at `[]` because `entry` is, and
//   `doContinue` is at `[a]` because `afterA` is. The body operand of a `defer` is not a
//   referenced block, because the body is not part of the code around the statement. It is the
//   code that the pass copies.
//
// - The merge block of a `defer` is the block where the code behind the statement continues.
//   It is the one referenced block that is not at the position of its terminator: it is at the
//   position of the `defer` with that `defer` added. `afterA` is at `[a]`, and `afterB` is at
//   `[a, b]`.
//
// - The scope end block of a `defer` is the block at the closing brace of the scope that the
//   statement is in. It is a referenced block like any other. The first `defer` of a scope is
//   at the position that the scope begins with, which is the position that control is at again
//   when it has left the scope: `outerEnd` is at `[]`, and `innerEnd` is at `[a]`.
//
// A block that is referenced from several positions is at the outermost of them, which is the
// one with the fewest `defer`s. `innerEnd` is referenced by `defer b()` from `[a]` and by the
// branch at the end of `y()` from `[a, b]`, so it is at `[a]`. The rule holds because only a
// `defer` statement adds a pending `defer`, and a branch can only leave scopes: every reference
// to a block comes from the position of the block, or from inside a scope that a branch to the
// block leaves.
//
// An exit is a branch to a block at another position. The `defer`s that are pending at the
// branch and not at its target are the ones whose scope the branch leaves, and the pass puts
// copies of their bodies in front of the branch, the innermost one first:
//
//     continue          doContinue -> increment    [a]    -> []     a()
//     break             doBreak    -> afterLoop    [a, b] -> []     b(), a()
//     the end of y()    afterIf2   -> innerEnd     [a, b] -> [a]    b()
//     the end of z()    innerEnd   -> outerEnd     [a]    -> []     a()
//
// A `return` or `throw` leaves every scope, so it gets the bodies of all the `defer`s of its
// position. Each `defer` terminator itself becomes a branch to its merge block.
//
// The positions are the states of a stack of pending `defer`s that has the innermost one on
// top, and the rules above are the operations of that stack:
//
// - A `defer` statement pushes its `defer`: the merge block has one more entry than the block
//   of the `defer`.
// - Taking the outermost position for a block pops the stack back to an outer state: at
//   `innerEnd` the stack is `[a]` again, although the branch at the end of `y()` comes from
//   `[a, b]`.
// - An exit pops the entries from the top of the stack down to the position of its target, and
//   the copies that it gets are the bodies of the entries that it pops, in that order.
// - A `return` or `throw` pops the whole stack.
//
// In the code, a position is the index of its innermost `defer` in `pendingDefers`, and each
// `PendingDefer` links to the next outer one. `lowerDefersFrom` finds the positions and then
// lets `copyDeferBodiesToExits` handle the exits. It does so for the body of a function and,
// in the same way, for the body of each `defer`, so that a body has no `defer`s of its own left
// when the pass copies it.
//
// Only control flow leaves a scope. An instruction that ends the execution of the program, such
// as `abort` or `discard`, is not an exit, and no deferred code runs in front of it.
//
// Every exit gets its own copy of the deferred code, which has two costs. A function grows by
// one copy of each pending body per exit. The copies also do not preserve control convergence:
// threads that leave a scope through different exits run the deferred code at their own exit,
// and not together behind the point where their paths meet again. Running one shared copy of the
// deferred code of a scope behind its exits would avoid both, and is left for later.

#include "slang-ir-lower-defer.h"

#include "slang-ir-inst-pass-base.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{

struct DeferLoweringContext : InstPassBase
{
    DiagnosticSink* diagnosticSink;

    /// The value that stands for no `defer` where an index into `pendingDefers` is expected.
    static constexpr Index kNoDefer = -1;

    /// The value of `pendingDeferOfBlock` for a block whose position the pass has not found yet.
    static constexpr Index kUnknownPosition = -2;

    /// A `defer` whose body runs at the exits of the code that the pass is lowering.
    struct PendingDefer
    {
        /// The blocks of the body: the entry block, and each other block behind the blocks
        /// that dominate it.
        List<IRBlock*> bodyBlocks;

        /// The block that the body branches to at its end.
        IRBlock* mergeBlock = nullptr;

        /// The `defer` that was pending when this one was registered, or `kNoDefer`. Its body
        /// runs behind the body of this one.
        Index outer = kNoDefer;

        /// The number of `defer`s that are pending where this one is the innermost one.
        Index pendingCount = 1;
    };

    /// The `defer`s of the current function that were lowered so far.
    List<PendingDefer> pendingDefers;

    /// The lexical position of each block that the pass has found: the innermost `defer` that
    /// is pending in the block, as an index into `pendingDefers`, or `kNoDefer`. That `defer`
    /// and the ones that follow it through `outer` are the `defer`s that are pending in the
    /// block.
    Dictionary<IRBlock*, Index> pendingDeferOfBlock;

    DeferLoweringContext(IRModule* inModule)
        : InstPassBase(inModule)
    {
    }

    /// Return the number of `defer`s that are pending where `pendingDefer` is the innermost one.
    Index getPendingDeferCount(Index pendingDefer)
    {
        return pendingDefer == kNoDefer ? 0 : pendingDefers[pendingDefer].pendingCount;
    }

    /// Return the block that operand `index` of `terminator` references, or null when the
    /// operand is no such block. The body operand of a `defer` is not a referenced block,
    /// because the body is the code that the pass copies and not code around the `defer`.
    IRBlock* getReferencedBlock(IRTerminatorInst* terminator, UInt index)
    {
        auto block = as<IRBlock>(terminator->getOperand(index));
        if (auto defer = as<IRDefer>(terminator); defer && block == defer->getDeferBlock())
            return nullptr;
        return block;
    }

    /// Record that a terminator references `block` from the position where `pendingDefer` is
    /// the innermost pending `defer`, and move the block to that position if it is further out
    /// than the one that the block has so far.
    void recordBlockPosition(IRBlock* block, Index pendingDefer)
    {
        // A terminator references a block from the position of the block, or from inside a
        // scope that it leaves by branching to the block. The block is therefore at the
        // outermost of the positions that it is referenced from, which is the one with the
        // fewest pending `defer`s.
        Index& position = pendingDeferOfBlock.getValue(block);
        if (position == kUnknownPosition ||
            getPendingDeferCount(pendingDefer) < getPendingDeferCount(position))
        {
            position = pendingDefer;
        }
    }

    /// Return the blocks of the code that starts at `firstBlock`, without the bodies of its
    /// `defer`s. A block comes behind the blocks whose terminators reference it, except for the
    /// terminators that go back to the block from inside a loop.
    List<IRBlock*> getBlocksInLexicalOrder(IRBlock* firstBlock)
    {
        // The reverse of the order in which a depth-first search finishes the blocks has that
        // property. The search keeps its path in a list because the blocks of a function with
        // thousands of `defer`s form a chain of that length.

        /// A block on the path of the search, and the operand of its terminator that the search
        /// looks at next when it comes back to the block.
        struct PathEntry
        {
            IRBlock* block;
            UInt nextOperand;
        };
        List<PathEntry> path;
        List<IRBlock*> blocks;

        pendingDeferOfBlock.add(firstBlock, kUnknownPosition);
        path.add(PathEntry{firstBlock, 0});
        while (path.getCount() != 0)
        {
            PathEntry& entry = path.getLast();
            auto terminator = entry.block->getTerminator();
            SLANG_ASSERT(terminator);

            IRBlock* nextBlock = nullptr;
            while (!nextBlock && entry.nextOperand < terminator->getOperandCount())
            {
                IRBlock* referencedBlock = getReferencedBlock(terminator, entry.nextOperand++);
                if (referencedBlock &&
                    pendingDeferOfBlock.addIfNotExists(referencedBlock, kUnknownPosition))
                {
                    nextBlock = referencedBlock;
                }
            }

            if (nextBlock)
            {
                path.add(PathEntry{nextBlock, 0});
            }
            else
            {
                blocks.add(entry.block);
                path.removeLast();
            }
        }
        blocks.reverse();
        return blocks;
    }

    /// Return the blocks of the body of a `defer` that starts at `firstBlock`: the blocks that
    /// control reaches from there before it reaches `mergeBlock`.
    List<IRBlock*> getBodyBlocks(IRBlock* firstBlock, IRBlock* mergeBlock)
    {
        // A breadth-first search finds a block only through the blocks that dominate it, so the
        // list has every block behind its dominators, which `copyDeferBody` relies on.
        List<IRBlock*> bodyBlocks;
        HashSet<IRBlock*> bodyBlockSet;
        bodyBlocks.add(firstBlock);
        bodyBlockSet.add(firstBlock);
        for (Index i = 0; i < bodyBlocks.getCount(); i++)
        {
            for (IRBlock* successor : bodyBlocks[i]->getSuccessors())
            {
                if (successor != mergeBlock && bodyBlockSet.add(successor))
                    bodyBlocks.add(successor);
            }
        }
        return bodyBlocks;
    }

    /// Insert a copy of the body of `pendingDefer` in front of the terminator `exit`.
    void copyDeferBody(const PendingDefer& pendingDefer, IRTerminatorInst* exit)
    {
        IRBuilder builder(module);
        IRCloneEnv env;

        // Most bodies are a single block that branches to the merge block, such as the marker
        // for a local variable or one call. Their instructions go into the block of the exit.
        IRBlock* firstBlock = pendingDefer.bodyBlocks[0];
        auto bodyEnd = firstBlock->getTerminator();
        if (pendingDefer.bodyBlocks.getCount() == 1 &&
            bodyEnd->getOp() == kIROp_UnconditionalBranch &&
            bodyEnd->getOperand(0) == pendingDefer.mergeBlock)
        {
            builder.setInsertBefore(exit);
            for (IRInst* inst : firstBlock->getChildren())
            {
                if (inst != bodyEnd)
                    cloneInst(&env, &builder, inst);
            }
            return;
        }

        // Any other body goes between the block of the exit and a new block that holds the exit
        // itself, which is where the copies of the branches to the merge block lead.
        IRBlock* exitBlock = cast<IRBlock>(exit->getParent());
        IRBlock* continuationBlock = builder.createBlock();
        env.mapOldValToNew[pendingDefer.mergeBlock] = continuationBlock;

        IRBlock* lastBlock = exitBlock;
        for (IRBlock* block : pendingDefer.bodyBlocks)
        {
            IRBlock* clonedBlock = builder.createBlock();
            clonedBlock->insertAfter(lastBlock);
            env.mapOldValToNew[block] = clonedBlock;
            lastBlock = clonedBlock;
        }
        continuationBlock->insertAfter(lastBlock);

        for (IRBlock* block : pendingDefer.bodyBlocks)
        {
            builder.setInsertInto(cast<IRBlock>(env.mapOldValToNew.getValue(block)));
            for (IRInst* inst : block->getChildren())
                cloneInst(&env, &builder, inst);
        }

        exit->insertAtEnd(continuationBlock);
        builder.setInsertInto(exitBlock);
        builder.emitBranch(cast<IRBlock>(env.mapOldValToNew.getValue(firstBlock)));
    }

    /// Insert copies of the bodies of the pending `defer`s from `innermostDefer` outwards, up
    /// to and without `endDefer`, in front of the terminator `exit`.
    void copyDeferBodies(IRTerminatorInst* exit, Index innermostDefer, Index endDefer)
    {
        for (Index i = innermostDefer; i != endDefer; i = pendingDefers[i].outer)
        {
            // Control only leaves scopes, so the `defer`s that are pending at the target of an
            // exit are pending at the exit as well.
            SLANG_RELEASE_ASSERT(i != kNoDefer);
            copyDeferBody(pendingDefers[i], exit);
        }
    }

    /// Insert copies of the bodies of the pending `defer`s in front of the places where the
    /// terminator of `block` leaves their scopes.
    void copyDeferBodiesToExits(IRBlock* block)
    {
        Index pendingDefer = pendingDeferOfBlock.getValue(block);
        auto terminator = block->getTerminator();
        if (terminator->getOp() == kIROp_Return || terminator->getOp() == kIROp_Throw)
        {
            copyDeferBodies(terminator, pendingDefer, kNoDefer);
            return;
        }

        auto successors = block->getSuccessors();
        for (auto it = successors.begin(); it != successors.end(); ++it)
        {
            Index targetDefer = pendingDeferOfBlock.getValue(*it);
            if (targetDefer == pendingDefer)
                continue;

            // The deferred code of a conditional terminator runs only on the edge that leaves,
            // so it goes into a block of its own on that edge.
            IRTerminatorInst* exit = terminator;
            if (!as<IRUnconditionalBranch>(terminator))
            {
                IRBuilder::insertBlockAlongEdge(module, it.getEdge());
                exit = (*it)->getTerminator();
            }
            copyDeferBodies(exit, pendingDefer, targetDefer);
        }
    }

    /// Lower the `defer`s in the code that starts at `firstBlock`, which is the body of a
    /// function or of a `defer`, where `pendingDefer` is the innermost pending `defer`.
    void lowerDefersFrom(IRBlock* firstBlock, Index pendingDefer)
    {
        List<IRBlock*> blocks = getBlocksInLexicalOrder(firstBlock);
        pendingDeferOfBlock.set(firstBlock, pendingDefer);

        // We first find the position of every block and lower the `defer`s. The order of the
        // blocks puts a block behind the terminators that reference it from its own position,
        // so its position is known when its turn comes. The terminators that reference it later
        // are inside a loop that the block is the head of.
        IRBuilder builder(module);
        List<IRBlock*> blocksWithExits;
        for (IRBlock* block : blocks)
        {
            pendingDefer = pendingDeferOfBlock.getValue(block);
            SLANG_ASSERT(pendingDefer != kUnknownPosition);

            auto terminator = block->getTerminator();
            auto defer = as<IRDefer>(terminator);
            if (!defer)
            {
                for (UInt i = 0; i < terminator->getOperandCount(); i++)
                {
                    if (auto referencedBlock = getReferencedBlock(terminator, i))
                        recordBlockPosition(referencedBlock, pendingDefer);
                }
                blocksWithExits.add(block);
                continue;
            }

            IRBlock* bodyBlock = defer->getDeferBlock();
            IRBlock* mergeBlock = defer->getMergeBlock();

            // The body is code at the position of the `defer`, and its end, the branch to
            // `mergeBlock`, leaves the scopes inside the body. We lower the `defer`s of the
            // body first, so that the body we copy has none.
            pendingDeferOfBlock.set(mergeBlock, pendingDefer);
            lowerDefersFrom(bodyBlock, pendingDefer);

            PendingDefer newDefer;
            newDefer.bodyBlocks = getBodyBlocks(bodyBlock, mergeBlock);
            newDefer.mergeBlock = mergeBlock;
            newDefer.outer = pendingDefer;
            newDefer.pendingCount = getPendingDeferCount(pendingDefer) + 1;
            pendingDefers.add(_Move(newDefer));

            // The `defer` references the block at the end of its scope. The scope ends at the
            // position where it began, which is this one for the first `defer` of a scope. The
            // code behind the `defer` has one more pending `defer`.
            recordBlockPosition(defer->getScopeBlock(), pendingDefer);
            pendingDeferOfBlock.set(mergeBlock, pendingDefers.getCount() - 1);

            // The original body stays behind as unreachable code. We leave it to dead code
            // elimination, because code of the body that control never reaches, such as the
            // statements behind a `break`, can still branch to the blocks that we would remove.
            defer->removeAndDeallocate();
            builder.setInsertInto(block);
            builder.emitBranch(mergeBlock);
        }

        // Every position is known now, so a terminator that goes to a block with other pending
        // `defer`s is an exit.
        for (IRBlock* block : blocksWithExits)
            copyDeferBodiesToExits(block);
    }

    /// Lower every `defer` in `func`. When `func` has a `defer`, the analyses that the module
    /// holds for `func` are invalidated.
    void processFunc(IRGlobalValueWithCode* func)
    {
        bool hasDefer = false;
        for (IRBlock* block : func->getBlocks())
        {
            if (as<IRDefer>(block->getTerminator()))
            {
                hasDefer = true;
                break;
            }
        }
        if (!hasDefer)
            return;

        pendingDefers.clear();
        pendingDeferOfBlock.clear();
        lowerDefersFrom(func->getFirstBlock(), kNoDefer);

        // A `defer` that is left is in code that control never reaches and that no terminator
        // references, such as the statements behind a `return`. Its body never runs.
        IRBuilder builder(module);
        for (IRBlock* block : func->getBlocks())
        {
            if (auto defer = as<IRDefer>(block->getTerminator()))
            {
                IRBlock* mergeBlock = defer->getMergeBlock();
                defer->removeAndDeallocate();
                builder.setInsertInto(block);
                builder.emitBranch(mergeBlock);
            }
        }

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
