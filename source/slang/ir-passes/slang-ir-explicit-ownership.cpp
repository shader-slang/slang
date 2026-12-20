// slang-ir-explicit-ownership.cpp
//
// # Explicit ownership of class instances
//
// A class value is a reference to a heap object that lives until its last reference is gone.
// This file implements the pass that makes the counting of those references explicit, so that a
// back end executes `retain` and `release` instructions instead of deriving ownership itself.
// The ownership rules the pass follows (borrowed and owned values, borrowing and acquiring uses,
// and owned memory locations) are documented at the top of the header.
//
// The pass handles one function at a time and never needs information from another function,
// because the conventions fix what each side of a call does. The initializer of a global variable
// is handled like a function that returns the initial value. `processFunction` is the body of
// the pass; the comment at the start of its body lists the steps and shows them on an example.
// The sections of this file provide what those steps need:
//
// * "References without a value" makes every reference that the IR leaves undefined the null
//   reference, so that the steps only meet references that are safe to retain and to release.
// * "Classification" decides whether a reference-holding value is borrowed or owned, and
//   whether a use borrows the value or acquires it.
// * "Liveness" finds where an owned value or a variable stops being used, on every path through
//   the function.
// * "Applying the plan" inserts the `retain` and `release` instructions.
// * "Destroy functions" completes the function that the front end generates for each class,
//   which is processed like any other function: the fields of an object are released before the
//   object is freed. It also generates the destroy function of each array object type, which
//   has no declaration that the front end could generate one for, and names it in the
//   allocations of that type.
// * "Lifetimes of local variables" decides which of the `keepAliveUntilHere` markers that
//   lowering emitted for local variables extend the lifetime of a value.
// * "Lifetimes of temporaries" gives the temp scopes that lowering emitted for full
//   expressions their storage. It runs as a pass of its own, `materializeTempScopes`, long
//   before the rest, and leaves variables and markers that the other sections handle.
//
// The pass counts the references of a value as a whole. It emits one `retain` or `release` for
// a value of any reference-holding type, such as a struct with a class-typed field, and
// `expandAggregateOps` later replaces an instruction on an aggregate with one instruction for
// each reference in it.
//
// The pass uses only what the SSA form of one function shows locally. Removing the retains and
// releases that need knowledge about aliases or side effects to be proven redundant is the job
// of `foldRetainRelease`, which runs right after this pass.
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
    /// The instruction keeps the references the value holds, as a store, a return, a branch
    /// argument, or an aggregate constructor does, so it needs a reference of its own.
    Acquire,
};

/// Describes how an instruction that produces a reference-holding value relates to the
/// references in its result.
enum class ProducerKind
{
    /// The result holds references of its own, such as the result of `allocObj` or of a call.
    Owned,
    /// The result reads references that something else holds and has no ownership of its own,
    /// such as a `load` from memory or a `get_field` of an aggregate.
    Borrowed,
};

/// One position where a tracked value or variable stops being used on some path; see
/// `computeDeathPoints`.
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

/// The instructions that use one value or variable, in the order they were found and without
/// duplicates.
struct UserList
{
    List<IRInst*> list;
    HashSet<IRInst*> set;

    bool add(IRInst* user)
    {
        if (!set.add(user))
            return false;
        list.add(user);
        return true;
    }
};

/// Makes the null reference the value that `IRBuilder::emitDefaultConstruct` gives a counted
/// reference that the builder has no default value for, so that every reference in a value it
/// builds is null.
struct NullReferencePolicy : DefaultConstructLeafPolicy
{
    explicit NullReferencePolicy(ExplicitOwnershipContext& context)
        : m_context(context)
    {
    }

    IRInst* emitLeafValue(IRBuilder& builder, IRType* type) const override
    {
        if (isCountedReferenceType(unwrapAttributedType(type)))
            return builder.getNullPtrValue(type);

        // The builder also asks about every other type it has no default value for, such as
        // an array without a known element count. It would leave a reference in a value of
        // such a type undefined, so none of them may hold one.
        SLANG_RELEASE_ASSERT(!holdsCountedReferences(m_context, type));
        return nullptr;
    }

    // What the pass has found out about types; see `ExplicitOwnershipContext`.
    ExplicitOwnershipContext& m_context;
};

/// Remove `keepAlive`, a `keepAliveUntilHere` or `keepPinnedUntilHere` marker, together with the
/// `load` that reads a variable only for the marker.
void removeKeepAliveMarker(IRInst* keepAlive)
{
    auto value = keepAlive->getOperand(0);
    keepAlive->removeAndDeallocate();

    // The marker of a variable that stays in memory reads the variable. The `load` is a use of
    // the variable like any other, so it goes away together with the marker.
    if (as<IRLoad>(value) && !value->hasUses())
        value->removeAndDeallocate();
}

/// Return the markers of `func` whose opcode is `markerOp`, which is `keepAliveUntilHere` or
/// `keepPinnedUntilHere`.
List<IRInst*> collectKeepAliveMarkers(IRGlobalValueWithCode* func, IROp markerOp)
{
    List<IRInst*> keepAlives;
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() == markerOp)
                keepAlives.add(inst);
        }
    }
    return keepAlives;
}

/// Remove the `keepAliveUntilHere` and `keepPinnedUntilHere` markers and the holds, pins and ends
/// of temp scopes among the descendants of `parent`, and add the `beginTempScope` instructions
/// there to `scopes`.
void removeLifetimeMarkersIn(IRInst* parent, List<IRInst*>& scopes)
{
    IRInst* next = nullptr;
    for (auto child = parent->getFirstChild(); child; child = next)
    {
        next = child->getNextInst();
        switch (child->getOp())
        {
        case kIROp_KeepAliveUntilHere:
        case kIROp_KeepPinnedUntilHere:
            removeKeepAliveMarker(child);
            break;
        case kIROp_HoldLifetimeInTempScope:
        case kIROp_PinInTempScope:
        case kIROp_EndTempScope:
            child->removeAndDeallocate();
            break;
        case kIROp_BeginTempScope:
            // The holds and the end of the scope use this instruction and come after it.
            scopes.add(child);
            break;
        default:
            removeLifetimeMarkersIn(child, scopes);
            break;
        }
    }
}

/// The instructions of one temp scope of a function, each list in the order of the function.
/// `holds` has the `holdLifetimeInTempScope` and the `pinInTempScope` instructions of the scope.
struct TempScopeInsts
{
    IRInst* begin = nullptr;
    List<IRInst*> holds;
    List<IRInst*> ends;
};

/// The variables that keep the references of one hold or pin of a temp scope.
struct TempScopeSlots
{
    List<IRVar*> slots;
    /// The opcode of the marker that keeps a slot in use until the scope ends:
    /// `keepAliveUntilHere` for a hold and `keepPinnedUntilHere` for a pin.
    IROp markerOp = kIROp_KeepAliveUntilHere;
};

/// Implements `insertExplicitOwnership`: plans and inserts the `retain` and `release`
/// instructions of one function at a time. The answers about types live in the shared
/// `ExplicitOwnershipContext`, and the remaining state describes the function in progress.
struct ExplicitOwnershipPass
{
    ExplicitOwnershipPass(IRModule* module, ExplicitOwnershipContext& context)
        : m_module(module), m_context(context), m_nullReferencePolicy(context)
    {
    }

    // ## Destroy functions

    /// Emit, before `freeObject`, a release of every reference that the fields of the freed
    /// object hold.
    void emitFieldReleasesBefore(IRInst* freeObject)
    {
        // The front end generates the destroy function of a class without the releases of the
        // fields, because only the specialized class tells which fields hold references.
        // Consider:
        //
        //     class Connection
        //     {
        //         Socket socket;
        //         Buffer buffer;
        //         __deinit { socket.close(); }
        //     }
        //
        //     func Connection.$destroy(%this : ClassRef(Connection))
        //     {
        //         beginDeinit(%this)
        //         call Connection.$deinit(%this)
        //         endDeinit(%this)
        //         freeObject(%this)
        //         return
        //     }
        //
        // `freeObject` ends the lifetime of the fields of the object, as the last use of a
        // variable ends the lifetime of the variable, so we release the references that the
        // fields hold in front of it:
        //
        //         endDeinit(%this)
        //         release(load(get_field_addr(%this, socket)))
        //         release(load(get_field_addr(%this, buffer)))
        //         freeObject(%this)
        //
        // The deinitializer has run by then, so it still finds a value in every field. The
        // fields are released in the order of their declarations. Releasing a field may
        // destroy the object it refers to in turn; each back end decides how deep such nested
        // destruction may go before it defers objects to a worklist.
        auto object = freeObject->getOperand(0);
        auto classDataType = getReferencedClassDataType(object->getDataType());
        SLANG_RELEASE_ASSERT(classDataType);

        IRBuilder builder(m_module);
        builder.setInsertBefore(freeObject);

        for (auto field : classDataType->getFields())
        {
            auto fieldType = field->getFieldType();
            if (!holdsCountedReferences(m_context, fieldType))
                continue;
            // The fields of an object are addressed through the reference to it.
            auto fieldAddress = builder.emitFieldAddress(object, field->getKey());
            builder.emitRelease(builder.emitLoad(fieldAddress));
        }
    }

    /// Return the function that destroys an array object of type `arrayType`, and create it on
    /// the first request: it releases the references in the elements and then frees the object.
    IRFunc* getOrCreateRuntimeArrayObjectDestroyFunc(IRRuntimeArrayObjectType* arrayType)
    {
        if (auto destroyFunc = m_runtimeArrayObjectDestroyFuncs.tryGetValue(arrayType))
            return *destroyFunc;

        // A class has a destroy function that the front end generates, and the pass completes
        // it with the releases of the fields (see `emitFieldReleasesBefore`). An array object
        // has no declaration that the front end could generate a function for, and only the
        // specialized element type tells whether an element holds references, so we generate
        // the whole function here, one for each array type. For `RuntimeArrayObject<Node>`,
        // where `Node` is a class, it is:
        //
        //     func _destroyRuntimeArrayObject(%array : RuntimeArrayObject<Node>)
        //     {
        //         for each %index below getRuntimeArrayObjectCount(%array):
        //             release(load(getRuntimeArrayObjectElementPtr(%array, %index)))
        //         freeObject(%array)
        //         return
        //     }
        //
        // The function needs no counting of its own, like the releases that
        // `emitFieldReleasesBefore` emits, and is not processed.
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        IRType* paramType = arrayType;
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(1, &paramType, builder.getVoidType()));
        builder.addNameHintDecoration(func, UnownedStringSlice("_destroyRuntimeArrayObject"));
        m_runtimeArrayObjectDestroyFuncs[arrayType] = func;

        builder.setInsertInto(func);
        builder.emitBlock();
        auto array = builder.emitParam(paramType);

        auto elementType = arrayType->getElementType();
        if (holdsCountedReferences(m_context, elementType))
        {
            // The loop counter lives in a variable rather than a block parameter;
            // `eliminatePhis` would turn a block parameter into the same variable.
            auto counterType = builder.getInt64Type();
            auto counter = builder.emitVar(counterType);
            builder.emitStore(counter, builder.getIntValue(counterType, 0));
            auto elementCount = builder.emitGetRuntimeArrayObjectCount(counterType, array);

            auto headerBlock = builder.createBlock();
            auto bodyBlock = builder.createBlock();
            auto exitBlock = builder.createBlock();
            auto continueBlock = builder.createBlock();
            auto breakBlock = builder.createBlock();
            builder.emitLoop(headerBlock, breakBlock, continueBlock);

            headerBlock->insertAtEnd(func);
            builder.setInsertInto(headerBlock);
            auto inRange = builder.emitLess(builder.emitLoad(counter), elementCount);
            builder.emitIfElse(inRange, bodyBlock, exitBlock, exitBlock);

            bodyBlock->insertAtEnd(func);
            builder.setInsertInto(bodyBlock);
            auto elementAddress =
                builder.emitGetRuntimeArrayObjectElementPtr(array, builder.emitLoad(counter));
            builder.emitRelease(builder.emitLoad(elementAddress));
            builder.emitBranch(continueBlock);

            exitBlock->insertAtEnd(func);
            builder.setInsertInto(exitBlock);
            builder.emitBranch(breakBlock);

            continueBlock->insertAtEnd(func);
            builder.setInsertInto(continueBlock);
            builder.emitStore(
                counter,
                builder.emitAdd(
                    counterType,
                    builder.emitLoad(counter),
                    builder.getIntValue(counterType, 1)));
            builder.emitBranch(headerBlock);

            breakBlock->insertAtEnd(func);
            builder.setInsertInto(breakBlock);
        }
        builder.emitFreeObject(array);
        builder.emitReturn();
        return func;
    }

    /// Give every `allocRuntimeArrayObject` of `func` the destroy function of the object that it
    /// allocates as its second operand.
    void augmentAllocRuntimeArrayObjectInstsWithArrayDestroyFunc(IRGlobalValueWithCode* func)
    {
        List<IRAllocRuntimeArrayObject*> allocations;
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (auto allocation = as<IRAllocRuntimeArrayObject>(inst))
                    allocations.add(allocation);
            }
        }

        IRBuilder builder(m_module);
        for (auto allocation : allocations)
        {
            // Lowering emits the instruction with the element count only, because the destroy
            // function depends on the specialized element type.
            SLANG_RELEASE_ASSERT(!allocation->getDestroyFunc());
            auto arrayType =
                cast<IRRuntimeArrayObjectType>(unwrapAttributedType(allocation->getDataType()));
            builder.setInsertBefore(allocation);
            auto augmentedAllocation = builder.emitAllocRuntimeArrayObject(
                allocation->getFullType(),
                allocation->getCount(),
                getOrCreateRuntimeArrayObjectDestroyFunc(arrayType));
            allocation->transferDecorationsTo(augmentedAllocation);
            allocation->replaceUsesWith(augmentedAllocation);
            allocation->removeAndDeallocate();
        }
    }

    // ## Lifetimes of local variables

    /// Remove the `keepAliveUntilHere` markers of `func` whose effect the program cannot observe:
    /// the ones that delay a release that runs no code of the program.
    void removeUnobservableKeepAliveMarkers(IRGlobalValueWithCode* func)
    {
        // Lowering marks where each local variable that holds a class reference goes out of
        // scope or is assigned, without knowing what the release of its value does. Consider:
        //
        //     void run()
        //     {
        //         let guard = new Guard();    // `Guard` declares `__deinit`
        //         let node = new Node(1);     // `Node` does not
        //         work();
        //     }
        //
        // Releasing `guard` runs a deinitializer, and the program can tell whether that
        // happens before or after `work()`, so the marker for `guard` at the end of the
        // function keeps the object alive until there. Releasing `node` only frees memory,
        // which the program cannot observe, so we remove its marker and the node is released
        // after its last use, as early as possible.
        //
        // A `keepPinnedUntilHere` marker stays whatever the type of its value is: a raw pointer
        // uses the memory of the object until there, which no type can tell.
        for (auto keepAlive : collectKeepAliveMarkers(func, kIROp_KeepAliveUntilHere))
        {
            auto value = keepAlive->getOperand(0);
            if (!canReleaseRunUserCode(m_context, value->getDataType()))
                removeKeepAliveMarker(keepAlive);
        }
    }

    // ## Lifetimes of temporaries

    /// Add to `references` the class references and COM references in `value` whose release
    /// the program can observe, in the order of the elements of `value`. The instructions that
    /// read them out of `value` are emitted with `builder`.
    void collectObservableReferences(IRBuilder& builder, IRInst* value, List<IRInst*>& references)
    {
        // Consider a temporary of type `struct Entry { Guard guard; Node node; int id; }`,
        // where the class `Guard` declares `__deinit` and the class `Node` does not. The
        // program can tell when the guard is destroyed, so the scope has to keep it alive.
        // Releasing the node only frees memory, so the node is released after its last use,
        // like a local variable of type `Node` (see `removeUnobservableKeepAliveMarkers`).
        auto type = as<IRType>(unwrapAttributedType(value->getDataType()));
        if (!canReleaseRunUserCode(m_context, type))
            return;

        // `Optional`, tuple and interface values are structs by now, so a value that holds a
        // reference is a reference, a struct or an array.
        if (auto structType = as<IRStructType>(type))
        {
            for (auto field : structType->getFields())
            {
                auto fieldType = field->getFieldType();
                if (!canReleaseRunUserCode(m_context, fieldType))
                    continue;
                collectObservableReferences(
                    builder,
                    builder.emitFieldExtract(fieldType, value, field->getKey()),
                    references);
            }
            return;
        }
        if (auto arrayType = as<IRArrayType>(type))
        {
            auto elementCount = getIntVal(arrayType->getElementCount());
            for (IRIntegerValue i = 0; i < elementCount; i++)
            {
                collectObservableReferences(
                    builder,
                    builder.emitElementExtract(value, i),
                    references);
            }
            return;
        }
        SLANG_RELEASE_ASSERT(isCountedReferenceType(type));
        references.add(value);
    }

    /// Replace the instructions of `scope` with variables that hold the references that the
    /// scope keeps alive.
    void materializeTempScope(TempScopeInsts const& scope)
    {
        // Consider `useId(flag ? makeGuard().id : 0);`, where the class `Guard` declares
        // `__deinit`. Lowering emits:
        //
        //     block %entry:
        //         %scope = beginTempScope
        //         ifElse(%flag, %then, %else, %merge)
        //     block %then:
        //         %guard = call makeGuard()
        //         holdLifetimeInTempScope(%scope, %guard)
        //         %id = load(get_field_addr(%guard, id))
        //         unconditionalBranch(%merge, %id)
        //     block %else:
        //         unconditionalBranch(%merge, 0)
        //     block %merge(%arg : Int):
        //         call useId(%arg)
        //         endTempScope(%scope)
        //
        // The guard has to stay alive until `useId` has returned, but `%merge` cannot refer
        // to `%guard`, which exists on one path only. We give the scope a variable for the
        // reference, which holds null until the hold stores into it, and read the variable
        // where the scope ends:
        //
        //     block %entry:
        //         %slot = var : Ptr(ClassRef(Guard))
        //         store(%slot, nullptr)
        //         ifElse(%flag, %then, %else, %merge)
        //     block %then:
        //         %guard = call makeGuard()
        //         store(%slot, %guard)
        //         ...
        //     block %merge(%arg : Int):
        //         call useId(%arg)
        //         keepAliveUntilHere(load(%slot))
        //
        // The variable is now a local variable like any other. The marker keeps it in use
        // until the end of the scope, and `insertExplicitOwnership` releases what it holds
        // behind the marker, and on a path that leaves the expression before the marker, as a
        // call that throws does, where that path leaves. A null reference is released
        // without effect, so the path through `%else` needs no code of its own. SSA
        // construction usually turns the variable into a value on the way there.
        //
        // The language allows no null class reference, but the IR does, and a variable is
        // null exactly when its hold has not run. Each hold gets variables of its own, so the
        // copies that specialization makes of a hold in the pattern of an `expand` keep one
        // object each.
        //
        // A pin gets a variable in the same way, for a different reason. Consider
        // `writeLog(NativeString(makeName()))`: the `NativeString` points into the array of
        // bytes of the string that `makeName()` returns, so the array has to stay alive until
        // `writeLog` has returned, although the program cannot observe when a byte array is
        // released. The pinned value is the reference itself, and its variable is marked with
        // `keepPinnedUntilHere`, which `removeUnobservableKeepAliveMarkers` leaves in place.
        IRBuilder builder(m_module);
        IRBuilder slotBuilder(m_module);
        slotBuilder.setInsertBefore(scope.begin);

        List<TempScopeSlots> slotsOfHolds;
        for (auto hold : scope.holds)
        {
            builder.setInsertBefore(hold);
            auto heldValue = hold->getOperand(1);
            List<IRInst*> references;
            TempScopeSlots holdSlots;
            if (hold->getOp() == kIROp_PinInTempScope)
            {
                SLANG_RELEASE_ASSERT(
                    isCountedReferenceType(unwrapAttributedType(heldValue->getDataType())));
                references.add(heldValue);
                holdSlots.markerOp = kIROp_KeepPinnedUntilHere;
            }
            else
            {
                collectObservableReferences(builder, heldValue, references);
            }

            for (auto reference : references)
            {
                auto referenceType = reference->getDataType();
                auto slot = slotBuilder.emitVar(referenceType);
                slotBuilder.emitStore(slot, slotBuilder.getNullPtrValue(referenceType));
                builder.emitStore(slot, reference);
                holdSlots.slots.add(slot);
            }
            slotsOfHolds.add(_Move(holdSlots));
            hold->removeAndDeallocate();
        }

        // The temporaries are released in the reverse order of their creation, and the
        // references of one temporary in the order of its elements, as a `release` of the
        // whole value would release them.
        for (auto end : scope.ends)
        {
            builder.setInsertBefore(end);
            for (Index i = slotsOfHolds.getCount() - 1; i >= 0; i--)
            {
                for (auto slot : slotsOfHolds[i].slots)
                {
                    auto heldReference = builder.emitLoad(slot);
                    if (slotsOfHolds[i].markerOp == kIROp_KeepPinnedUntilHere)
                        builder.emitKeepPinnedUntilHere(heldReference);
                    else
                        builder.emitKeepAliveUntilHere(heldReference);
                }
            }
            end->removeAndDeallocate();
        }
        scope.begin->removeAndDeallocate();
    }

    /// Replace the temp scopes of `func` with variables that hold the references that the
    /// scopes keep alive.
    void materializeTempScopes(IRGlobalValueWithCode* func)
    {
        // The holds of a scope are collected in the order of the blocks of the function,
        // which is the order in which lowering, and later specialization and inlining,
        // emitted them.
        List<TempScopeInsts> scopes;
        Dictionary<IRInst*, Index> scopeIndices;
        auto getScope = [&](IRInst* begin) -> TempScopeInsts&
        {
            SLANG_RELEASE_ASSERT(begin->getOp() == kIROp_BeginTempScope);
            Index index = 0;
            if (!scopeIndices.tryGetValue(begin, index))
            {
                index = scopes.getCount();
                scopes.add(TempScopeInsts{begin, {}, {}});
                scopeIndices[begin] = index;
            }
            return scopes[index];
        };
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                switch (inst->getOp())
                {
                case kIROp_BeginTempScope:
                    getScope(inst);
                    break;
                case kIROp_HoldLifetimeInTempScope:
                case kIROp_PinInTempScope:
                    getScope(inst->getOperand(0)).holds.add(inst);
                    break;
                case kIROp_EndTempScope:
                    getScope(inst->getOperand(0)).ends.add(inst);
                    break;
                default:
                    break;
                }
            }
        }

        for (auto& scope : scopes)
            materializeTempScope(scope);
    }

    // ## References without a value

    /// Return whether `value` holds references that the IR does not define: it is an undefined
    /// value or a `DefaultConstruct`, and its type holds references.
    bool holdsUndefinedReferences(IRInst* value)
    {
        if (!as<IRUndefined>(value) && value->getOp() != kIROp_DefaultConstruct)
            return false;
        return holdsCountedReferences(m_context, value->getDataType());
    }

    /// Replace every value with undefined references that `code` uses with a value of the same
    /// type whose references are null.
    void replaceUndefinedReferences(IRGlobalValueWithCode* code)
    {
        // An undefined reference may stand for any reference, so we choose the one that is
        // safe to release. Consider a generic function in which a loop reads a variable before
        // the first iteration has assigned it:
        //
        //     T last;
        //     for (int i = 0; i < 3; i++)
        //     {
        //         if (i > 0)
        //             sum += countValue(last);
        //         last = values[i];
        //     }
        //
        // A variable of a type parameter needs no initializer, so in the specialization for a
        // class `Node` the variable `last` is a `Node` without a value. SSA construction turns
        // it into a parameter of the loop header, and the branch that enters the loop passes
        // `LoadFromUninitializedMemory : Node` for it. The parameter owns what it receives, so
        // the loop releases it when it assigns the next value. We pass the null reference
        // instead, and that release does nothing.
        //
        // A `DefaultConstruct` of a reference-holding type is in the same position, because a
        // class has no default value. Consider `Optional<Holder> result = none;` with
        // `struct Holder { Node node; int count; }`. `lowerOptionalType` fills in the unused
        // `Holder` of `none` with `makeStruct(defaultConstruct : Node, 0)`, and overwriting
        // `result` releases that reference.
        IRBuilder builder(m_module);
        List<IRInst*> replacedValues;
        for (auto block : code->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (holdsUndefinedReferences(inst))
                    replacedValues.add(inst);

                // We replace the operands that refer to such a value rather than the
                // instruction that defines it, because `Poison` is hoistable: one at module
                // scope is not part of `code`, and each body that uses it needs its own value.
                for (UInt i = 0; i < inst->getOperandCount(); i++)
                {
                    auto use = inst->getOperands() + i;
                    auto operand = use->get();
                    if (!holdsUndefinedReferences(operand))
                        continue;
                    builder.setInsertBefore(inst);
                    use->set(builder.emitDefaultConstruct(
                        operand->getDataType(),
                        true,
                        &m_nullReferencePolicy));
                }
            }
        }

        // Every user of a value that a block of `code` defines is in `code`, so nothing refers
        // to these instructions any more.
        for (auto replacedValue : replacedValues)
        {
            SLANG_RELEASE_ASSERT(!replacedValue->hasUses());
            replacedValue->removeAndDeallocate();
        }
    }

    /// Give `globalVar`, which has no initializer, one that makes every reference in the
    /// variable null.
    void initializeGlobalVar(IRGlobalVar* globalVar)
    {
        SLANG_ASSERT(!globalVar->getFirstBlock());
        auto valueType = globalVar->getDataType()->getValueType();
        if (!holdsCountedReferences(m_context, valueType))
            return;

        // Consider a generic function that declares `static T last;` and assigns
        // `last = value;`. A variable of a type parameter needs no initializer, so the
        // specialization for a class `Node` has a global variable of type `Node` without one.
        // The store releases the value it overwrites, and the IR says nothing about the
        // contents of a global variable without an initializer, so we add one: a body that
        // returns the initial value.
        IRBuilder builder(m_module);
        builder.setInsertInto(globalVar);
        builder.emitBlock();
        builder.emitReturn(builder.emitDefaultConstruct(valueType, true, &m_nullReferencePolicy));
    }

    /// Store a value whose references are null into the memory at `address`, at the insertion
    /// point of `builder`.
    void emitStoreOfNullReferences(IRBuilder& builder, IRInst* address)
    {
        auto valueType = cast<IRPtrTypeBase>(address->getDataType())->getValueType();
        builder.emitStore(
            address,
            builder.emitDefaultConstruct(valueType, true, &m_nullReferencePolicy));
    }

    /// Return whether `paramType` is the type of an `out` parameter whose value holds counted
    /// references.
    bool isOutParamOfCountedReferences(IRType* paramType)
    {
        auto outParamType = as<IROutParamType>(paramType);
        return outParamType && holdsCountedReferences(m_context, outParamType->getValueType());
    }

    /// Store a value whose references are null into every argument that a call in `func` passes
    /// to an `out` parameter of a reference-holding type, right before the call.
    void clearOutArguments(IRGlobalValueWithCode* func)
    {
        // Consider `produceNode(node)` for `void produceNode(out Node node)`, where `node`
        // holds an object before the call. The memory of an `out` parameter has no value as far
        // as the callee knows, so the callee releases nothing when it stores its result there,
        // and the caller has to give up the references of the argument first:
        //
        //     %old = load(%node)
        //     store(%node, nullptr)
        //     release(%old)
        //     call produceNode(%node)
        //
        // We add only the store here. It is a store like any other to the steps of
        // `processFunction`, which release the value that a store overwrites. Storing the null
        // reference, rather than only releasing the old value, also keeps the argument defined
        // when the callee returns without writing it, as a callee that throws does.
        IRBuilder builder(m_module);
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                auto call = as<IRCall>(inst);
                if (!call)
                    continue;
                auto funcType = as<IRFuncType>(call->getCallee()->getDataType());
                SLANG_RELEASE_ASSERT(funcType);
                SLANG_ASSERT(call->getArgCount() == funcType->getParamCount());
                for (UInt i = 0; i < call->getArgCount(); i++)
                {
                    if (!isOutParamOfCountedReferences(funcType->getParamType(i)))
                        continue;
                    builder.setInsertBefore(call);
                    emitStoreOfNullReferences(builder, call->getArg(i));
                }
            }
        }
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
        case kIROp_AllocRuntimeArrayObject:
        case kIROp_TakeRuntimeArrayObjectElement:
        case kIROp_Call:
        case kIROp_MakeStruct:
        case kIROp_MakeArray:
        case kIROp_MakeTuple:
        case kIROp_UpdateElement:
        case kIROp_MakeExistential:
        case kIROp_MakeExistentialWithRTTI:
            return ProducerKind::Owned;

        case kIROp_Load:
        case kIROp_FieldExtract:
        case kIROp_GetElement:
        case kIROp_GetTupleElement:
        case kIROp_Select:
        case kIROp_MakeArrayFromElement:
        case kIROp_GetValueFromBoundInterface:
            return ProducerKind::Borrowed;

        default:
            SLANG_UNEXPECTED(
                (String("explicit ownership: unhandled producer of a counted reference: ") +
                 getIROpInfo(inst->getOp()).name)
                    .getBuffer());
        }
    }

    /// Return whether `inst` reads a part of an SSA aggregate, and every use of the result only
    /// borrows it.
    static bool isBorrowedProjection(IRInst* inst)
    {
        // Consider `%node = get_field(%holder, node)` followed by `call sumChain(%node)`. An
        // SSA aggregate cannot change, so `%node` is valid for as long as `%holder` holds its
        // references. We do not retain such a projection, and count the users of `%node` as
        // users of `%holder` instead (see `collectUsers`), which keeps `%holder` alive until
        // the call returns. A projection that some use acquires, such as one that is stored or
        // returned, needs a reference of its own and is retained like a `load`.
        switch (inst->getOp())
        {
        case kIROp_FieldExtract:
        case kIROp_GetElement:
        case kIROp_GetTupleElement:
            break;
        default:
            return false;
        }
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            if (getOperandOwnership(use) == OperandOwnership::Acquire)
                return false;
        }
        return true;
    }

    /// Return how `use` treats the references its operand holds.
    static OperandOwnership getOperandOwnership(IRUse* use)
    {
        auto user = use->getUser();
        switch (user->getOp())
        {
        case kIROp_Store:
            return use == user->getOperands() + 1 ? OperandOwnership::Acquire
                                                  : OperandOwnership::Borrow;
        case kIROp_Return:
        case kIROp_MakeStruct:
        case kIROp_MakeArray:
        case kIROp_MakeTuple:
        case kIROp_UpdateElement:
        case kIROp_UnconditionalBranch:
        case kIROp_Loop:
            // A tracked value is never a block, so a use by a branch is a block argument.
            return OperandOwnership::Acquire;
        case kIROp_MakeExistential:
        case kIROp_MakeExistentialWithRTTI:
            // The only interface values left when the pass runs are COM references, which
            // `makeExistential` makes from a class reference. The COM reference holds the
            // object as the class reference does, so it keeps the reference of its operand.
            return OperandOwnership::Acquire;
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
        case kIROp_GetRuntimeArrayObjectElementPtr:
            return true;
        default:
            return false;
        }
    }

    /// Return whether `inst` is a call that returns an address, as a call of a `ref` accessor
    /// does. The address can lie inside the storage of any argument, or inside an object that
    /// an argument holds, so uses of the address keep the arguments alive.
    static bool isCallReturningAddress(IRInst* inst)
    {
        // The test accepts every call that returns a pointer, also one whose result lies in
        // none of its arguments. An extra user can only keep a reference alive for longer,
        // and never releases it early.
        return inst->getOp() == kIROp_Call && as<IRPtrTypeBase>(inst->getDataType());
    }

    /// Collect the instructions that use `value` directly, through addresses derived from it, or
    /// through borrowed projections of it.
    void collectUsers(IRInst* value, UserList& users)
    {
        for (auto use = value->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (!as<IRBlock>(user->getParent()))
                continue;
            if (!users.add(user))
                continue;

            // Consider `handle.next = new Storage();` as the last use of `handle`, where the
            // `ref` accessor of `next` returns the address of a field of the object that
            // `handle` refers to. The call of the accessor is the last instruction that names
            // `handle`, and the `store` to the address that it returns comes after it, so the
            // users of that address count as users of `handle`.
            if (isCallReturningAddress(user))
            {
                collectUsers(user, users);
                continue;
            }

            if (user->getOperand(0) != value)
                continue;
            if (isAddressProjection(user) || m_borrowedProjections.contains(user))
                collectUsers(user, users);
        }
    }

    /// Compute where `value`, defined in `defBlock` and used by `users`, stops being used.
    void computeDeathPoints(
        IRInst* value,
        IRBlock* defBlock,
        List<IRInst*> const& users,
        List<DeathPoint>& outDeathPoints)
    {
        // Consider `%x` defined before `ifElse(%c, %t, %f, %m)` and used only in `%t`: `%x`
        // dies after its last use in `%t`, and along the edge to `%f`, where nothing uses it.
        //
        // We find the blocks where the value is live on entry by walking backward from its
        // uses, and look only at those blocks and `defBlock`, so the cost depends on how far
        // the value reaches rather than on the size of the function. `liveBlocks` holds the
        // blocks other than `defBlock`, in the order we find them, which keeps the inserted
        // code deterministic.
        List<IRBlock*> liveBlocks;
        HashSet<IRBlock*> liveIn;
        Dictionary<IRBlock*, IRInst*> lastUserInBlock;
        for (auto user : users)
        {
            auto block = cast<IRBlock>(user->getParent());
            if (auto lastUser = lastUserInBlock.tryGetValue(block))
            {
                if (getInstOrder(user) > getInstOrder(*lastUser))
                    *lastUser = user;
            }
            else
            {
                lastUserInBlock[block] = user;
            }
            if (block != defBlock && liveIn.add(block))
                liveBlocks.add(block);
        }
        for (Index i = 0; i < liveBlocks.getCount(); i++)
        {
            for (auto pred : liveBlocks[i]->getPredecessors())
            {
                if (pred != defBlock && liveIn.add(pred))
                    liveBlocks.add(pred);
            }
        }

        // A block whose successors all lack the value is where the value dies, after its last
        // use. A block with some live and some dead successors passes the value only along the
        // live edges, so the value dies along each of the others.
        auto addDeathPointsInBlock = [&](IRBlock* block)
        {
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
                if (!lastUserInBlock.tryGetValue(block, lastUser))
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
        };
        addDeathPointsInBlock(defBlock);
        for (auto block : liveBlocks)
            addDeathPointsInBlock(block);
    }

    /// Record the position of every instruction of `func`, so that `getInstOrder` can tell which
    /// of two instructions of one block comes first.
    void numberInsts(IRGlobalValueWithCode* func)
    {
        m_instOrder.clear();
        Index order = 0;
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
                m_instOrder[inst] = order++;
        }
    }

    Index getInstOrder(IRInst* inst) { return m_instOrder.getValue(inst); }

    /// Return the store that gives the memory of `storage`, a local variable or an `out`
    /// parameter, its first value, if nothing can access the memory before that store. `users`
    /// are the users of `storage`.
    IRStore* findInitializingStore(IRInst* storage, List<IRInst*> const& users)
    {
        // Consider `Node node = makeChain(3);`, which lowers to `%node = var` followed by
        // `store(%node, %chain)`. The store is the first user of `%node` in the block that
        // declares it, so nothing reads the variable before the store runs. Such a variable
        // needs no initial value, and its first store overwrites nothing that would have to be
        // released. The same holds for an `out` parameter whose first user in the entry block
        // is a store to it, because its memory has no value when the function starts.
        IRInst* firstUser = nullptr;
        for (auto user : users)
        {
            if (user->getParent() != storage->getParent())
                continue;

            // Computing the address of a part of the variable accesses nothing; the
            // instructions that use that address are among `users` themselves.
            if (isAddressProjection(user))
                continue;
            if (!firstUser || getInstOrder(user) < getInstOrder(firstUser))
                firstUser = user;
        }
        if (!firstUser)
            return nullptr;
        auto store = as<IRStore>(firstUser);
        if (!store || store->getPtr() != storage)
            return nullptr;
        return store;
    }

    /// Return how many operands of `user` acquire `value`.
    static Index countAcquiringUses(IRInst* user, IRInst* value)
    {
        Index count = 0;
        for (UInt i = 0; i < user->getOperandCount(); i++)
        {
            auto use = user->getOperands() + i;
            if (use->get() == value && getOperandOwnership(use) == OperandOwnership::Acquire)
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
            builder.emitRetain(value);
    }

    /// Position `builder` after `inst` and after the retain the pass inserted right after it,
    /// if there is one.
    void setInsertAfterRetainOf(IRBuilder& builder, IRInst* inst)
    {
        // Consider `%next = get_field(%cur, next)` as the last use of `%cur`. The pass retains
        // `%next` right after the `get_field`, and `%cur` must stay alive until that retain has
        // run: releasing `%cur` first could destroy the node and the object `%next` refers to.
        if (auto retain = m_retainAfter.tryGetValue(inst))
            inst = *retain;
        setInsertAfterOrdinaryInst(&builder, inst);
    }

    /// Position `builder` where a value whose last user is `lastUser` gives up its references:
    /// after `lastUser`, or before it when `lastUser` ends its block.
    void setInsertAtDeathPoint(IRBuilder& builder, IRInst* lastUser)
    {
        // Consider the `ref` accessor of a list, whose body is `return _buffer.value[index];`.
        // The last user of the array object is the `return` of the address of its element,
        // and nothing can run after a `return`. The address stays valid because the list that
        // the caller holds still refers to the array, so the function gives up its own
        // reference before it returns.
        if (as<IRTerminatorInst>(lastUser))
            builder.setInsertBefore(lastUser);
        else
            setInsertAfterRetainOf(builder, lastUser);
    }

    /// Emit a release of the references `value` holds where `lastUser`, its last user, is done.
    void emitReleaseAtDeathPoint(IRInst* lastUser, IRInst* value)
    {
        IRBuilder builder(m_module);
        setInsertAtDeathPoint(builder, lastUser);
        builder.emitRelease(value);
    }

    /// Emit a release of the references that `variable` currently holds at the builder's
    /// insertion point.
    void emitReleaseContents(IRBuilder& builder, IRVar* variable)
    {
        builder.emitRelease(builder.emitLoad(variable));
    }

    /// Return a builder positioned for code that runs only along the edge `edgeUse` represents.
    IRBuilder getBuilderForEdge(IRUse* edgeUse)
    {
        auto successor = cast<IRBlock>(edgeUse->get());
        IRBuilder builder(m_module);

        // If the successor has no other incoming edge, the code goes at its start.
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

        // Otherwise we insert a block along the edge, so that the code does not run on the other
        // paths into the successor. The edge leads to the inserted block afterwards, and that
        // block holds only the branch to the successor.
        IRBuilder::insertBlockAlongEdge(m_module, IREdge(edgeUse));
        auto edgeBlock = cast<IRBlock>(edgeUse->get());
        builder.setInsertBefore(edgeBlock->getTerminator());
        return builder;
    }

    /// Make the counting of the references in `func` explicit, so that on every path each owned
    /// reference is either released or acquired by a use, exactly once.
    void processFunction(IRGlobalValueWithCode* func)
    {
        // `func` is a function or the initializer of a global variable. An initializer is the
        // body of a function without parameters whose `return` gives the variable its initial
        // value, so the variable acquires the reference as the caller of a function does.
        //
        // Each value and each variable of a reference-holding type either owns the references it
        // holds or borrows them from something that outlives it, following the rules in the
        // header.
        //
        // Consider this function, where `Node` is a class:
        //
        //     Node pickLonger(Node a, int count)
        //     {
        //         Node b = makeChain(count);
        //         Node result = a;
        //         if (length(b) > length(a))
        //             result = b;
        //         return result;
        //     }
        //
        // The function reaches the pass in SSA form, with `result` turned into a block parameter:
        //
        //     func pickLonger(%a : Node, %count : Int) -> Node
        //     {
        //     block %entry:
        //         %b = call makeChain(%count)
        //         %lengthB = call length(%b)
        //         %lengthA = call length(%a)
        //         %isLonger = cmpGT(%lengthB, %lengthA)
        //         ifElse(%isLonger, %then, %else, %merge)
        //     block %then:
        //         unconditionalBranch(%merge, %b)
        //     block %else:
        //         unconditionalBranch(%merge, %a)
        //     block %merge(%result : Node):
        //         return_val(%result)
        //     }
        //
        // The pass works in four steps:
        //
        // 1. It collects the values and variables of reference-holding types and classifies the
        //    values. `%a` is a parameter of the function, so it is borrowed from the caller. `%b`
        //    is the result of a call and `%result` is a block parameter, so each owns a reference.
        //    A borrowed value that is read out of memory, such as a `load`, would get a `retain`
        //    right after it in this step, which makes it an owned value.
        // 2. It finds where each owned value and each variable dies. `%b` is last used by the
        //    branch in `%then`, and the path through `%else` does not use it, so it dies at that
        //    branch and along the edge from `%entry` to `%else`. `%result` dies at the return.
        // 3. It plans a `release` wherever an owned value dies, unless the value dies at a use that
        //    acquires it. The branch in `%then` and the return acquire their operands, so `%b`
        //    needs a release only on the edge to `%else`. It also plans a `retain` in front of
        //    every acquiring use that cannot acquire the value's own reference this way. The
        //    branch in `%else` is one, because `%a` is borrowed and `%result` needs a reference of
        //    its own. The whole plan is computed before anything is inserted, so that the code
        //    inserted for one value cannot change where another one dies.
        // 4. It applies the plan, and then handles the memory locations: a variable that may be
        //    read before it is written starts out holding no references, a `store` releases the
        //    value it overwrites, and a `freeObject` releases the fields of the object first.
        //
        // A `keepAliveUntilHere` marker that extends a lifetime is a use of its operand in steps
        // 1 to 3, like a call that takes the operand as an argument, so the release that step 3
        // plans for the value comes after the marker. The markers are removed once the plan is
        // applied.
        //
        // The function then reads:
        //
        //     block %entry:
        //         %b = call makeChain(%count)
        //         %lengthB = call length(%b)
        //         %lengthA = call length(%a)
        //         %isLonger = cmpGT(%lengthB, %lengthA)
        //         ifElse(%isLonger, %then, %else, %merge)
        //     block %then:
        //         unconditionalBranch(%merge, %b)  // `%result` acquires the reference of `%b`
        //     block %else:
        //         release(%b)                      // `%b` dies on this path
        //         retain(%a)                       // `%result` gets its own reference to `%a`
        //         unconditionalBranch(%merge, %a)
        //     block %merge(%result : Node):
        //         return_val(%result)              // the caller acquires the reference
        //
        // A write to memory shows the remaining rules. `void setNext(Node node, Node next) {
        // node.next = next; }` becomes:
        //
        //         %nextAddr = get_field_addr(%node, next)
        //         retain(%next)                    // the field gets its own reference to `%next`
        //         %old = load(%nextAddr)
        //         store(%nextAddr, %next)
        //         release(%old)                    // releases the reference the field held
        //
        // Two passes continue from this result. `foldRetainRelease` removes the instructions
        // that this pass cannot prove redundant from the SSA form alone: a `retain` and a later
        // `release` of the same value with nothing in between that can drop a reference, for
        // example around a read like `node.next.value`, and the releases of one value on every
        // path into a block, which it merges into one. `expandAggregateOps` then replaces a
        // `retain` or `release` of an aggregate, such as a struct with a `Node` field, with one
        // instruction for each reference the aggregate holds.

        IRBuilder builder(m_module);
        m_borrowedProjections.clear();
        m_retainAfter.clear();

        // A marker that remains delays a release that the program can observe, or one that
        // would free memory that a raw pointer still uses. It is an instruction that uses its
        // operand, so the steps below release the operand behind it.
        removeUnobservableKeepAliveMarkers(func);
        auto keepAlives = collectKeepAliveMarkers(func, kIROp_KeepAliveUntilHere);
        keepAlives.addRange(collectKeepAliveMarkers(func, kIROp_KeepPinnedUntilHere));

        // The steps below retain and release the values they find, which is safe only for a
        // value with defined references, so the undefined ones are replaced first. The values
        // that replace them are classified and counted like any other value.
        replaceUndefinedReferences(func);

        // The caller of a function empties the arguments that it passes to `out` parameters.
        // The stores that do so are counted in the steps below like the stores of the program.
        clearOutArguments(func);

        // An array object is destroyed by the function that its allocation names.
        augmentAllocRuntimeArrayObjectInstsWithArrayDestroyFunc(func);

        // Step 1: collect the variables and values that hold references, and classify the
        // values. Parameters of the entry block are borrowed from the caller, and other block
        // parameters are owned. A borrowed result is retained right after it, which makes it
        // owned, unless it is a projection of an SSA aggregate that every use borrows.
        List<IRVar*> variables;
        List<IRParam*> outParameters;
        List<IRInst*> borrowedValues;
        List<IRInst*> ownedValues;
        List<IRInst*> stores;
        List<IRInst*> elementUpdates;
        List<IRInst*> objectFrees;
        auto entryBlock = func->getFirstBlock();
        for (auto block : func->getBlocks())
        {
            List<IRInst*> insts;
            for (auto inst : block->getChildren())
                insts.add(inst);

            for (auto inst : insts)
            {
                if (auto store = as<IRStore>(inst))
                {
                    if (holdsCountedReferences(m_context, store->getVal()->getDataType()))
                        stores.add(store);
                    continue;
                }
                if (inst->getOp() == kIROp_FreeObject)
                {
                    objectFrees.add(inst);
                    continue;
                }
                if (auto variable = as<IRVar>(inst))
                {
                    if (holdsCountedReferences(m_context, variable->getDataType()->getValueType()))
                        variables.add(variable);
                    continue;
                }
                if (auto param = as<IRParam>(inst))
                {
                    if (block == entryBlock && isOutParamOfCountedReferences(param->getDataType()))
                        outParameters.add(param);
                    else if (holdsCountedReferences(m_context, param->getDataType()))
                        (block == entryBlock ? borrowedValues : ownedValues).add(param);
                    continue;
                }
                if (!holdsCountedReferences(m_context, inst->getDataType()))
                    continue;

                if (inst->getOp() == kIROp_UpdateElement)
                    elementUpdates.add(inst);

                switch (classifyProducer(inst))
                {
                case ProducerKind::Owned:
                    ownedValues.add(inst);
                    break;
                case ProducerKind::Borrowed:
                    if (!inst->hasUses())
                        break;
                    if (isBorrowedProjection(inst))
                    {
                        m_borrowedProjections.add(inst);
                        break;
                    }
                    setInsertAfterOrdinaryInst(&builder, inst);
                    m_retainAfter[inst] = builder.emitRetain(inst);
                    ownedValues.add(inst);
                    break;
                }
            }
        }

        // Steps 2 and 3: find where each value and variable dies, and plan the retains and
        // releases. We plan everything before changing any control flow, so that the liveness
        // of each value is computed on the original CFG and values dying along the same edge
        // share a block. Nothing is inserted while we plan, so the positions recorded here stay
        // valid.
        numberInsts(func);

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
        HashSet<IRInst*> initializingStores;
        List<IRVar*> variablesWithoutInitializingStore;
        List<IRParam*> outParametersWithoutInitializingStore;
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

        // A borrowed value is never released here, so every acquiring use gets its own retain.
        for (auto value : borrowedValues)
        {
            UserList users;
            collectUsers(value, users);
            for (auto user : users.list)
            {
                if (auto count = countAcquiringUses(user, value))
                    retains.add(PlannedRetain{user, value, count});
            }
        }

        // An owned value is released where it dies, unless its last use there acquires it, in
        // which case the value's own references go to that use. Every other acquiring use gets a
        // retain.
        for (auto value : ownedValues)
        {
            UserList users;
            collectUsers(value, users);
            auto defBlock = cast<IRBlock>(value->getParent());

            List<DeathPoint> deathPoints;
            computeDeathPoints(value, defBlock, users.list, deathPoints);

            HashSet<IRInst*> acquiringDeathPoints;
            for (auto deathPoint : deathPoints)
            {
                if (deathPoint.edgeUse)
                {
                    getEdgeReleases(deathPoint.edgeUse).values.add(value);
                    continue;
                }
                auto acquiringUses =
                    deathPoint.after == value ? 0 : countAcquiringUses(deathPoint.after, value);
                if (acquiringUses == 0)
                {
                    releases.add(PlannedRelease{deathPoint.after, value});
                    continue;
                }
                acquiringDeathPoints.add(deathPoint.after);
                if (acquiringUses > 1)
                    retains.add(PlannedRetain{deathPoint.after, value, acquiringUses - 1});
            }

            for (auto user : users.list)
            {
                if (acquiringDeathPoints.contains(user))
                    continue;
                if (auto count = countAcquiringUses(user, value))
                    retains.add(PlannedRetain{user, value, count});
            }
        }

        // A variable releases what it holds once nothing uses its address any more.
        for (auto variable : variables)
        {
            UserList users;
            collectUsers(variable, users);
            List<DeathPoint> deathPoints;
            computeDeathPoints(
                variable,
                cast<IRBlock>(variable->getParent()),
                users.list,
                deathPoints);
            for (auto deathPoint : deathPoints)
            {
                if (deathPoint.edgeUse)
                {
                    getEdgeReleases(deathPoint.edgeUse).variables.add(variable);
                    continue;
                }
                variableReleases.add(PlannedRelease{deathPoint.after, variable});
            }
            if (auto store = findInitializingStore(variable, users.list))
                initializingStores.add(store);
            else
                variablesWithoutInitializingStore.add(variable);
        }

        // The memory of an `out` parameter has no value when the function starts, and it
        // belongs to the caller, so the function gives it a first value like a variable but
        // never releases what it holds at the end.
        for (auto param : outParameters)
        {
            UserList users;
            collectUsers(param, users);
            if (auto store = findInitializingStore(param, users.list))
                initializingStores.add(store);
            else
                outParametersWithoutInitializingStore.add(param);
        }

        // Step 4: apply the plan. Positions are relative to instructions that already exist,
        // so the order of application does not matter.
        for (auto retain : retains)
            emitRetainsBefore(retain.before, retain.value, retain.count);
        for (auto release : releases)
            emitReleaseAtDeathPoint(release.after, release.value);
        for (auto release : variableReleases)
        {
            setInsertAtDeathPoint(builder, release.after);
            emitReleaseContents(builder, cast<IRVar>(release.value));
        }
        for (auto& edge : edgeReleases)
        {
            auto edgeBuilder = getBuilderForEdge(edge.edgeUse);
            for (auto value : edge.values)
                edgeBuilder.emitRelease(value);
            for (auto variable : edge.variables)
                emitReleaseContents(edgeBuilder, variable);
        }

        // A variable that may be read before its first store starts out holding no references,
        // so that a store can release the value it overwrites and the variable can release its
        // contents when it dies. Storing a value whose references are null puts the variable
        // into this state, and the variable acquires nothing that would have to be counted. The
        // store sits right after the variable, which is where the variable starts to exist: a
        // back end may declare a variable of a loop body once for the whole function, and the
        // store still clears the variable in every iteration.
        for (auto variable : variablesWithoutInitializingStore)
        {
            builder.setInsertBefore(variable);
            auto noReferences = builder.emitDefaultConstruct(
                variable->getDataType()->getValueType(),
                true,
                &m_nullReferencePolicy);
            builder.setInsertAfter(variable);
            builder.emitStore(variable, noReferences);
        }

        // An `out` parameter that the function may access before a first store in the entry
        // block starts out holding no references as well, so that every store to it can
        // release the value the function stored before. The caller left nothing to release
        // there, so this store overwrites the memory without reading it.
        for (auto param : outParametersWithoutInitializingStore)
        {
            builder.setInsertBefore(entryBlock->getFirstOrdinaryInst());
            emitStoreOfNullReferences(builder, param);
        }

        // A store overwrites the references at its destination, so it releases them once the
        // new value is in place. Releasing after the store keeps `x = x` correct. The store
        // that gives a variable or an `out` parameter its first value overwrites nothing; see
        // `findInitializingStore`.
        for (auto inst : stores)
        {
            auto store = cast<IRStore>(inst);
            if (initializingStores.contains(store))
                continue;
            builder.setInsertBefore(store);
            auto oldValue = builder.emitLoad(store->getPtr());
            builder.setInsertAfter(store);
            builder.emitRelease(oldValue);
        }

        // `updateElement` builds a new aggregate from the old one with one element replaced. The
        // new aggregate acquires the old one's references except the replaced element's, which
        // nothing holds any more.
        for (auto inst : elementUpdates)
        {
            auto update = cast<IRUpdateElement>(inst);
            auto replacedType = update->getElementValue()->getDataType();
            if (!holdsCountedReferences(m_context, replacedType))
                continue;
            builder.setInsertBefore(update);
            auto accessChain = update->getAccessChain();
            auto replaced =
                builder.emitElementExtract(update->getOldValue(), accessChain.getArrayView());
            builder.emitRelease(replaced);
        }

        for (auto freeObject : objectFrees)
            emitFieldReleasesBefore(freeObject);

        // Every release is in place behind the marker that delayed it, so the markers have
        // done their work.
        for (auto keepAlive : keepAlives)
            keepAlive->removeAndDeallocate();
    }

    /// Return a new function that makes every reference in the variables of `globalVars` null,
    /// or null if no variable of the list holds a reference.
    IRFunc* createGlobalVarReleaseFunc(const List<IRGlobalVar*>& globalVars)
    {
        // The function only stores: `processFunction` makes each store release the value that
        // it overwrites. The image initializes the variables in the order of the list, so the
        // function goes through the list backwards.
        IRBuilder builder(m_module);
        IRFunc* func = nullptr;
        for (Index i = globalVars.getCount() - 1; i >= 0; i--)
        {
            auto globalVar = globalVars[i];
            if (!holdsCountedReferences(m_context, globalVar->getDataType()->getValueType()))
                continue;

            if (!func)
            {
                func = builder.createFunc();
                builder.setDataType(func, builder.getFuncType(0, nullptr, builder.getVoidType()));
                builder.addNameHintDecoration(func, toSlice("releaseGlobalVariables"));
                builder.addDecoration(func, kIROp_GlobalVarReleaseFunctionDecoration);
                // No instruction calls the function: the back end makes the image call it.
                builder.addKeepAliveDecoration(func);
                builder.setInsertInto(func);
                builder.emitBlock();
            }
            emitStoreOfNullReferences(builder, globalVar);
        }
        if (func)
            builder.emitReturn();
        return func;
    }

    void processModule(GlobalVarRelease globalVarRelease)
    {
        // We collect the functions and global variables before changing anything, because the
        // pass adds functions to the module as it works: `IRBuilder::emitDefaultConstruct`
        // builds a long array in a function of its own. Such a function stores only null
        // references, so it needs no counting and is not processed.
        bool hasCountedReferenceType = false;
        List<IRGlobalValueWithCode*> funcs;
        List<IRGlobalVar*> globalVars;
        for (auto inst : m_module->getGlobalInsts())
        {
            // A module without a type of counted references has nothing to count.
            if (isCountedReferenceType(inst))
                hasCountedReferenceType = true;
            else if (auto func = as<IRFunc>(inst))
            {
                if (func->getFirstBlock())
                    funcs.add(func);
            }
            else if (auto globalVar = as<IRGlobalVar>(inst))
            {
                // The initializer of a global variable is processed like a function.
                if (globalVar->getFirstBlock())
                    funcs.add(globalVar);
                globalVars.add(globalVar);
            }
        }
        if (!hasCountedReferenceType)
            return;

        for (auto globalVar : globalVars)
        {
            if (!globalVar->getFirstBlock())
                initializeGlobalVar(globalVar);
        }

        if (globalVarRelease == GlobalVarRelease::WhenImageIsUnloaded)
        {
            if (auto releaseFunc = createGlobalVarReleaseFunc(globalVars))
                funcs.add(releaseFunc);
        }

        for (auto func : funcs)
            processFunction(func);

        removeStaleReadNoneDecorations(funcs);
    }

    /// Return whether `func` holds an instruction that allocates an object or changes a
    /// reference count.
    static bool allocatesOrCountsObjects(IRFunc* func)
    {
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                switch (inst->getOp())
                {
                case kIROp_AllocObj:
                case kIROp_AllocRuntimeArrayObject:
                case kIROp_Retain:
                case kIROp_Release:
                    return true;
                default:
                    break;
                }
            }
        }
        return false;
    }

    /// Remove the `ReadNone` decoration from each function of `funcs` that allocates an object
    /// or changes a reference count, and from each function that calls such a function,
    /// directly or through other functions.
    void removeStaleReadNoneDecorations(const List<IRGlobalValueWithCode*>& funcs)
    {
        // `propagateFuncProperties` infers `ReadNone` while a string is a value: making one is
        // an instruction without a side effect there. Consider:
        //
        //     String makeText() { return "text"; }
        //     String wrapText() { return makeText(); }
        //
        // Both functions are `ReadNone`, and the decoration holds for the passes in front of
        // this one, which treat a reference as a value that nothing counts. From here on, each
        // call of `makeText` allocates an object and gives its caller a reference to release,
        // so two calls cannot be replaced by one. The LLVM emitter passes the decoration on as
        // the promise that the function accesses only the memory that its arguments point to,
        // and LLVM would evaluate `wrapText()` once for a loop that calls it in each
        // iteration, while each iteration releases the string that it received.
        List<IRFunc*> workList;
        HashSet<IRFunc*> visitedFuncs;
        auto addFunc = [&](IRFunc* func)
        {
            if (visitedFuncs.add(func))
                workList.add(func);
        };
        for (auto funcOrGlobalVar : funcs)
        {
            if (auto func = as<IRFunc>(funcOrGlobalVar); func && allocatesOrCountsObjects(func))
                addFunc(func);
        }

        // A function loses the decoration whether its callee had one or not: the helper
        // functions that `lowerStringType` adds have none, and their callers still do.
        for (Index i = 0; i < workList.getCount(); i++)
        {
            auto func = workList[i];
            if (auto decoration = func->findDecoration<IRReadNoneDecoration>())
                decoration->removeAndDeallocate();
            for (auto use = func->firstUse; use; use = use->nextUse)
            {
                auto call = as<IRCall>(use->getUser());
                if (!call || call->getCallee() != func)
                    continue;
                if (auto caller = getParentFunc(call))
                    addFunc(caller);
            }
        }
    }

    IRModule* m_module;
    // What the pass has found out about types; see `ExplicitOwnershipContext`.
    ExplicitOwnershipContext& m_context;
    NullReferencePolicy m_nullReferencePolicy;
    // Maps the type of an array object to its destroy function; see
    // `getOrCreateRuntimeArrayObjectDestroyFunc`.
    Dictionary<IRRuntimeArrayObjectType*, IRFunc*> m_runtimeArrayObjectDestroyFuncs;

    // The state below describes the function that `processFunction` is working on.

    // The projections that are not retained, because every use borrows them.
    HashSet<IRInst*> m_borrowedProjections;
    // Maps a borrowed result to the retain inserted right after it, which makes it owned.
    Dictionary<IRInst*, IRInst*> m_retainAfter;
    // Maps an instruction to its position in the function; see `numberInsts`.
    Dictionary<IRInst*, Index> m_instOrder;
};

/// Return the answer that `cache` records for `type`, or the result of `computeAnswer`, which
/// is then recorded.
template<typename ComputeAnswer>
bool getOrComputeAnswer(
    Dictionary<IRType*, bool>& cache,
    IRType* type,
    const ComputeAnswer& computeAnswer)
{
    if (auto cachedAnswer = cache.tryGetValue(type))
        return *cachedAnswer;
    bool answer = computeAnswer();
    cache[type] = answer;
    return answer;
}

} // namespace

bool holdsCountedReferences(ExplicitOwnershipContext& context, IRType* type)
{
    return getOrComputeAnswer(
        context.holdsCountedReferencesCache,
        type,
        [&]()
        {
            return doesTypeOrAnyNestedComponentSatisfyPredicate(
                type,
                [](IRType* candidate) { return isCountedReferenceType(candidate); });
        });
}

bool CountedReferenceOpPolicy::isElementwiseOp(IROp op) const
{
    return op == kIROp_Retain || op == kIROp_Release;
}

bool CountedReferenceOpPolicy::doesOpAffectType(IROp op, IRType* type) const
{
    SLANG_RELEASE_ASSERT(isElementwiseOp(op));
    return holdsCountedReferences(m_context, type);
}

/// Return whether the class `classType` has a deinitializer, which destroying an object of the
/// class runs.
static bool hasDeinitializer(IRClassDataType* classType)
{
    // The destroy function of a class is the one place that says what destroying an object of
    // the class does. The front end emits it with a `beginDeinit` in front of the call of the
    // deinitializer when the class declares `__deinit`, and without one otherwise.
    auto destroyDecoration = classType->findDecoration<IRObjectDestroyFunctionDecoration>();
    SLANG_RELEASE_ASSERT(destroyDecoration);
    auto destroyFunc = as<IRFunc>(destroyDecoration->getDestroyFunc());
    SLANG_RELEASE_ASSERT(destroyFunc);
    for (auto block : destroyFunc->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() == kIROp_BeginDeinit)
                return true;
        }
    }
    return false;
}

/// Return whether releasing a value of `type` may run code of the program, given that the
/// classes and the array object types in `visitedClasses` are already being examined.
static bool mayRunUserCodeOnRelease(IRType* type, HashSet<IRType*>& visitedClasses)
{
    return doesTypeOrAnyNestedComponentSatisfyPredicate(
        type,
        [&](IRType* candidate)
        {
            // The object behind a COM interface can come from native code, which can run any
            // code when the last reference to the object is released.
            if (candidate->getOp() == kIROp_ComPtrType)
                return true;

            // Destroying an array object releases the references in its elements. An element
            // can refer to an array of the same type, as the `children` of
            // `struct Tree { Optional<RuntimeArrayObject<Tree>> children; }` do, and a type
            // that we are already examining adds nothing, like a class below.
            if (auto arrayObjectType = as<IRRuntimeArrayObjectType>(candidate))
            {
                if (!visitedClasses.add(arrayObjectType))
                    return false;
                return mayRunUserCodeOnRelease(arrayObjectType->getElementType(), visitedClasses);
            }

            auto classType = getReferencedClassDataType(candidate);
            if (!classType)
                return false;

            // A class can refer to itself, as `class Node { Optional<Node> next; }` does. A class
            // that we are already examining adds nothing: the answer for it is the answer for
            // the classes and fields that are still to be visited.
            if (!visitedClasses.add(classType))
                return false;
            if (hasDeinitializer(classType))
                return true;
            // Destroying an object releases the references in its fields.
            for (auto field : classType->getFields())
            {
                if (mayRunUserCodeOnRelease(field->getFieldType(), visitedClasses))
                    return true;
            }
            return false;
        });
}

bool canReleaseRunUserCode(ExplicitOwnershipContext& context, IRType* type)
{
    return getOrComputeAnswer(
        context.canReleaseRunUserCodeCache,
        type,
        [&]()
        {
            HashSet<IRType*> visitedClasses;
            return mayRunUserCodeOnRelease(type, visitedClasses);
        });
}

void removeLifetimeMarkers(IRModule* module)
{
    List<IRInst*> scopes;
    removeLifetimeMarkersIn(module->getModuleInst(), scopes);

    // Nothing uses a scope any more once its holds and its end are gone.
    for (auto scope : scopes)
    {
        SLANG_ASSERT(!scope->hasUses());
        scope->removeAndDeallocate();
    }
}

void materializeTempScopes(IRModule* module)
{
    // Type legalization changes the types of the module between this pass and
    // `insertExplicitOwnership`, so the two do not share a context.
    ExplicitOwnershipContext context;
    ExplicitOwnershipPass pass(module, context);
    for (auto inst : module->getGlobalInsts())
    {
        // The initial value of a global variable is a full expression, so the initializer of
        // a global variable has temp scopes like the body of a function.
        if (as<IRFunc>(inst) || as<IRGlobalVar>(inst))
            pass.materializeTempScopes(cast<IRGlobalValueWithCode>(inst));
    }
}

void removeUnobservableKeepAliveMarkers(IRModule* module)
{
    // Type legalization changes the types of the module between this pass and
    // `insertExplicitOwnership`, so the two do not share a context.
    ExplicitOwnershipContext context;
    ExplicitOwnershipPass pass(module, context);
    for (auto inst : module->getGlobalInsts())
    {
        // The initializer of a global variable is code like the body of a function, so the
        // markers in it are handled in the same way.
        if (as<IRFunc>(inst) || as<IRGlobalVar>(inst))
            pass.removeUnobservableKeepAliveMarkers(cast<IRGlobalValueWithCode>(inst));
    }
}

void insertExplicitOwnership(
    IRModule* module,
    ExplicitOwnershipContext& context,
    GlobalVarRelease globalVarRelease)
{
    ExplicitOwnershipPass pass(module, context);
    pass.processModule(globalVarRelease);
}

IRFunc* findGlobalVarReleaseFunc(IRModule* module)
{
    for (auto inst : module->getGlobalInsts())
    {
        auto func = as<IRFunc>(inst);
        if (func && func->findDecoration<IRGlobalVarReleaseFunctionDecoration>())
            return func;
    }
    return nullptr;
}

} // namespace Slang
