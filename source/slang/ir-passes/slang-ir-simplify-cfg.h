// slang-ir-simplify-cfg.h
#pragma once

namespace Slang
{
struct IRModule;
struct IRBlock;
struct IRGlobalValueWithCode;
struct IRLoop;
struct IRDominatorTree;

struct CFGSimplificationOptions
{
    bool removeTrivialSingleIterationLoops = true;
    bool removeSideEffectFreeLoops = true;
    static CFGSimplificationOptions getDefault() { return CFGSimplificationOptions(); }
    static CFGSimplificationOptions getFast() { return CFGSimplificationOptions{false, false}; }
};

bool isTrivialSingleIterationLoop(
    IRDominatorTree* domTree,
    IRGlobalValueWithCode* func,
    IRLoop* loop);

/// Simplifies control flow graph by merging basic blocks that
/// forms a simple linear chain.
/// Returns true if changed.
bool simplifyCFG(IRModule* module, CFGSimplificationOptions options);

bool simplifyCFG(IRGlobalValueWithCode* func, CFGSimplificationOptions options);

/// Replace each parameter of `block` that every branch to the block gives one value, or the
/// value of another parameter, by that value. `block` is a reachable block other than the first
/// block of its function. Returns true if changed.
bool removeTrivialPhiParams(IRBlock* block);

} // namespace Slang
