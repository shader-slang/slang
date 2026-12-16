// slang-ir-lower-defer.cpp

// This pass replaces every `defer` statement by copies of the deferred code at the places where
// control leaves the scope of the statement.
//
// Consider this example, where the comments say which deferred code has to run at which place:
//
//     for (int i = 0; i < n; i++)
//     {
//         defer a();
//         if (skip(i))
//             continue;       // runs a()
//         {
//             defer b();
//             if (done(i))
//                 break;      // runs b(), then a()
//             y();
//         }                   // runs b()
//         z();
//     }                       // runs a()
//
// Every place in the code has a stack of pending `defer`s: the `defer` statements that control
// has passed and whose scope it is still in. A `defer` statement pushes itself, and control
// that leaves a scope pops the `defer`s of that scope and runs their code, the last one first.
// We write a stack from its outermost `defer` to its innermost one, which is the top of the
// stack. In the example the stack is `[]` at the start of the loop body, `[a]` after
// `defer a()`, `[a, b]` after `defer b()`, and `[a]` again after the inner closing brace.
//
// The stacks at the two ends of a jump tell what the jump has to run: the `defer`s that are
// pending where it starts and not where it ends. `break` goes from `[a, b]` to the code after
// the loop, where the stack is `[]`, so it runs `b()` and then `a()`. `continue` goes from `[a]`
// to the `i++` of the loop, which is outside the loop body and has `[]`, so it runs `a()`.
//
// The pass therefore needs the stack of pending `defer`s of every block, and the IR has no
// braces to read the stacks from. The example arrives here as the blocks below. A `defer`
// statement is the terminator `defer(body, merge, scopeEnd)`: `body` is the first block of the
// deferred code, `merge` is the block where the code after the statement continues, and
// `scopeEnd` is the block at the closing brace of the scope that the statement is in. The
// column on the right is the stack of each block. The blocks `aBody` and `bBody`, which hold
// the calls of `a()` and `b()`, are left out:
//
//     entry:      loop(head, afterLoop, increment)                []
//     head:       ifElse(i < n, loopBody, afterLoop, loopBody)    []
//     loopBody:   defer(aBody, afterA, outerEnd)                  []        // defer a();
//     afterA:     ifElse(skip(i), doContinue, inner, inner)       [a]
//     doContinue: branch(increment)                               [a]       // continue;
//     inner:      defer(bBody, afterB, innerEnd)                  [a]       // defer b();
//     afterB:     ifElse(done(i), doBreak, callY, callY)          [a, b]
//     doBreak:    branch(afterLoop)                               [a, b]    // break;
//     callY:      y(); branch(innerEnd)                           [a, b]
//     innerEnd:   z(); branch(outerEnd)                           [a]       // the inner `}`
//     outerEnd:   branch(increment)                               []        // the outer `}`
//     increment:  i++; branch(head)                               []
//     afterLoop:  ...                                             []
//
// `continue`, `break`, the end of `y()` and the end of `z()` are four branches that look alike,
// and nothing on a branch says which scopes it leaves. The pass gets the stacks from the blocks
// that the terminators reference instead. A terminator, and with it the block that it ends,
// references the blocks that the terminator has as operands: the blocks that it jumps to, and
// also the blocks where the code around its statement continues, such as the targets of `break`
// and `continue` in `loop(head, afterLoop, increment)` and the `scopeEnd` of a `defer`. The
// body operand of a `defer` is not a referenced block, because the body is the code that the
// pass copies and not code around the statement. There are three rules:
//
// - The first block of a function has the stack `[]`.
//
// - The `merge` block of a `defer` has the stack of the block that the `defer` is in, with that
//   `defer` pushed. `afterA` has `[a]`, and `afterB` has `[a, b]`.
//
// - Any other block has the smallest of the stacks of the blocks that reference it. `innerEnd`,
//   for example, is referenced twice: `defer b()` in `inner` has it as its `scopeEnd`, and the
//   branch at the end of `callY` jumps to it. `inner` has `[a]`, which is the stack that the
//   inner scope begins with, and a scope ends with the stack that it began with. `callY` has
//   `[a, b]`, which is larger because its branch leaves the inner scope. A jump can leave
//   scopes and cannot enter one, so every block that references `innerEnd` has the pending
//   `defer`s of `innerEnd`, and possibly more. `innerEnd` therefore has `[a]`: the stack is
//   popped back to what it was before `defer b()`. In the same way, `afterLoop` and
//   `increment` have the `[]` of `entry`, whose `loop` references them, and not the larger
//   stacks of `doBreak` and `doContinue`, which jump to them.
//
// With the stacks in place, an exit is a jump to a block with a smaller stack. The pass pops
// the `defer`s that are in the stack of the jump and not in the stack of its target, and puts a
// copy of the body of each before the jump, in the order in which it pops them:
//
//     continue          doContinue -> increment    [a]    -> []     a()
//     break             doBreak    -> afterLoop    [a, b] -> []     b(), a()
//     the end of y()    callY      -> innerEnd     [a, b] -> [a]    b()
//     the end of z()    innerEnd   -> outerEnd     [a]    -> []     a()
//
// A `return` or `throw` leaves every scope, so it pops the whole stack of its block. The `defer`
// terminator itself becomes a branch to its `merge` block.
//
// In the code, a `PendingDeferStack` is the index in `loweredDefers` of the innermost `defer` of
// a stack, and each `LoweredDefer` has the stack of the `defer`s outside of it, so pushing a
// `defer` makes a new stack that shares the entries of the old one. `lowerDefersFrom` finds the
// stack of every block and then lets `copyDeferBodiesToExits` handle the exits. It does so for
// the body of a function and, in the same way, for the body of each `defer`, so that a body has
// no `defer`s of its own left when the pass copies it.
//
// Only control flow leaves a scope. An instruction that ends the execution of the program, such
// as `abort` or `discard`, is not an exit, and no deferred code runs before it.
//
// Every exit gets its own copy of the deferred code, which has two costs. A function grows by
// one copy of each pending body per exit. The copies also do not preserve control convergence:
// threads that leave a scope through different exits run the deferred code at their own exit,
// and not together after the point where their paths meet again. Running one shared copy of the
// deferred code of a scope after its exits would avoid both, and is left for later.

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

    /// A stack of pending `defer`s: the index in `loweredDefers` of the innermost `defer` of the
    /// stack, whose `outer` is the rest of the stack.
    typedef Index PendingDeferStack;

    /// The stack of pending `defer`s that has no entries.
    static constexpr PendingDeferStack kNoPendingDefers = -1;

    /// The value of `pendingDefersOfBlock` for a block whose stack the pass has not found yet.
    static constexpr PendingDeferStack kUnknownPendingDefers = -2;

    /// A `defer` that the pass has lowered. It also stands for the stack of pending `defer`s
    /// that has this `defer` as its innermost entry.
    struct LoweredDefer
    {
        /// The blocks of the body: the entry block, and each other block after the blocks
        /// that dominate it.
        List<IRBlock*> bodyBlocks;

        /// The block that the body branches to at its end.
        IRBlock* mergeBlock = nullptr;

        /// The `defer`s that were pending at the `defer` statement, which are the rest of the
        /// stack. Their bodies run after the body of this one.
        PendingDeferStack outer = kNoPendingDefers;

        /// The number of `defer`s in the stack.
        Index count = 1;
    };

    /// The `defer`s of the current function that the pass has lowered so far.
    List<LoweredDefer> loweredDefers;

    /// The stack of pending `defer`s of each block that the pass has found.
    Dictionary<IRBlock*, PendingDeferStack> pendingDefersOfBlock;

    DeferLoweringContext(IRModule* inModule)
        : InstPassBase(inModule)
    {
    }

    /// Return the number of `defer`s in `pendingDefers`.
    Index getPendingDeferCount(PendingDeferStack pendingDefers)
    {
        return pendingDefers == kNoPendingDefers ? 0 : loweredDefers[pendingDefers].count;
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

    /// Record that a block whose stack is `pendingDefers` references `block`: `block` gets that
    /// stack if it is smaller than the stack that `block` has so far.
    void recordPendingDefersOfBlock(IRBlock* block, PendingDeferStack pendingDefers)
    {
        // A jump can leave scopes and cannot enter one, so a block that references `block` has
        // the pending `defer`s of `block`, and possibly more. `block` therefore has the smallest
        // of the stacks of the blocks that reference it.
        PendingDeferStack& smallestSoFar = pendingDefersOfBlock.getValue(block);
        if (smallestSoFar == kUnknownPendingDefers ||
            getPendingDeferCount(pendingDefers) < getPendingDeferCount(smallestSoFar))
        {
            smallestSoFar = pendingDefers;
        }
    }

    /// Return the blocks of the code that starts at `firstBlock`, without the bodies of its
    /// `defer`s. A block comes after the blocks that reference it, except for the blocks that
    /// go back to it from inside a loop.
    List<IRBlock*> getBlocksInLexicalOrder(IRBlock* firstBlock)
    {
        // The reverse of the order in which a depth-first search finishes the blocks has that
        // property. The search keeps its path in a list because the blocks of a function with
        // thousands of `defer`s form a chain of that length. A block that the search has found
        // has an entry in `pendingDefersOfBlock`.

        /// A block on the path of the search, and the operand of its terminator that the search
        /// looks at next when it comes back to the block.
        struct PathEntry
        {
            IRBlock* block;
            UInt nextOperand;
        };
        List<PathEntry> path;
        List<IRBlock*> blocks;

        pendingDefersOfBlock.add(firstBlock, kUnknownPendingDefers);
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
                    pendingDefersOfBlock.addIfNotExists(referencedBlock, kUnknownPendingDefers))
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
        // list has every block after its dominators, which `copyDeferBody` relies on.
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

    /// Insert a copy of the body of `loweredDefer` before the terminator `exit`.
    void copyDeferBody(const LoweredDefer& loweredDefer, IRTerminatorInst* exit)
    {
        IRBuilder builder(module);
        IRCloneEnv env;

        // Most bodies are a single block that branches to the merge block, such as the marker
        // for a local variable or one call. Their instructions go into the block of the exit.
        IRBlock* firstBlock = loweredDefer.bodyBlocks[0];
        auto bodyEnd = firstBlock->getTerminator();
        if (loweredDefer.bodyBlocks.getCount() == 1 &&
            bodyEnd->getOp() == kIROp_UnconditionalBranch &&
            bodyEnd->getOperand(0) == loweredDefer.mergeBlock)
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
        env.mapOldValToNew[loweredDefer.mergeBlock] = continuationBlock;

        IRBlock* lastBlock = exitBlock;
        for (IRBlock* block : loweredDefer.bodyBlocks)
        {
            IRBlock* clonedBlock = builder.createBlock();
            clonedBlock->insertAfter(lastBlock);
            env.mapOldValToNew[block] = clonedBlock;
            lastBlock = clonedBlock;
        }
        continuationBlock->insertAfter(lastBlock);

        for (IRBlock* block : loweredDefer.bodyBlocks)
        {
            builder.setInsertInto(cast<IRBlock>(env.mapOldValToNew.getValue(block)));
            for (IRInst* inst : block->getChildren())
                cloneInst(&env, &builder, inst);
        }

        exit->insertAtEnd(continuationBlock);
        builder.setInsertInto(exitBlock);
        builder.emitBranch(cast<IRBlock>(env.mapOldValToNew.getValue(firstBlock)));
    }

    /// Insert, before the terminator `exit`, copies of the bodies of the `defer`s that are in
    /// `pendingDefers` and not in `pendingDefersOfTarget`, the innermost one first.
    void copyDeferBodies(
        IRTerminatorInst* exit,
        PendingDeferStack pendingDefers,
        PendingDeferStack pendingDefersOfTarget)
    {
        // We pop the `defer`s of `pendingDefers` until the stack of the target is left.
        PendingDeferStack rest = pendingDefers;
        while (rest != pendingDefersOfTarget)
        {
            // Control only leaves scopes, so the `defer`s that are pending at the target of an
            // exit are pending at the exit as well.
            SLANG_RELEASE_ASSERT(rest != kNoPendingDefers);
            copyDeferBody(loweredDefers[rest], exit);
            rest = loweredDefers[rest].outer;
        }
    }

    /// Insert copies of the bodies of the pending `defer`s before the places where the
    /// terminator of `block` leaves their scopes.
    void copyDeferBodiesToExits(IRBlock* block)
    {
        PendingDeferStack pendingDefers = pendingDefersOfBlock.getValue(block);
        auto terminator = block->getTerminator();
        if (terminator->getOp() == kIROp_Return || terminator->getOp() == kIROp_Throw)
        {
            copyDeferBodies(terminator, pendingDefers, kNoPendingDefers);
            return;
        }

        auto successors = block->getSuccessors();
        for (auto it = successors.begin(); it != successors.end(); ++it)
        {
            PendingDeferStack pendingDefersOfTarget = pendingDefersOfBlock.getValue(*it);
            if (pendingDefersOfTarget == pendingDefers)
                continue;

            // The deferred code of a conditional terminator runs only on the edge that leaves,
            // so it goes into a block of its own on that edge.
            IRTerminatorInst* exit = terminator;
            if (!as<IRUnconditionalBranch>(terminator))
            {
                IRBuilder::insertBlockAlongEdge(module, it.getEdge());
                exit = (*it)->getTerminator();
            }
            copyDeferBodies(exit, pendingDefers, pendingDefersOfTarget);
        }
    }

    /// Lower the `defer`s in the code that starts at `firstBlock`, which is the body of a
    /// function or of a `defer`, and where `firstBlock` has the stack
    /// `pendingDefersOfFirstBlock`.
    void lowerDefersFrom(IRBlock* firstBlock, PendingDeferStack pendingDefersOfFirstBlock)
    {
        List<IRBlock*> blocks = getBlocksInLexicalOrder(firstBlock);
        pendingDefersOfBlock.set(firstBlock, pendingDefersOfFirstBlock);

        // We first find the stack of every block and lower the `defer`s. The order of the blocks
        // puts a block after the blocks that reference it and have its stack, so the stack of a
        // block is known when its turn comes. The blocks that reference it later are inside a
        // loop that the block is the head of.
        IRBuilder builder(module);
        List<IRBlock*> blocksWithExits;
        for (IRBlock* block : blocks)
        {
            PendingDeferStack pendingDefers = pendingDefersOfBlock.getValue(block);
            SLANG_ASSERT(pendingDefers != kUnknownPendingDefers);

            auto terminator = block->getTerminator();
            auto defer = as<IRDefer>(terminator);
            if (!defer)
            {
                for (UInt i = 0; i < terminator->getOperandCount(); i++)
                {
                    if (auto referencedBlock = getReferencedBlock(terminator, i))
                        recordPendingDefersOfBlock(referencedBlock, pendingDefers);
                }
                blocksWithExits.add(block);
                continue;
            }

            IRBlock* bodyBlock = defer->getDeferBlock();
            IRBlock* mergeBlock = defer->getMergeBlock();

            // We lower the `defer`s of the body first, so that the body we copy has none. The
            // body begins with the stack of the statement and ends where it branches to
            // `mergeBlock`. While we lower the body, `mergeBlock` therefore has the stack of the
            // statement, which makes a branch to it from inside a scope of the body an exit of
            // that scope. The search for the blocks of the body also stops at `mergeBlock`,
            // because the block has an entry in `pendingDefersOfBlock`.
            pendingDefersOfBlock.set(mergeBlock, pendingDefers);
            lowerDefersFrom(bodyBlock, pendingDefers);

            LoweredDefer loweredDefer;
            loweredDefer.bodyBlocks = getBodyBlocks(bodyBlock, mergeBlock);
            loweredDefer.mergeBlock = mergeBlock;
            loweredDefer.outer = pendingDefers;
            loweredDefer.count = getPendingDeferCount(pendingDefers) + 1;
            loweredDefers.add(_Move(loweredDefer));

            // The statement references the block at the end of its scope. A scope ends with the
            // stack that it began with, which is the stack of the first `defer` statement of the
            // scope. The code after the statement has the stack with the new `defer` pushed.
            recordPendingDefersOfBlock(defer->getScopeBlock(), pendingDefers);
            pendingDefersOfBlock.set(mergeBlock, loweredDefers.getCount() - 1);

            // The original body remains as unreachable code. We leave it to dead code
            // elimination, because code of the body that control never reaches, such as the
            // statements after a `break`, can still branch to the blocks that we would remove.
            defer->removeAndDeallocate();
            builder.setInsertInto(block);
            builder.emitBranch(mergeBlock);
        }

        // Every stack is known now, so a terminator that goes to a block with another stack is
        // an exit.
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

        loweredDefers.clear();
        pendingDefersOfBlock.clear();
        lowerDefersFrom(func->getFirstBlock(), kNoPendingDefers);

        // A `defer` that is left is in code that control never reaches and that no terminator
        // references, such as the statements after a `return`. Its body never runs.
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
