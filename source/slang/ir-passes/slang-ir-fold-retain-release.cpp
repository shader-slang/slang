// slang-ir-fold-retain-release.cpp
//
// # Folding of reference-count operations
//
// `insertExplicitOwnership` gives every SSA value a reference of its own, using only what the
// SSA form of one function shows locally. Some of the retains and releases it inserts are
// redundant, but proving that takes knowledge about which instructions can drop a reference.
// This file implements the pass that holds that knowledge and removes such instructions.
//
// ## Effects of the instructions
//
// The pass knows three instructions, and treats a null reference as ignored by all of them:
//
// * `retain(x)` adds one to the count of the object that `x` refers to. It never destroys an
//   object, and it reads and writes no memory other than that count.
// * `release(x)` subtracts one from the count. When the count reaches zero, it runs the destroy
//   function of the object's class, which releases the references in the fields of the object
//   and then frees it. A release can therefore lower the count of any object that is reachable
//   from the released one, whatever its class, and destroy it. Every address into a destroyed
//   object is invalid afterwards. A release does not change memory that is still reachable.
// * `freeObject(x)` returns the storage of an object to the allocator. It appears only in a
//   destroy function, after the fields of the object have been released, and every address into
//   the object is invalid afterwards.
//
// Every other instruction with side effects, a call in particular, may do all of the above,
// except for the few that `mayDropReference` lists as unable to lower a count. A store is one
// of them: it replaces the references in a memory location, and the release of the references
// it overwrites is a separate `release` instruction.
//
// ## What the pass folds
//
// Consider a read through a reference that is held by a variable:
//
//     int valueOfNode(Holder holder) { Holder local = holder; ...; return local.node.value; }
//
// The ownership pass retains the reference it loads, so that a later store to `local` cannot
// free the node while it is in use:
//
//     %node = load(get_field_addr(%local, node))
//     retain(%node)
//     %value = load(get_field_addr(%node, value))
//     release(%node)
//
// Nothing between the retain and the release can drop a reference, so the node is as alive
// without them as with them, and we remove both.
//
// The rule is: a `retain(x)` cancels against a later `release(x)` of the same SSA value in the
// same block if no instruction between the two can drop a reference. Removing the pair lowers
// the count of the object by one between the two instructions and nowhere else. No instruction
// there lowers a count, so the count stays at least as high as it was before the retain, when
// the object was alive, and the object is not destroyed early. After the release the count is
// what it was with the pair in place.
//
// Seen as code motion, the retain sinks down to its release across instructions that cannot
// drop a reference, and the two meet. That is the only motion the pass performs. A release never
// moves up across another instruction, and `release(x)` never cancels against a later
// `retain(x)`: the release may destroy the object before the retain runs.
//
// The rule covers a reference that is loaded from memory, used, and released within one block,
// as in the example: the memory keeps its reference for as long as nothing drops one, and an
// overwrite of that memory shows up as the `release` of the old contents.
//
// ## What belongs here next
//
// The pass works one block at a time for now. These redundancies need the same model of
// effects, extended across blocks, and belong in this pass rather than in the ownership pass:
//
// * A value that is loaded from memory and used in other blocks, which needs a proof that the
//   memory is neither overwritten nor freed while the value is in use.
// * A retain and a release in different blocks, which need the condition above on every path
//   between them.
// * A loop that loads, retains and releases the same reference in every iteration.
//
#include "slang-ir-fold-retain-release.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
namespace
{

/// Return whether `inst` may lower the reference count of some object.
///
/// An instruction without side effects cannot change a count. Among the instructions with side
/// effects, we list the ones that are known not to lower a count, and assume that every other
/// one, such as a `release`, a `freeObject`, or a call, may.
bool mayDropReference(IRInst* inst)
{
    switch (inst->getOp())
    {
    case kIROp_Retain:
        // A retain only raises a count.
    case kIROp_Store:
    case kIROp_SwizzledStore:
        // A store only writes memory; the references it overwrites are released separately.
    case kIROp_DebugLine:
    case kIROp_DebugVar:
    case kIROp_DebugValue:
    case kIROp_DebugScope:
    case kIROp_DebugNoScope:
    case kIROp_DebugInlinedAt:
        // Debug information does not execute, so that debug builds fold the same pairs.
        return false;
    default:
        return inst->mightHaveSideEffects();
    }
}

/// Remove every `retain(x)` in `block` that a later `release(x)` in the same block cancels, and
/// return whether anything was removed.
bool foldRetainReleaseInBlock(IRBlock* block)
{
    bool changed = false;

    // The retains that no instruction since could have been needed for, by the value they
    // retain. When one value has several, a release cancels the latest.
    Dictionary<IRInst*, List<IRInst*>> pendingRetains;

    IRInst* next = nullptr;
    for (auto inst = block->getFirstInst(); inst; inst = next)
    {
        next = inst->getNextInst();
        switch (inst->getOp())
        {
        case kIROp_Retain:
            pendingRetains.getOrAddValue(inst->getOperand(0), List<IRInst*>()).add(inst);
            continue;
        case kIROp_Release:
            if (auto retains = pendingRetains.tryGetValue(inst->getOperand(0));
                retains && retains->getCount())
            {
                retains->getLast()->removeAndDeallocate();
                retains->removeLast();
                inst->removeAndDeallocate();
                changed = true;
                continue;
            }
            break;
        default:
            break;
        }

        // A retain cannot sink below an instruction that may drop a reference.
        if (mayDropReference(inst))
            pendingRetains.clear();
    }
    return changed;
}

} // namespace

bool foldRetainRelease(IRModule* module)
{
    bool changed = false;
    for (auto inst : module->getGlobalInsts())
    {
        auto code = as<IRGlobalValueWithCode>(inst);
        if (!code)
            continue;
        for (auto block : code->getBlocks())
            changed |= foldRetainReleaseInBlock(block);
    }
    return changed;
}

} // namespace Slang
