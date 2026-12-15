// slang-ir-lower-defer.cpp

// This pass replaces every `IRDefer` by copies of the deferred code.
//
// A `defer` statement is a `defer(body, merge, scopeEnd)` terminator: `body` is the first block
// of the deferred code, `merge` is the block where the code behind the statement continues, and
// `scopeEnd` is the block at the end of the enclosing scope. The deferred code runs when control
// leaves that scope from a place behind the statement. The pass copies the body in front of
// every such exit and replaces the `defer` by a branch to `merge`.
//
// We find the exits from the lexical structure of the function, which the IR keeps in its
// structured control flow. Consider:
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
//             work(i);
//         }
//         more(i);
//     }
//
// The `loop` instruction names the blocks that `break` and `continue` branch to, the `ifElse`
// of an `if` names the block behind the statement, and a `defer` names the block at the closing
// brace of its scope. A block that an instruction names is at the lexical position of that
// instruction, so the `defer`s that are pending in the block are the ones that are pending at
// the instruction. A branch that leaves scopes names its target from inside them, so a block
// that instructions name from several positions is at the outermost one. A branch to a block
// where fewer `defer`s are pending leaves the scopes of the other ones: `continue` gets a copy
// of `a()`, `break` gets `b()` and then `a()`, the branch at the inner closing brace gets `b()`,
// and the branch at the outer closing brace gets `a()`. A `return` gets the bodies of all
// pending `defer`s.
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

    /// The value of `pendingDeferOfBlock` for a block that no instruction has named yet.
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

    /// Return the block that operand `index` of `terminator` names in the code around the
    /// terminator, or null. The body of a `defer` is code of its own and not such a block.
    IRBlock* getNamedBlock(IRTerminatorInst* terminator, UInt index)
    {
        auto block = as<IRBlock>(terminator->getOperand(index));
        if (auto defer = as<IRDefer>(terminator); defer && block == defer->getDeferBlock())
            return nullptr;
        return block;
    }

    /// Record that an instruction names `block` from a position where `pendingDefer` is the
    /// innermost pending `defer`.
    void nameBlock(IRBlock* block, Index pendingDefer)
    {
        // An instruction names a block from the position of the block, or from inside a scope
        // that it leaves by branching to the block. The block is therefore at the outermost
        // of the positions that name it, which is the one with the fewest pending `defer`s.
        Index& position = pendingDeferOfBlock.getValue(block);
        if (position == kUnknownPosition ||
            getPendingDeferCount(pendingDefer) < getPendingDeferCount(position))
        {
            position = pendingDefer;
        }
    }

    /// Return the blocks of the code that starts at `firstBlock`, without the bodies of its
    /// `defer`s. A block comes behind the blocks whose terminators name it, except for the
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
                IRBlock* namedBlock = getNamedBlock(terminator, entry.nextOperand++);
                if (namedBlock && pendingDeferOfBlock.addIfNotExists(namedBlock, kUnknownPosition))
                    nextBlock = namedBlock;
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
        // blocks puts a block behind the instructions that name it from its own position, so
        // its position is known when its turn comes. The instructions that name it later are
        // inside a loop that the block is the head of.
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
                    if (auto namedBlock = getNamedBlock(terminator, i))
                        nameBlock(namedBlock, pendingDefer);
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

            // The scope of the `defer` ends at the position where it began, which is this one
            // for the first `defer` of a scope. The code behind the `defer` has one more
            // pending `defer`.
            nameBlock(defer->getScopeBlock(), pendingDefer);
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

        // A `defer` that is left is in code that control never reaches and that no instruction
        // names, such as the statements behind a `return`. Its body never runs.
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
