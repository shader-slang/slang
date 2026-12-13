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
// The pass knows three instructions, and treats a null reference as ignored by all of them. An
// operand that is an aggregate stands for every reference the aggregate holds:
//
// * `retain(x)` adds one to the count of the object that `x` refers to. It never destroys an
//   object, and it reads and writes no memory other than that count.
// * `release(x)` subtracts one from the count. When the count reaches zero, it runs the destroy
//   function of the object's class, which runs the deinitializer of the class, if it declares
//   one, releases the references in the fields of the object and then frees it. A release can
//   therefore lower the count of any object that is reachable from the released one, whatever
//   its class, and destroy it. Every address into a destroyed object is invalid afterwards. A
//   release that runs no code of the program (see `canReleaseRunUserCode`) does not change
//   memory that is still reachable; one that runs a deinitializer may do whatever a call does.
// * `freeObject(x)` returns the storage of an object to the allocator. It appears only in a
//   destroy function, after the fields of the object have been released, and every address into
//   the object is invalid afterwards.
//
// Every other instruction with side effects, a call in particular, may do all of the above,
// except for the few that `mayDropReference` lists as unable to lower a count. A store of a
// value without COM references is one of them: it replaces the references in a memory location,
// and the release of the references it overwrites is a separate `release` instruction.
//
// A store of a value that holds a COM reference may lower a count. The ownership pass does not
// count COM references, and the generated C++ holds each of them in a `ComPtr`, whose
// assignment releases the reference it overwrites. The object behind a COM interface can be a
// class instance, so such a store can destroy objects as a `release` does.
//
// A memory location holds a reference of its own to every object it refers to, from the store
// that puts the reference there until a `release` of the contents of the location.
//
// ## Folding a retain against a release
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
// drop a reference, and the two meet. A `release(x)` never cancels against a later `retain(x)`:
// the release may destroy the object before the retain runs.
//
// `castObjectRef(x)` is the reference `x` under another type, so the rule treats the two as the
// same value. For example, `IShape makeShape() { return new Circle(); }` returns the new object
// as an `ObjectRef`, for which the ownership pass retains the converted reference and releases
// the `ClassRef` that the constructor returned, and the two cancel.
//
// ## Calls and references held by a local variable
//
// A call can drop references, so in general a retain does not sink across it. Consider a node
// that is read from a local variable and passed to a function:
//
//     int readHeld(Node a)
//     {
//         Holder holder;
//         holder.node = a;
//         return readNode(holder.node);
//     }
//
//     %node = load(get_field_addr(%holder, node))
//     retain(%node)
//     %result = call readNode(%node)
//     release(%node)
//
// The variable `%holder` holds a reference to the node, and `readNode` cannot reach the
// variable: the call does not pass its address, and nothing else ever saw the address. The
// reference in the variable therefore survives the call, the node stays alive without the
// retain, and the pair folds.
//
// The rule is: a `retain(x)` sinks across a call if `x` was loaded, earlier in the block, from
// an address inside a local variable that still holds it, and the callee cannot reach that
// variable. The pass establishes these facts as follows:
//
// * The address is the variable itself, or follows from it by `get_field_addr` and
//   `get_element_ptr` only, so `x` came out of the variable and not out of an object that the
//   variable refers to.
// * The variable still holds `x` if nothing since the load stored into the variable, passed an
//   address inside it to a call, or dropped a reference by an instruction other than a call.
//   The last condition covers the `release` of the contents of the variable.
// * The callee cannot reach the variable if no argument of the call is an address inside it, and
//   the address never escapes (see `doesAddressEscape`).
//
// ## Merging the releases on the edges into a join
//
// A value that dies on every path into a block is released once per path. Consider:
//
//     int valueOrDefault(bool useValue)
//     {
//         Node node = makeChain(1);
//         int result = 0;
//         if (useValue)
//             result = node.value;
//         return result;
//     }
//
// The node dies after the read in one branch, and on the edge that skips the read:
//
//     block %then:
//         %value = load(get_field_addr(%node, value))
//         release(%node)
//         unconditionalBranch(%merge, %value)
//     block %else:
//         release(%node)
//         unconditionalBranch(%merge, 0)
//     block %merge(%result : Int):
//         return_val(%result)
//
// Both paths release the same value right before they reach `%merge`, so we replace the two
// releases with one at the start of `%merge`.
//
// The rule is: if every predecessor of a block with several predecessors branches to it
// unconditionally and ends with `release(x)` for the same `x`, followed only by instructions
// without side effects, and the definition of `x` dominates the block, then the releases move
// into one `release(x)` at the start of the block. Each path still releases `x` exactly once,
// and later than before by instructions that do not depend on the release having run. The rule
// does not apply to a block that a back edge enters, so a release never moves from the end of
// one loop iteration into the next.
//
// An instruction without side effects can still read memory, as a `load` does, and a release
// that runs a deinitializer can change what it reads. Such a release therefore moves only if
// no instruction follows it in its block.
//
// The retain and release pairs of a block are folded before its trailing release can move, so
// that the merge does not take a release away from the retain it cancels.
//
// ## What belongs here next
//
// These redundancies need the same model of effects and belong in this pass rather than in the
// ownership pass:
//
// * A value that is loaded from memory and used in other blocks, which needs a proof that the
//   memory is neither overwritten nor freed while the value is in use.
// * A retain and a release in different blocks, which need the conditions above on every path
//   between them.
// * A loop that loads, retains and releases the same reference in every iteration.
//
#include "slang-ir-fold-retain-release.h"

#include "slang-ir-dominators.h"
#include "slang-ir-explicit-ownership.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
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
bool mayDropReference(ExplicitOwnershipContext& ownershipContext, IRInst* inst)
{
    // Debug information does not execute, so debug builds fold the same pairs.
    if (isDebugInfoInst(inst))
        return false;

    // An atomic operation reads and writes the memory location that its operand names. The
    // count of an object is not such a location, because a program cannot get its address.
    if (as<IRAtomicOperation>(inst))
        return false;

    switch (inst->getOp())
    {
    case kIROp_Store:
        // A store only writes memory, and the class references it overwrites are released
        // separately. A COM reference it overwrites is released by the store itself, because
        // the generated C++ assigns to a `ComPtr`.
        return holdsComReferences(ownershipContext, cast<IRStore>(inst)->getVal()->getDataType());
    case kIROp_Retain:
        // A retain only raises a count.
    case kIROp_SwizzledStore:
        // A swizzled store writes elements of a vector, which holds no references.
    case kIROp_Printf:
    case kIROp_IncrementCoverageCounter:
        // Printing and coverage counting write to an output stream and to a counter buffer,
        // neither of which holds a reference.
        return false;
    default:
        return inst->mightHaveSideEffects();
    }
}

struct FoldRetainReleaseContext
{
    explicit FoldRetainReleaseContext(ExplicitOwnershipContext& ownershipContext)
        : m_ownershipContext(ownershipContext)
    {
    }

    /// Return the reference that `value` converts to another type with `castObjectRef`, or
    /// `value` itself if it is not such a conversion.
    static IRInst* getConvertedReference(IRInst* value)
    {
        while (value->getOp() == kIROp_CastObjectRef)
            value = value->getOperand(0);
        return value;
    }

    // ## Local variables that a callee cannot reach

    /// Return whether `call` passes the argument at `argUse` to a parameter that receives an
    /// address for the duration of the call only, as an `out`, `inout`, `ref` or `borrow`
    /// parameter does. A parameter of a pointer type, in contrast, receives a pointer value that
    /// the callee may keep.
    static bool isArgumentPassedByAddress(IRCall* call, IRUse* argUse)
    {
        if (argUse < call->getArgs())
            return false;
        auto funcType = as<IRFuncType>(call->getCallee()->getDataType());
        if (!funcType)
            return false;
        auto argIndex = UInt(argUse - call->getArgs());
        if (argIndex >= funcType->getParamCount())
            return false;
        auto direction =
            std::get<0>(splitParameterDirectionAndType(funcType->getParamType(argIndex)));
        return direction.kind != ParameterDirectionInfo::Kind::In;
    }

    /// Return whether `address`, which is a local variable or an address inside one, may be known
    /// to code other than the instructions of this function that use it directly.
    ///
    /// The address stays local when it is only loaded from, stored to, narrowed to a field or an
    /// element, described by debug information, or passed to a parameter that receives it for
    /// the duration of a call. Every other use lets the address escape: taking it as a pointer
    /// value, for example, lets a callee or a later instruction write through that pointer.
    bool doesAddressEscape(IRInst* address)
    {
        for (auto use = address->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (isDebugInfoInst(user))
                continue;
            switch (user->getOp())
            {
            case kIROp_Load:
                continue;
            case kIROp_Store:
            case kIROp_SwizzledStore:
                // Writing through the address keeps it local; storing the address itself as a
                // value does not.
                if (use == user->getOperands())
                    continue;
                return true;
            case kIROp_FieldAddress:
            case kIROp_GetElementPtr:
                if (use == user->getOperands() && !doesAddressEscape(user))
                    continue;
                return true;
            case kIROp_Call:
                if (isArgumentPassedByAddress(cast<IRCall>(user), use))
                    continue;
                return true;
            default:
                return true;
            }
        }
        return false;
    }

    /// Return the local variable that `address` points into, or null if `address` is not inside
    /// a local variable.
    static IRVar* getRootVariable(IRInst* address)
    {
        auto variable = as<IRVar>(getRootAddr(address));
        if (!variable || !as<IRBlock>(variable->getParent()))
            return nullptr;
        return variable;
    }

    /// Return the local variable that `address` points into, if only the instructions of this
    /// function and the callees that receive an address inside the variable as an argument can
    /// reach the variable. Return null otherwise.
    IRVar* getPrivateRootVariable(IRInst* address)
    {
        auto variable = getRootVariable(address);
        if (!variable)
            return nullptr;
        bool escapes = false;
        if (!m_variableEscapes.tryGetValue(variable, escapes))
        {
            escapes = doesAddressEscape(variable);
            m_variableEscapes[variable] = escapes;
        }
        return escapes ? nullptr : variable;
    }

    // ## Folding within a block

    /// The retains of a block that no instruction since could have been needed for, by the value
    /// they retain. When one value has several, a release cancels the latest.
    typedef Dictionary<IRInst*, List<IRInst*>> PendingRetains;

    /// The values that an earlier instruction of a block loaded from a private local variable
    /// which has held them ever since, each with that variable.
    typedef Dictionary<IRInst*, IRVar*> HeldValues;

    /// Forget the values that `variable` held, because it may hold other values now.
    static void forgetValuesHeldBy(HeldValues& heldValues, IRVar* variable)
    {
        List<IRInst*> values;
        for (auto& [value, holder] : heldValues)
        {
            if (holder == variable)
                values.add(value);
        }
        for (auto value : values)
            heldValues.remove(value);
    }

    /// Drop the pending retains that `call` may be needed for, and keep the others.
    ///
    /// A retain stays pending if a private local variable holds the retained value and the call
    /// passes no address inside that variable; see "Calls and references held by a local
    /// variable" at the top of this file.
    static void applyCall(IRCall* call, PendingRetains& pendingRetains, HeldValues& heldValues)
    {
        List<IRVar*> reachableVariables;
        for (UInt i = 0; i < call->getArgCount(); i++)
        {
            if (auto variable = getRootVariable(call->getArg(i)))
                reachableVariables.add(variable);
        }
        for (auto variable : reachableVariables)
            forgetValuesHeldBy(heldValues, variable);

        List<IRInst*> unprotectedValues;
        for (auto& [value, retains] : pendingRetains)
        {
            if (!heldValues.containsKey(value))
                unprotectedValues.add(value);
        }
        for (auto value : unprotectedValues)
            pendingRetains.remove(value);
    }

    /// Remove every `retain(x)` in `block` that a later `release(x)` in the same block cancels,
    /// and return whether anything was removed.
    bool foldRetainReleaseInBlock(IRBlock* block)
    {
        bool changed = false;
        PendingRetains pendingRetains;
        HeldValues heldValues;

        IRInst* next = nullptr;
        for (auto inst = block->getFirstInst(); inst; inst = next)
        {
            next = inst->getNextInst();
            switch (inst->getOp())
            {
            case kIROp_Retain:
                pendingRetains
                    .getOrAddValue(getConvertedReference(inst->getOperand(0)), List<IRInst*>())
                    .add(inst);
                continue;
            case kIROp_Release:
                if (auto retains =
                        pendingRetains.tryGetValue(getConvertedReference(inst->getOperand(0)));
                    retains && retains->getCount())
                {
                    retains->getLast()->removeAndDeallocate();
                    retains->removeLast();
                    inst->removeAndDeallocate();
                    changed = true;
                    continue;
                }
                break;
            case kIROp_Load:
                if (auto variable = getPrivateRootVariable(cast<IRLoad>(inst)->getPtr()))
                    heldValues[inst] = variable;
                break;
            case kIROp_Store:
            case kIROp_SwizzledStore:
                if (auto variable = getRootVariable(inst->getOperand(0)))
                    forgetValuesHeldBy(heldValues, variable);
                break;
            default:
                break;
            }

            // A retain cannot sink below an instruction that may drop a reference, unless the
            // instruction is a call that cannot reach the variable holding the retained value.
            if (!mayDropReference(m_ownershipContext, inst))
                continue;
            if (auto call = as<IRCall>(inst))
            {
                applyCall(call, pendingRetains, heldValues);
            }
            else
            {
                pendingRetains.clear();
                heldValues.clear();
            }
        }
        return changed;
    }

    // ## Merging the releases on the edges into a join

    /// Return the `release` that `block` runs last before it branches, if the release can move
    /// to the end of the block. Return null if an instruction after the release depends on it,
    /// or if the block has no release.
    IRInst* findTrailingRelease(IRBlock* block)
    {
        bool isFollowedByInst = false;
        for (auto inst = block->getTerminator()->getPrevInst(); inst; inst = inst->getPrevInst())
        {
            if (inst->getOp() == kIROp_Release)
            {
                // Consider `release(%guard)` followed by `%count = load(%liveGuardCount)`, where
                // the deinitializer of the guard decrements that global variable. The `load` has
                // no side effects, but it has to run after the deinitializer.
                if (isFollowedByInst &&
                    canReleaseRunUserCode(m_ownershipContext, inst->getOperand(0)->getDataType()))
                    return nullptr;
                return inst;
            }
            if (isDebugInfoInst(inst))
                continue;
            if (inst->mightHaveSideEffects())
                return nullptr;
            isFollowedByInst = true;
        }
        return nullptr;
    }

    /// Replace the trailing releases of the predecessors of `join` with one release at the start
    /// of `join`, if they all release the same value, and return whether that was done. The
    /// conditions are listed under "Merging the releases on the edges into a join" at the top of
    /// this file.
    bool mergeReleasesIntoJoin(IRBlock* join, IRDominatorTree* dominatorTree)
    {
        IRInst* value = nullptr;
        List<IRInst*> releases;
        for (auto predecessor : join->getPredecessors())
        {
            // A back edge enters `join`; a release at the end of a loop iteration stays there.
            if (dominatorTree->dominates(join, predecessor))
                return false;
            // A release in a block with several successors also runs on the paths that do not
            // lead to `join`.
            if (!as<IRUnconditionalBranch>(predecessor->getTerminator()))
                return false;
            auto release = findTrailingRelease(predecessor);
            if (!release)
                return false;
            if (!value)
                value = release->getOperand(0);
            else if (release->getOperand(0) != value)
                return false;
            releases.add(release);
        }
        if (releases.getCount() < 2)
            return false;
        if (auto definingBlock = as<IRBlock>(value->getParent()))
        {
            if (!dominatorTree->properlyDominates(definingBlock, join))
                return false;
        }

        releases[0]->insertBefore(join->getFirstOrdinaryInst());
        for (Index i = 1; i < releases.getCount(); i++)
            releases[i]->removeAndDeallocate();
        return true;
    }

    /// Merge the releases on the edges into every join of `code`, and return whether anything
    /// changed.
    ///
    /// One merge can enable another: the releases of several values move one value at a time,
    /// last release first, and a merged release can become the trailing release of its block.
    /// We therefore repeat until nothing changes.
    bool mergeReleasesAtJoins(IRGlobalValueWithCode* code)
    {
        auto dominatorTree = computeDominatorTree(code);
        bool changed = false;
        for (bool changedInRound = true; changedInRound;)
        {
            changedInRound = false;
            for (auto block : code->getBlocks())
                changedInRound |= mergeReleasesIntoJoin(block, dominatorTree);
            changed |= changedInRound;
        }
        return changed;
    }

    /// Return whether `code` contains a `retain` or a `release`. Code without either has nothing
    /// to fold, which is the case for every function that does not handle class instances.
    static bool hasReferenceCounting(IRGlobalValueWithCode* code)
    {
        for (auto block : code->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (inst->getOp() == kIROp_Retain || inst->getOp() == kIROp_Release)
                    return true;
            }
        }
        return false;
    }

    bool processCode(IRGlobalValueWithCode* code)
    {
        if (!hasReferenceCounting(code))
            return false;

        m_variableEscapes.clear();
        bool changed = false;
        for (auto block : code->getBlocks())
            changed |= foldRetainReleaseInBlock(block);
        changed |= mergeReleasesAtJoins(code);
        return changed;
    }

    // What the ownership passes have found out about types; see `ExplicitOwnershipContext`.
    ExplicitOwnershipContext& m_ownershipContext;

    // Maps a local variable of the function being processed to whether its address escapes;
    // see `doesAddressEscape`.
    Dictionary<IRVar*, bool> m_variableEscapes;
};

} // namespace

bool foldRetainRelease(IRModule* module, ExplicitOwnershipContext& ownershipContext)
{
    FoldRetainReleaseContext context(ownershipContext);
    bool changed = false;
    for (auto inst : module->getGlobalInsts())
    {
        if (auto code = as<IRGlobalValueWithCode>(inst))
            changed |= context.processCode(code);
    }
    return changed;
}

} // namespace Slang
