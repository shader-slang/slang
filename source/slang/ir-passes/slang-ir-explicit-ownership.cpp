// slang-ir-explicit-ownership.cpp
//
// # Explicit ownership of class instances
//
// A class value is a reference to a heap object that lives until its last reference is gone.
// This file implements the pass that makes the counting of those references explicit, so that a
// back end executes `retain` and `release` instructions instead of deriving ownership itself.
// The conventions the pass follows (borrowed parameters, owned results, owned memory locations)
// are documented on `insertExplicitOwnership` in the header.
//
// The pass handles one function at a time and never needs information from another function,
// because the conventions fix what each side of a call does. For a function, it works in these
// steps, each of which is a section of this file or a part of `processFunction`:
//
// 1. Decide which types hold references, and how to visit every reference inside a value of
//    such a type ("Reference-holding types").
// 2. Classify every reference-holding value as borrowed or owned, and every use as a borrow or
//    a consumption ("Classification").
// 3. Find where each owned value and each variable stops being used, on every path through the
//    function ("Liveness").
// 4. Plan a `release` at each of those points, unless a consumer takes the reference there, and
//    a `retain` before every other consumer. The whole plan is computed on the original
//    control-flow graph and only then applied, so that inserting code for one value cannot
//    change the liveness of another ("Applying the plan").
//
// After all functions are processed, the pass generates a destroy function for each class,
// which releases the references an instance holds and frees it ("Destroy functions").
//
#include "slang-ir-explicit-ownership.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
namespace
{

/// Describes how an instruction treats one operand that holds references.
enum class OperandOwnership
{
    /// The instruction reads the value and does not keep it, as a call argument does.
    Borrow,
    /// The instruction takes over the references the value holds, as a store, a return, a branch
    /// argument, or an aggregate constructor does.
    Consume,
};

/// Describes how an instruction that produces a reference-holding value relates to the
/// references in its result.
enum class ProducerKind
{
    /// The result holds references of its own, such as the result of `allocObj` or of a call.
    Owned,
    /// The result reads references that something else holds, such as a `load` from memory or a
    /// `get_field` of an aggregate. The pass retains such a result right after it is produced, so
    /// it becomes an owned value that later stores to the same memory cannot invalidate.
    Projection,
};

/// One position where a tracked value or variable stops being used on some path.
///
/// Consider `x` defined before `ifElse(c, %t, %f, %m)` and used only in `%t`: `x` dies after its
/// last use in `%t`, and along the edge to `%f`, where nothing uses it.
struct DeathPoint
{
    /// The value dies after this instruction, which is its last user in that block, or the value
    /// itself when nothing in its defining block uses it. Null for a death along an edge.
    IRInst* after = nullptr;
    /// The value dies along the control-flow edge that this use of a block represents.
    IRUse* edgeUse = nullptr;
};

/// The actions the pass applies along one control-flow edge, collected so that values dying on
/// the same edge share one inserted block.
struct EdgeReleases
{
    IRUse* edgeUse = nullptr;
    List<IRInst*> values;
    List<IRVar*> variables;
};

struct ExplicitOwnershipContext
{
    explicit ExplicitOwnershipContext(IRModule* module)
        : m_module(module)
    {
    }

    // ## Reference-holding types

    /// Return whether a value of `type` is itself one counted reference.
    static bool isReferenceType(IRInst* type) { return as<IRClassType>(type) != nullptr; }

    /// Return whether a value of `type` holds at least one counted reference, either because it is
    /// a reference or because it is an aggregate with a reference-holding element. For example,
    /// `struct Holder { Node node; int count; }` holds one reference, and `Node[4]` holds four.
    bool containsReference(IRInst* type)
    {
        if (!type)
            return false;
        if (auto cached = m_containsReferenceCache.tryGetValue(type))
            return *cached;

        bool result = false;
        switch (type->getOp())
        {
        case kIROp_ClassType:
            result = true;
            break;
        case kIROp_StructType:
            for (auto field : cast<IRStructType>(type)->getFields())
            {
                if (containsReference(field->getFieldType()))
                {
                    result = true;
                    break;
                }
            }
            break;
        case kIROp_ArrayType:
            result = containsReference(cast<IRArrayType>(type)->getElementType());
            break;
        case kIROp_TupleType:
            for (UInt i = 0; i < type->getOperandCount(); i++)
            {
                if (containsReference(type->getOperand(i)))
                {
                    result = true;
                    break;
                }
            }
            break;
        case kIROp_AttributedType:
            result = containsReference(cast<IRAttributedType>(type)->getBaseType());
            break;
        default:
            break;
        }
        m_containsReferenceCache[type] = result;
        return result;
    }

    /// Emit `op` (`retain` or `release`) for every reference that `value` holds.
    ///
    /// A reference gets one instruction. A struct or tuple is visited field by field, so
    /// releasing a `Holder` releases its `node` field. An array is visited by a generated helper
    /// function with a loop, so arrays of any length need one call at the use site.
    void emitForEachReference(IRBuilder& builder, IROp op, IRInst* value)
    {
        auto type = unwrapAttributedType(value->getDataType());
        if (isReferenceType(type))
        {
            builder.emitIntrinsicInst(builder.getVoidType(), op, 1, &value);
            return;
        }
        if (!containsReference(type))
            return;

        switch (type->getOp())
        {
        case kIROp_StructType:
            for (auto field : cast<IRStructType>(type)->getFields())
            {
                auto fieldType = field->getFieldType();
                if (!containsReference(fieldType))
                    continue;
                emitForEachReference(
                    builder,
                    op,
                    builder.emitFieldExtract(fieldType, value, field->getKey()));
            }
            return;
        case kIROp_ArrayType:
            {
                auto helper = getArrayHelper(op, cast<IRArrayType>(type));
                builder.emitCallInst(builder.getVoidType(), helper, 1, &value);
                return;
            }
        case kIROp_TupleType:
            for (UInt i = 0; i < type->getOperandCount(); i++)
            {
                auto elementType = (IRType*)type->getOperand(i);
                if (!containsReference(elementType))
                    continue;
                emitForEachReference(
                    builder,
                    op,
                    builder.emitGetTupleElement(elementType, value, i));
            }
            return;
        default:
            SLANG_UNEXPECTED("reference-holding type without a known layout");
        }
    }

    /// Return a function that applies `op` to every reference in an array of type `arrayType`.
    ///
    /// For example, releasing a `Node[64]` calls a helper whose loop releases each element. One
    /// helper per operation and array type is created on demand.
    IRFunc* getArrayHelper(IROp op, IRArrayType* arrayType)
    {
        auto& helpers = op == kIROp_Retain ? m_retainArrayHelpers : m_releaseArrayHelpers;
        if (auto helper = helpers.tryGetValue(arrayType))
            return *helper;

        // Arrays that hold references have a known element count after specialization.
        auto elementCount = as<IRIntLit>(arrayType->getElementCount());
        SLANG_RELEASE_ASSERT(elementCount);

        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        IRType* paramType = arrayType;
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(1, &paramType, builder.getVoidType()));
        builder.addNameHintDecoration(
            func,
            op == kIROp_Retain ? UnownedStringSlice("_retainArrayReferences")
                               : UnownedStringSlice("_releaseArrayReferences"));
        builder.setInsertInto(func);
        builder.emitBlock();
        auto array = builder.emitParam(paramType);

        // The loop counter lives in a variable rather than a block parameter, because a target
        // may run this pass after `eliminatePhis`, when its emitter expects no block parameters.
        auto intType = builder.getIntType();
        auto counter = builder.emitVar(intType);
        builder.emitStore(counter, builder.getIntValue(intType, 0));

        auto headerBlock = builder.createBlock();
        auto bodyBlock = builder.createBlock();
        auto exitBlock = builder.createBlock();
        auto continueBlock = builder.createBlock();
        auto breakBlock = builder.createBlock();
        builder.emitLoop(headerBlock, breakBlock, continueBlock);

        headerBlock->insertAtEnd(func);
        builder.setInsertInto(headerBlock);
        auto inRange = builder.emitLess(
            builder.emitLoad(counter),
            builder.getIntValue(intType, elementCount->getValue()));
        builder.emitIfElse(inRange, bodyBlock, exitBlock, exitBlock);

        bodyBlock->insertAtEnd(func);
        builder.setInsertInto(bodyBlock);
        emitForEachReference(
            builder,
            op,
            builder.emitElementExtract(array, builder.emitLoad(counter)));
        builder.emitBranch(continueBlock);

        exitBlock->insertAtEnd(func);
        builder.setInsertInto(exitBlock);
        builder.emitBranch(breakBlock);

        breakBlock->insertAtEnd(func);
        builder.setInsertInto(breakBlock);
        builder.emitReturn();

        continueBlock->insertAtEnd(func);
        builder.setInsertInto(continueBlock);
        builder.emitStore(
            counter,
            builder.emitAdd(intType, builder.emitLoad(counter), builder.getIntValue(intType, 1)));
        builder.emitBranch(headerBlock);

        helpers[arrayType] = func;
        return func;
    }

    /// Return the value that a reference-holding variable starts out with, and that an undefined
    /// reference-holding value is defined to be: null for a reference, and an aggregate of nulls
    /// for an aggregate.
    IRInst* emitNullValue(IRBuilder& builder, IRType* type)
    {
        auto valueType = unwrapAttributedType(type);
        if (isReferenceType(valueType))
            return builder.getNullPtrValue(type);
        if (!containsReference(valueType))
            return builder.emitDefaultConstruct(type);

        switch (valueType->getOp())
        {
        case kIROp_StructType:
            {
                List<IRInst*> fieldValues;
                for (auto field : cast<IRStructType>(valueType)->getFields())
                    fieldValues.add(emitNullValue(builder, field->getFieldType()));
                return builder.emitMakeStruct(type, fieldValues);
            }
        case kIROp_ArrayType:
            {
                auto arrayType = cast<IRArrayType>(valueType);
                return builder.emitMakeArrayFromElement(
                    type,
                    emitNullValue(builder, arrayType->getElementType()));
            }
        case kIROp_TupleType:
            {
                List<IRInst*> elementValues;
                for (UInt i = 0; i < valueType->getOperandCount(); i++)
                    elementValues.add(emitNullValue(builder, (IRType*)valueType->getOperand(i)));
                return builder.emitMakeTuple(type, elementValues);
            }
        default:
            SLANG_UNEXPECTED("reference-holding type without a known layout");
        }
    }

    // ## Destroy functions

    /// Create the function that destroys an instance of `classType` once its last reference is
    /// released, and record it on the class with an `ObjectDestroyFunctionDecoration`.
    ///
    /// Consider `class Node { int value; Node next; }`: the destroy function releases `next`
    /// and then frees the instance with `freeObject`. Releasing `next` may destroy the next node
    /// in turn; each back end decides how deep such nested destruction may go before it defers
    /// objects to a worklist.
    void generateDestroyFunction(IRClassType* classType)
    {
        if (classType->findDecoration<IRObjectDestroyFunctionDecoration>())
            return;

        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        IRType* paramType = classType;
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(1, &paramType, builder.getVoidType()));
        if (auto nameHint = classType->findDecoration<IRNameHintDecoration>())
        {
            builder.addNameHintDecoration(
                func,
                (String(nameHint->getName()) + ".$destroy").getUnownedSlice());
        }
        builder.setInsertInto(func);
        builder.emitBlock();
        auto object = builder.emitParam(paramType);
        for (auto field : classType->getFields())
        {
            auto fieldType = field->getFieldType();
            if (!containsReference(fieldType))
                continue;
            // The fields of an object are addressed through the reference to it.
            auto fieldAddress = builder.emitFieldAddress(object, field->getKey());
            emitForEachReference(builder, kIROp_Release, builder.emitLoad(fieldAddress));
        }
        builder.emitFreeObject(object);
        builder.emitReturn();

        builder.addObjectDestroyFunctionDecoration(classType, func);
    }

    // ## Classification

    /// Classify an instruction that produces a reference-holding value. Every other producer is
    /// out of contract and reported loudly, so that a new instruction kind cannot silently skip
    /// reference counting.
    static ProducerKind classifyProducer(IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_AllocObj:
        case kIROp_Call:
        case kIROp_MakeStruct:
        case kIROp_MakeArray:
        case kIROp_MakeTuple:
        case kIROp_UpdateElement:
        case kIROp_DefaultConstruct:
            return ProducerKind::Owned;

        case kIROp_Load:
        case kIROp_FieldExtract:
        case kIROp_GetElement:
        case kIROp_GetTupleElement:
        case kIROp_Select:
        case kIROp_MakeArrayFromElement:
        case kIROp_GetValueFromBoundInterface:
            return ProducerKind::Projection;

        default:
            SLANG_UNEXPECTED(
                (String("explicit ownership: unhandled producer of a counted reference: ") +
                 getIROpInfo(inst->getOp()).name)
                    .getBuffer());
        }
    }

    /// Return how `use` treats the references its operand holds.
    static OperandOwnership getOperandOwnership(IRUse* use)
    {
        auto user = use->getUser();
        switch (user->getOp())
        {
        case kIROp_Store:
            return use == user->getOperands() + 1 ? OperandOwnership::Consume
                                                  : OperandOwnership::Borrow;
        case kIROp_Return:
        case kIROp_MakeStruct:
        case kIROp_MakeArray:
        case kIROp_MakeTuple:
        case kIROp_UpdateElement:
        case kIROp_UnconditionalBranch:
        case kIROp_Loop:
            // A tracked value is never a block, so a use by a branch is a block argument.
            return OperandOwnership::Consume;
        default:
            return OperandOwnership::Borrow;
        }
    }

    // ## Liveness

    /// Return whether `inst` computes an address inside the storage that its first operand
    /// refers to, so that uses of `inst` keep that storage, or the object holding it, alive.
    static bool isAddressProjection(IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_FieldAddress:
        case kIROp_GetElementPtr:
        case kIROp_GetOffsetPtr:
            return true;
        default:
            return false;
        }
    }

    /// Collect the instructions that use `value` directly or through addresses derived from it.
    void collectUsers(IRInst* value, HashSet<IRInst*>& users)
    {
        for (auto use = value->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (!as<IRBlock>(user->getParent()))
                continue;
            if (!users.add(user))
                continue;
            if (isAddressProjection(user) && user->getOperand(0) == value)
                collectUsers(user, users);
        }
    }

    /// Compute where `value`, defined in `defBlock` and used by `users`, stops being used.
    ///
    /// We compute the blocks where the value is live on entry by walking backward from its uses.
    /// A live block whose successors all lack the value is where the value dies, after its last
    /// use; a live block with some live and some dead successors passes the value only along the
    /// live edges, so it dies along each of the others.
    void computeDeathPoints(
        IRGlobalValueWithCode* func,
        IRInst* value,
        IRBlock* defBlock,
        HashSet<IRInst*> const& users,
        List<DeathPoint>& outDeathPoints)
    {
        HashSet<IRBlock*> liveIn;
        List<IRBlock*> worklist;
        for (auto user : users)
        {
            auto block = as<IRBlock>(user->getParent());
            if (block != defBlock && liveIn.add(block))
                worklist.add(block);
        }
        while (worklist.getCount())
        {
            auto block = worklist.getLast();
            worklist.removeLast();
            for (auto pred : block->getPredecessors())
            {
                if (pred != defBlock && liveIn.add(pred))
                    worklist.add(pred);
            }
        }

        // We visit blocks in function order so that the inserted code is deterministic.
        for (auto block : func->getBlocks())
        {
            if (block != defBlock && !liveIn.contains(block))
                continue;

            bool hasLiveSuccessor = false;
            bool hasDeadSuccessor = false;
            for (auto succ : block->getSuccessors())
            {
                if (liveIn.contains(succ))
                    hasLiveSuccessor = true;
                else
                    hasDeadSuccessor = true;
            }

            if (!hasLiveSuccessor)
            {
                IRInst* lastUser = nullptr;
                for (auto inst = block->getLastInst(); inst; inst = inst->getPrevInst())
                {
                    if (users.contains(inst))
                    {
                        lastUser = inst;
                        break;
                    }
                }
                if (!lastUser)
                {
                    // Only the defining block can be live without a use: the value is unused.
                    SLANG_ASSERT(block == defBlock);
                    lastUser = value;
                }
                outDeathPoints.add(DeathPoint{lastUser, nullptr});
            }
            else if (hasDeadSuccessor)
            {
                auto successors = block->getSuccessors();
                for (auto iter = successors.begin(); iter != successors.end(); ++iter)
                {
                    if (!liveIn.contains(*iter))
                        outDeathPoints.add(DeathPoint{nullptr, iter.getEdge().getUse()});
                }
            }
        }
    }

    /// Return how many operands of `user` consume `value`.
    static Index countConsumingUses(IRInst* user, IRInst* value)
    {
        Index count = 0;
        for (UInt i = 0; i < user->getOperandCount(); i++)
        {
            auto use = user->getOperands() + i;
            if (use->get() == value && getOperandOwnership(use) == OperandOwnership::Consume)
                count++;
        }
        return count;
    }

    // ## Applying the plan

    /// Emit `count` retains of `value` before `user`.
    void emitRetainsBefore(IRInst* user, IRInst* value, Index count)
    {
        IRBuilder builder(m_module);
        builder.setInsertBefore(user);
        for (Index i = 0; i < count; i++)
            emitForEachReference(builder, kIROp_Retain, value);
    }

    /// Position `builder` after `inst` and after any retains the pass inserted right after it.
    ///
    /// Consider `%next = get_field(%cur, next)` as the last use of `%cur`. The pass retains
    /// `%next` right after the `get_field`, and `%cur` must stay alive until that retain has run:
    /// releasing `%cur` first could destroy the node and the object `%next` refers to.
    void setInsertAfterRetainsOf(IRBuilder& builder, IRInst* inst)
    {
        if (auto lastRetain = m_lastRetainAfter.tryGetValue(inst))
            inst = *lastRetain;
        setInsertAfterOrdinaryInst(&builder, inst);
    }

    /// Emit a release of the references `value` holds right after `inst`.
    void emitReleaseAfter(IRInst* inst, IRInst* value)
    {
        IRBuilder builder(m_module);
        setInsertAfterRetainsOf(builder, inst);
        emitForEachReference(builder, kIROp_Release, value);
    }

    /// Add the instructions after `before` up to and excluding `end` in the block of `end` to
    /// `outInsts`. If `before` is null, start at the beginning of the block.
    static void collectInstsBetween(IRInst* before, IRInst* end, HashSet<IRInst*>& outInsts)
    {
        auto inst =
            before ? before->getNextInst() : cast<IRBlock>(end->getParent())->getFirstInst();
        for (; inst && inst != end; inst = inst->getNextInst())
            outInsts.add(inst);
    }

    /// Emit a release of the references that `variable` currently holds at the builder's
    /// insertion point.
    void emitReleaseContents(IRBuilder& builder, IRVar* variable)
    {
        auto contents = builder.emitLoad(variable);
        emitForEachReference(builder, kIROp_Release, contents);
    }

    /// Return a builder positioned for code that runs only along the edge `edgeUse` represents.
    ///
    /// If the successor has no other incoming edge, the code goes at its start. Otherwise we
    /// insert a block along the edge, so the code does not run on the other paths into the
    /// successor.
    IRBuilder getBuilderForEdge(IRUse* edgeUse)
    {
        auto successor = cast<IRBlock>(edgeUse->get());
        IRBuilder builder(m_module);

        Index predecessorEdgeCount = 0;
        for (auto pred : successor->getPredecessors())
        {
            SLANG_UNUSED(pred);
            predecessorEdgeCount++;
        }
        if (predecessorEdgeCount == 1)
        {
            builder.setInsertBefore(successor->getFirstOrdinaryInst());
            return builder;
        }

        // The edge leads to the inserted block afterwards, and that block holds only the branch
        // to the successor.
        IRBuilder::insertBlockAlongEdge(m_module, IREdge(edgeUse));
        auto edgeBlock = cast<IRBlock>(edgeUse->get());
        builder.setInsertBefore(edgeBlock->getTerminator());
        return builder;
    }

    void processFunction(IRFunc* func)
    {
        IRBuilder builder(m_module);
        HashSet<IRInst*> insertedInsts;

        // A variable that SSA construction promoted may be read before any write, as `undefined`
        // or `poison`. A counted reference must be safe to release, so we define such a read to
        // produce the value a variable starts out with: null.
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                for (UInt i = 0; i < inst->getOperandCount(); i++)
                {
                    auto operand = inst->getOperand(i);
                    if (!as<IRUndefined>(operand) || !containsReference(operand->getDataType()))
                        continue;
                    auto anchor = isUndefinedInBlock(operand) ? operand : inst;
                    auto before = anchor->getPrevInst();
                    builder.setInsertBefore(anchor);
                    auto nullValue = emitNullValue(builder, operand->getDataType());
                    collectInstsBetween(before, anchor, insertedInsts);
                    inst->setOperand(i, nullValue);
                    if (isUndefinedInBlock(operand) && !operand->hasUses())
                        operand->removeAndDeallocate();
                }
            }
        }

        // Every reference-holding variable starts out null, so that each store can release the
        // value it overwrites.
        List<IRVar*> variables;
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                auto variable = as<IRVar>(inst);
                if (!variable || !containsReference(variable->getDataType()->getValueType()))
                    continue;
                variables.add(variable);
                builder.setInsertAfter(variable);
                auto nullValue = emitNullValue(builder, variable->getDataType()->getValueType());
                auto initStore = builder.emitStore(variable, nullValue);
                collectInstsBetween(variable, initStore, insertedInsts);
                insertedInsts.add(initStore);
            }
        }

        // Classify the reference-holding SSA values. Parameters of the entry block are borrowed
        // from the caller; every other value holds references of its own, and a projection
        // retains what it reads to get them.
        List<IRInst*> borrowedValues;
        List<IRInst*> ownedValues;
        List<IRInst*> stores;
        List<IRInst*> elementUpdates;
        auto entryBlock = func->getFirstBlock();
        for (auto block : func->getBlocks())
        {
            List<IRInst*> insts;
            for (auto inst : block->getChildren())
                insts.add(inst);

            for (auto inst : insts)
            {
                if (insertedInsts.contains(inst))
                    continue;
                if (auto store = as<IRStore>(inst))
                {
                    if (containsReference(store->getVal()->getDataType()))
                        stores.add(store);
                    continue;
                }
                if (!containsReference(inst->getDataType()))
                    continue;
                if (as<IRParam>(inst))
                {
                    (block == entryBlock ? borrowedValues : ownedValues).add(inst);
                    continue;
                }
                if (as<IRVar>(inst))
                    continue;

                if (inst->getOp() == kIROp_UpdateElement)
                    elementUpdates.add(inst);

                switch (classifyProducer(inst))
                {
                case ProducerKind::Owned:
                    ownedValues.add(inst);
                    break;
                case ProducerKind::Projection:
                    if (inst->hasUses())
                    {
                        auto next = inst->getNextInst();
                        setInsertAfterOrdinaryInst(&builder, inst);
                        emitForEachReference(builder, kIROp_Retain, inst);
                        m_lastRetainAfter[inst] = next->getPrevInst();
                        ownedValues.add(inst);
                    }
                    break;
                }
            }
        }

        // Plan every release before changing any control flow, so that each value's liveness
        // is computed on the original CFG and values dying along the same edge share a block.
        struct PlannedRelease
        {
            IRInst* after;
            IRInst* value;
        };
        struct PlannedRetain
        {
            IRInst* before;
            IRInst* value;
            Index count;
        };
        List<PlannedRelease> releases;
        List<PlannedRelease> variableReleases;
        List<PlannedRetain> retains;
        List<EdgeReleases> edgeReleases;
        Dictionary<IRUse*, Index> edgeReleaseIndices;
        auto getEdgeReleases = [&](IRUse* edgeUse) -> EdgeReleases&
        {
            Index index = 0;
            if (!edgeReleaseIndices.tryGetValue(edgeUse, index))
            {
                index = edgeReleases.getCount();
                edgeReleases.add(EdgeReleases{edgeUse, {}, {}});
                edgeReleaseIndices[edgeUse] = index;
            }
            return edgeReleases[index];
        };

        // A borrowed value is never released here, so every consumer gets its own retain.
        for (auto value : borrowedValues)
        {
            HashSet<IRInst*> users;
            collectUsers(value, users);
            for (auto user : users)
            {
                if (auto count = countConsumingUses(user, value))
                    retains.add(PlannedRetain{user, value, count});
            }
        }

        // An owned value is released where it dies, unless its last use there consumes it, in
        // which case the consumer takes over its references. Every other consumer gets a retain.
        for (auto value : ownedValues)
        {
            HashSet<IRInst*> users;
            collectUsers(value, users);
            auto defBlock = cast<IRBlock>(value->getParent());

            List<DeathPoint> deathPoints;
            computeDeathPoints(func, value, defBlock, users, deathPoints);

            HashSet<IRInst*> consumingDeathPoints;
            for (auto deathPoint : deathPoints)
            {
                if (deathPoint.edgeUse)
                {
                    getEdgeReleases(deathPoint.edgeUse).values.add(value);
                    continue;
                }
                auto consumingUses =
                    deathPoint.after == value ? 0 : countConsumingUses(deathPoint.after, value);
                if (consumingUses == 0)
                {
                    SLANG_ASSERT(!as<IRTerminatorInst>(deathPoint.after));
                    releases.add(PlannedRelease{deathPoint.after, value});
                    continue;
                }
                consumingDeathPoints.add(deathPoint.after);
                if (consumingUses > 1)
                    retains.add(PlannedRetain{deathPoint.after, value, consumingUses - 1});
            }

            for (auto user : users)
            {
                if (consumingDeathPoints.contains(user))
                    continue;
                if (auto count = countConsumingUses(user, value))
                    retains.add(PlannedRetain{user, value, count});
            }
        }

        // A variable releases what it holds once nothing uses its address any more.
        for (auto variable : variables)
        {
            HashSet<IRInst*> users;
            collectUsers(variable, users);
            List<DeathPoint> deathPoints;
            computeDeathPoints(
                func,
                variable,
                cast<IRBlock>(variable->getParent()),
                users,
                deathPoints);
            for (auto deathPoint : deathPoints)
            {
                if (deathPoint.edgeUse)
                {
                    getEdgeReleases(deathPoint.edgeUse).variables.add(variable);
                    continue;
                }
                SLANG_ASSERT(!as<IRTerminatorInst>(deathPoint.after));
                variableReleases.add(PlannedRelease{deathPoint.after, variable});
            }
        }

        // Apply the plan. Positions are relative to instructions that already exist, so the
        // order of application does not matter.
        for (auto retain : retains)
            emitRetainsBefore(retain.before, retain.value, retain.count);
        for (auto release : releases)
            emitReleaseAfter(release.after, release.value);
        for (auto release : variableReleases)
        {
            setInsertAfterRetainsOf(builder, release.after);
            emitReleaseContents(builder, cast<IRVar>(release.value));
        }
        for (auto& edge : edgeReleases)
        {
            auto edgeBuilder = getBuilderForEdge(edge.edgeUse);
            for (auto value : edge.values)
                emitForEachReference(edgeBuilder, kIROp_Release, value);
            for (auto variable : edge.variables)
                emitReleaseContents(edgeBuilder, variable);
        }

        // A store overwrites the references at its destination, so it releases them once the
        // new value is in place. Releasing after the store keeps `x = x` correct.
        for (auto inst : stores)
        {
            auto store = cast<IRStore>(inst);
            builder.setInsertBefore(store);
            auto oldValue = builder.emitLoad(store->getPtr());
            builder.setInsertAfter(store);
            emitForEachReference(builder, kIROp_Release, oldValue);
        }

        // `updateElement` builds a new aggregate from the old one with one element replaced. The
        // new aggregate takes over the old one's references except the replaced element's, which
        // nothing holds any more.
        for (auto inst : elementUpdates)
        {
            auto update = cast<IRUpdateElement>(inst);
            auto replacedType = update->getElementValue()->getDataType();
            if (!containsReference(replacedType))
                continue;
            builder.setInsertBefore(update);
            auto accessChain = update->getAccessChain();
            auto replaced =
                builder.emitElementExtract(update->getOldValue(), accessChain.getArrayView());
            emitForEachReference(builder, kIROp_Release, replaced);
        }
    }

    static bool isUndefinedInBlock(IRInst* inst)
    {
        return as<IRBlock>(inst->getParent()) != nullptr;
    }

    void processModule()
    {
        List<IRClassType*> classTypes;
        List<IRFunc*> funcs;
        for (auto inst : m_module->getGlobalInsts())
        {
            if (auto classType = as<IRClassType>(inst))
                classTypes.add(classType);
            else if (auto func = as<IRFunc>(inst))
            {
                if (func->getFirstBlock())
                    funcs.add(func);
            }
        }
        if (classTypes.getCount() == 0)
            return;

        for (auto func : funcs)
            processFunction(func);

        // The destroy functions and array helpers are created after the user functions are
        // processed: their parameters are the dying object or a borrowed array, and they already
        // contain exactly the reference operations they need.
        for (auto classType : classTypes)
            generateDestroyFunction(classType);
    }

    IRModule* m_module;
    Dictionary<IRInst*, bool> m_containsReferenceCache;
    Dictionary<IRInst*, IRFunc*> m_retainArrayHelpers;
    Dictionary<IRInst*, IRFunc*> m_releaseArrayHelpers;
    // Maps a projection to the last instruction of the retains inserted right after it.
    Dictionary<IRInst*, IRInst*> m_lastRetainAfter;
};

} // namespace

void insertExplicitOwnership(IRModule* module)
{
    ExplicitOwnershipContext context(module);
    context.processModule();
}

} // namespace Slang
