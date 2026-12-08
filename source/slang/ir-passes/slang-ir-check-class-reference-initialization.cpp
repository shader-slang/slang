// slang-ir-check-class-reference-initialization.cpp
//
// This pass enforces that storage holding a class reference is assigned before anything can
// observe it: a constructor initializes every field that holds a class reference, and a function
// assigns every `out` parameter that holds one (see the header for the language rule).
//
// The pass works on the IR right after lowering. For each constructor and each marked `out`
// parameter it first finds the *tracked storage*: the object or address under construction, or
// the parameter. It splits that storage into *slots*, the parts that hold a class reference and
// that are assigned on their own, each named by the path of field keys that reaches it. It then
// classifies every use of an address derived from the storage as an assignment, a read or a
// return of some slots, and runs a forward must-analysis over the control-flow graph: a slot is
// assigned at the start of a block only if it is assigned at the end of every predecessor. Once
// the analysis converges, a second walk over each block reports every read or return of a slot
// that is not assigned on all paths to it.

#include "slang-ir-check-class-reference-initialization.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{
namespace
{
// The field keys that lead from the base of tracked storage to one of its parts. An empty path
// names the whole storage.
using FieldPath = List<IRStructKey*>;

// A bound on how deeply we split nested struct fields into slots. A struct cannot contain itself
// by value, so the bound only matters for pathological nesting; a struct that is not split is
// tracked as a single slot, which is still sound.
const UInt kMaxSlotNestingDepth = 16;

// Storage whose class references must be assigned before they are observed, together with the
// parts of it that the check tracks. Consider:
//
//     struct Inner { Counter counter; int count; }
//     class Node
//     {
//         Inner inner;
//         Counter[2] counters;
//         __init() { inner.counter = new Counter(); counters = { new Counter(), new Counter() }; }
//     }
//
// The constructor of `Node` lowers to an `allocObj` followed by stores through chains of
// `get_field_addr` rooted at it. Its tracked storage is the `allocObj`, with two slots: the path
// `inner.counter`, because a field of a struct type whose own fields hold class references is
// split into those fields, and the path `counters`, because an array is assigned as a whole.
// `inner.count` holds no class reference and is not tracked.
struct TrackedStorage
{
    enum class Kind
    {
        // The `allocObj` of a class constructor: a reference whose fields are slots.
        ClassUnderConstruction,
        // The `var` of a struct constructor, which the constructor loads and returns.
        StructUnderConstruction,
        // The return-destination parameter through which the constructor of a non-copyable type
        // returns the value it constructs (see `maybeAddReturnDestinationParam` in lowering).
        ConstructorReturnDestination,
        // An `out` parameter.
        OutParam,
    };

    Kind kind;
    IRInst* base = nullptr;
    List<FieldPath> slots;

    // For a class constructor, the local `var` that lowering stores the `allocObj` into and that
    // the body loads to refer to `this`. A load of it is the object under construction itself.
    IRVar* referenceVar = nullptr;

    // Whether `base` is an address, so that storing to it assigns every slot.
    bool isBaseAddress() const { return kind != Kind::ClassUnderConstruction; }

    // Whether every return from the function hands the storage to the caller, so that each
    // return requires every slot to be assigned.
    bool isHandedOverAtEveryReturn() const
    {
        return kind == Kind::ConstructorReturnDestination || kind == Kind::OutParam;
    }
};

// How one operand use affects the tracked storage.
struct UseEffect
{
    enum class Kind
    {
        None,
        Assign,
        Read,
        Return,
    };

    Kind kind = Kind::None;

    // The indices of the slots that the use affects.
    List<Index> slots;

    // The path of the address that the use refers to; empty for the whole storage.
    FieldPath path;

    // Whether the use takes the address of an element of an array slot, which is how a write to
    // a single element lowers.
    bool isElementAccess = false;
};

// Return whether `inst` refers to storage without reading or writing it.
bool isNonAccessingInst(IRInst* inst)
{
    if (isDebugInfoInst(inst))
        return true;
    switch (inst->getOp())
    {
    case kIROp_LiveRangeStart:
    case kIROp_LiveRangeEnd:
        return true;
    default:
        return false;
    }
}

// Return the struct or class type that `type` names, looking through the `specialize` that a
// generic type uses for itself, or null if `type` names neither.
IRInst* getAggregateTypeOfFields(IRType* type)
{
    IRInst* resolved = type;
    if (auto specialize = as<IRSpecialize>(resolved))
    {
        if (auto generic = as<IRGeneric>(specialize->getBase()))
            resolved = findInnerMostGenericReturnVal(generic);
    }
    if (as<IRStructType>(resolved) || as<IRClassType>(resolved))
        return resolved;
    return nullptr;
}

// Return the fields of `aggregateType`, a struct or class type.
IRFilteredInstList<IRStructField> getFieldsOfAggregate(IRInst* aggregateType)
{
    if (auto structType = as<IRStructType>(aggregateType))
        return structType->getFields();
    return cast<IRClassType>(aggregateType)->getFields();
}

// Return whether some field of `aggregateType` is marked as holding a class reference.
bool hasClassReferenceField(IRInst* aggregateType)
{
    for (auto field : getFieldsOfAggregate(aggregateType))
    {
        if (field->getKey()->findDecoration<IRHoldsClassReferenceDecoration>())
            return true;
    }
    return false;
}

// Append to `slots` the path of each marked field of `aggregateType`, below `prefix`. A field
// whose type is a struct with marked fields of its own is split into those fields, so that a
// constructor or function can assign them one at a time; any other marked field, such as a class,
// an `Optional` or an array, is a single slot. A field of a class type is a reference, so the
// fields of the object it refers to are never part of the storage.
void collectSlots(
    IRInst* aggregateType,
    FieldPath& prefix,
    List<FieldPath>& slots,
    UInt nestingDepth)
{
    for (auto field : getFieldsOfAggregate(aggregateType))
    {
        auto key = field->getKey();
        if (!key->findDecoration<IRHoldsClassReferenceDecoration>())
            continue;
        prefix.add(key);
        auto fieldStruct = as<IRStructType>(getAggregateTypeOfFields(field->getFieldType()));
        if (fieldStruct && nestingDepth < kMaxSlotNestingDepth &&
            hasClassReferenceField(fieldStruct))
            collectSlots(fieldStruct, prefix, slots, nestingDepth + 1);
        else
            slots.add(prefix);
        prefix.removeLast();
    }
}

// Return the slots of storage whose value has type `valueType`: the marked fields of a struct,
// split as `collectSlots` describes, or the whole storage for any other type.
List<FieldPath> collectSlotsOfValue(IRType* valueType)
{
    List<FieldPath> slots;
    auto structType = as<IRStructType>(getAggregateTypeOfFields(valueType));
    if (structType && hasClassReferenceField(structType))
    {
        FieldPath prefix;
        collectSlots(structType, prefix, slots, 0);
    }
    else
    {
        slots.add(FieldPath());
    }
    return slots;
}

// Return whether `prefix` is a prefix of `path`, or equal to it.
bool isPathPrefix(FieldPath const& prefix, FieldPath const& path)
{
    if (prefix.getCount() > path.getCount())
        return false;
    for (Index i = 0; i < prefix.getCount(); i++)
    {
        if (prefix[i] != path[i])
            return false;
    }
    return true;
}

// Return whether `inst` is the base of `storage`, either itself or, for a class constructor, a
// load of the variable that holds the reference to it.
bool isBaseOfStorage(TrackedStorage const& storage, IRInst* inst)
{
    if (inst == storage.base)
        return true;
    auto load = as<IRLoad>(inst);
    return load && storage.referenceVar && load->getPtr() == storage.referenceVar;
}

// If `inst` is the base of `storage` or a chain of `get_field_addr` rooted at it, set `outPath`
// to the keys of that chain and return true.
bool getPathFromBase(TrackedStorage const& storage, IRInst* inst, FieldPath& outPath)
{
    FieldPath reversed;
    while (!isBaseOfStorage(storage, inst))
    {
        auto fieldAddress = as<IRFieldAddress>(inst);
        if (!fieldAddress)
            return false;
        auto key = as<IRStructKey>(fieldAddress->getField());
        if (!key)
            return false;
        reversed.add(key);
        inst = fieldAddress->getBase();
    }
    outPath.clear();
    for (Index i = reversed.getCount() - 1; i >= 0; i--)
        outPath.add(reversed[i]);
    return true;
}

// Return the effect of `kind` on the slots of `storage` that the address `path` covers. A write
// through `path` assigns the slots below it, but a write to a part of a slot does not assign the
// slot. A read through `path` observes every slot that overlaps it.
UseEffect makeEffect(TrackedStorage const& storage, UseEffect::Kind kind, FieldPath const& path)
{
    UseEffect effect;
    effect.kind = kind;
    effect.path = path;
    for (Index slot = 0; slot < storage.slots.getCount(); slot++)
    {
        auto const& slotPath = storage.slots[slot];
        bool isAffected = kind == UseEffect::Kind::Assign
                              ? isPathPrefix(path, slotPath)
                              : isPathPrefix(path, slotPath) || isPathPrefix(slotPath, path);
        if (isAffected)
            effect.slots.add(slot);
    }
    if (kind == UseEffect::Kind::Assign && effect.slots.getCount() == 0)
        effect.kind = UseEffect::Kind::None;
    return effect;
}

// Return whether operand `operandIndex` of `call` is passed to an `out` parameter.
bool isPassedToOutParam(IRCall* call, UInt operandIndex)
{
    if (operandIndex < 1)
        return false;
    auto funcType = as<IRFuncType>(call->getCallee()->getDataType());
    auto paramIndex = operandIndex - 1;
    return funcType && paramIndex < funcType->getParamCount() &&
           as<IROutParamType>(funcType->getParamType(paramIndex));
}

// Return whether every use of `inst` is a return, as for the `load` of a struct constructor's
// `var` that produces the constructed value.
bool isOnlyReturned(IRInst* inst)
{
    if (!inst->firstUse)
        return false;
    for (auto use = inst->firstUse; use; use = use->nextUse)
    {
        if (!as<IRReturn>(use->getUser()))
            return false;
    }
    return true;
}

// Classify operand `operandIndex` of `user` with respect to `storage`.
UseEffect classifyUse(TrackedStorage const& storage, IRInst* user, UInt operandIndex)
{
    // Storing the object under construction into the variable that refers to it, and loading it
    // back, neither read nor write the fields of the object.
    if (storage.referenceVar && user->getOperand(0) == storage.referenceVar)
        return {};

    FieldPath path;
    if (!getPathFromBase(storage, user->getOperand(operandIndex), path))
        return {};

    // The address of a field names a part of the storage, whose own uses we classify.
    if (as<IRFieldAddress>(user) && operandIndex == 0)
        return {};

    // A class object under construction is a reference: returning it ends construction, and any
    // other use lets the object escape before its fields are initialized.
    if (path.getCount() == 0 && !storage.isBaseAddress())
    {
        if (as<IRReturn>(user))
            return makeEffect(storage, UseEffect::Kind::Return, path);
        return makeEffect(storage, UseEffect::Kind::Read, path);
    }

    if (as<IRStore>(user) && operandIndex == 0)
        return makeEffect(storage, UseEffect::Kind::Assign, path);

    if (auto call = as<IRCall>(user); call && isPassedToOutParam(call, operandIndex))
        return makeEffect(storage, UseEffect::Kind::Assign, path);

    if (storage.kind == TrackedStorage::Kind::StructUnderConstruction && path.getCount() == 0 &&
        as<IRLoad>(user) && isOnlyReturned(user))
        return makeEffect(storage, UseEffect::Kind::Return, path);

    auto effect = makeEffect(storage, UseEffect::Kind::Read, path);
    effect.isElementAccess = user->getOp() == kIROp_GetElementPtr && operandIndex == 0;
    return effect;
}

// The definite-assignment analysis of one tracked storage in one function.
struct ClassReferenceInitializationChecker
{
    IRFunc* func;
    TrackedStorage storage;
    DiagnosticSink* sink;

    // Whether the function is a constructor that the compiler synthesized.
    bool isSynthesizedConstructor = false;

    // The struct or class type a constructor constructs, for diagnostics.
    IRInst* constructedType = nullptr;

    using SlotSet = List<bool>;

    SlotSet makeSlotSet(bool value) const
    {
        SlotSet set;
        set.setCount(storage.slots.getCount());
        for (Index slot = 0; slot < set.getCount(); slot++)
            set[slot] = value;
        return set;
    }

    static bool areSlotSetsEqual(SlotSet const& left, SlotSet const& right)
    {
        for (Index slot = 0; slot < left.getCount(); slot++)
        {
            if (left[slot] != right[slot])
                return false;
        }
        return true;
    }

    // Apply the effects of `inst` on `assigned`, and, if `diagnose` is true, report each use of
    // a slot that `assigned` does not contain. We apply reads before assignments, because a
    // store reads its value operand before it writes its address operand: consider
    // `next = this;` in a constructor, where `this` escapes before `next` is assigned.
    void applyInst(IRInst* inst, SlotSet& assigned, bool diagnose)
    {
        if (isNonAccessingInst(inst))
            return;

        List<UseEffect> assignments;
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            auto effect = classifyUse(storage, inst, i);
            switch (effect.kind)
            {
            case UseEffect::Kind::None:
                break;
            case UseEffect::Kind::Assign:
                assignments.add(effect);
                break;
            case UseEffect::Kind::Read:
            case UseEffect::Kind::Return:
                if (diagnose)
                    diagnoseUnassignedSlots(inst, effect, assigned);
                break;
            }
        }

        if (storage.isHandedOverAtEveryReturn() && as<IRReturn>(inst) && diagnose)
            diagnoseUnassignedSlots(
                inst,
                makeEffect(storage, UseEffect::Kind::Return, FieldPath()),
                assigned);

        for (auto const& assignment : assignments)
        {
            for (auto slot : assignment.slots)
                assigned[slot] = true;
        }
    }

    void diagnoseUnassignedSlots(IRInst* inst, UseEffect const& effect, SlotSet const& assigned)
    {
        for (auto slot : effect.slots)
        {
            if (assigned[slot])
                continue;
            diagnoseUnassignedSlot(inst, effect, slot);

            // An `out` parameter is reported once per use, whatever part of it is unassigned.
            if (storage.kind == TrackedStorage::Kind::OutParam)
                return;
        }
    }

    SourceLoc getLocation(IRInst* inst)
    {
        if (inst->sourceLoc.isValid())
            return inst->sourceLoc;
        return func->sourceLoc;
    }

    // Return the name of `path` as written in source, such as `inner.counter`.
    static String getPathName(FieldPath const& path)
    {
        StringBuilder name;
        for (Index i = 0; i < path.getCount(); i++)
        {
            if (i != 0)
                name << ".";
            printDiagnosticArg(name, path[i]);
        }
        return name.produceString();
    }

    void diagnoseUnassignedSlot(IRInst* inst, UseEffect const& effect, Index slot)
    {
        if (effect.isElementAccess)
        {
            StringBuilder name;
            if (storage.kind == TrackedStorage::Kind::OutParam)
            {
                printDiagnosticArg(name, storage.base);
                if (effect.path.getCount() != 0)
                    name << "." << getPathName(effect.path);
            }
            else
            {
                name << getPathName(effect.path);
            }
            sink->diagnose(Diagnostics::ArrayHoldingClassReferenceInitializedByElement{
                .name = name.produceString(),
                .location = getLocation(inst),
            });
            return;
        }

        if (storage.kind == TrackedStorage::Kind::OutParam)
        {
            StringBuilder paramName;
            printDiagnosticArg(paramName, storage.base);
            if (effect.kind == UseEffect::Kind::Return)
                sink->diagnose(Diagnostics::OutParameterHoldingClassReferenceNotAssigned{
                    .paramName = paramName.produceString(),
                    .location = getLocation(inst),
                });
            else
                sink->diagnose(Diagnostics::OutParameterHoldingClassReferenceUsedBeforeAssignment{
                    .paramName = paramName.produceString(),
                    .location = getLocation(inst),
                });
            return;
        }

        auto const& slotPath = storage.slots[slot];
        auto fieldName = getPathName(slotPath);

        if (effect.kind == UseEffect::Kind::Return)
        {
            if (isSynthesizedConstructor)
            {
                // A synthesized constructor has no source of its own, so we point at the field.
                StringBuilder typeName;
                printDiagnosticArg(typeName, constructedType);
                SourceLoc loc = slotPath.getCount() ? slotPath[0]->sourceLoc : SourceLoc();
                if (!loc.isValid())
                    loc = constructedType->sourceLoc;
                if (!loc.isValid())
                    loc = func->sourceLoc;
                sink->diagnose(
                    Diagnostics::SynthesizedConstructorDoesNotInitializeClassReferenceField{
                        .fieldName = fieldName,
                        .typeName = typeName.produceString(),
                        .location = loc,
                    });
            }
            else
            {
                sink->diagnose(Diagnostics::ConstructorDoesNotInitializeClassReferenceField{
                    .fieldName = fieldName,
                    .location = getLocation(inst),
                });
            }
        }
        else if (effect.path.getCount() == 0)
        {
            sink->diagnose(Diagnostics::ConstructedValueUsedBeforeClassReferenceFieldInitialization{
                .fieldName = fieldName,
                .location = getLocation(inst),
            });
        }
        else
        {
            sink->diagnose(Diagnostics::ClassReferenceFieldUsedBeforeInitialization{
                .fieldName = fieldName,
                .location = getLocation(inst),
            });
        }
    }

    // Return whether control can pass from `pred` to its successor `block`. Lowering keeps both
    // edges of a branch on a constant condition, and SCCP removes the edge that is never taken
    // only after this check runs. Consider `__init() { if (true) counter = new Counter(); }`: the
    // edge that skips the assignment is never taken, so it does not make `counter` unassigned.
    static bool canBranchTo(IRBlock* pred, IRBlock* block)
    {
        auto branch = as<IRConditionalBranch>(pred->getTerminator());
        if (!branch)
            return true;
        auto condition = as<IRBoolLit>(branch->getCondition());
        if (!condition)
            return true;
        auto takenBlock = condition->getValue() ? branch->getTrueBlock() : branch->getFalseBlock();
        return takenBlock == block;
    }

    // Compute, for each block, the slots that are assigned on every path from the entry to the
    // start of the block, and then report each use that is not covered. A block that no path
    // reaches keeps every slot assigned, so we report nothing in it.
    void check()
    {
        Dictionary<IRBlock*, SlotSet> assignedAtEnd;
        auto entry = func->getFirstBlock();
        for (auto block : func->getBlocks())
            assignedAtEnd[block] = makeSlotSet(true);

        auto computeAssignedAtStart = [&](IRBlock* block)
        {
            if (block == entry)
                return makeSlotSet(false);
            SlotSet assigned = makeSlotSet(true);
            for (auto pred : block->getPredecessors())
            {
                if (!canBranchTo(pred, block))
                    continue;
                auto& predAssigned = assignedAtEnd[pred];
                for (Index slot = 0; slot < assigned.getCount(); slot++)
                    assigned[slot] = assigned[slot] && predAssigned[slot];
            }
            return assigned;
        };

        for (bool changed = true; changed;)
        {
            changed = false;
            for (auto block : func->getBlocks())
            {
                auto assigned = computeAssignedAtStart(block);
                for (auto inst : block->getChildren())
                    applyInst(inst, assigned, false);
                if (!areSlotSetsEqual(assigned, assignedAtEnd[block]))
                {
                    assignedAtEnd[block] = assigned;
                    changed = true;
                }
            }
        }

        for (auto block : func->getBlocks())
        {
            auto assigned = computeAssignedAtStart(block);
            for (auto inst : block->getChildren())
                applyInst(inst, assigned, true);
        }
    }
};

// Return the parameter through which constructor `func` returns the value it constructs, or null
// if it returns the value directly. Lowering returns a non-copyable type through an `out`
// parameter that it appends after every other parameter (`maybeAddReturnDestinationParam`), so
// the function then returns `void`. The constructor of `void` in the core module also returns
// `void`, but has no such parameter and constructs nothing that we track.
IRParam* findReturnDestinationParam(IRFunc* func)
{
    if (!as<IRVoidType>(func->getResultType()))
        return nullptr;
    auto param = func->getLastParam();
    if (!param || !as<IROutParamType>(param->getDataType()))
        return nullptr;
    return param;
}

// Return the variable that lowering stores the `allocObj` of a class constructor into, so that
// the body refers to `this` through loads of it, or null if there is none.
IRVar* findReferenceVar(IRInst* allocObj)
{
    for (auto use = allocObj->firstUse; use; use = use->nextUse)
    {
        auto store = as<IRStore>(use->getUser());
        if (store && store->getVal() == allocObj)
        {
            if (auto var = as<IRVar>(store->getPtr()))
                return var;
        }
    }
    return nullptr;
}

// Return the instructions that hold the value constructor `func` constructs. For a class, that is
// the `allocObj`, which we find even when no return is reachable. For a struct, it is the `var`
// whose `load` the constructor returns; a struct constructor that delegates with `this = S(...)`
// returns the result of another constructor instead, and that constructor is checked on its own.
HashSet<IRInst*> findConstructedValueOrigins(IRFunc* func, IRInst* constructedType)
{
    HashSet<IRInst*> origins;
    for (auto block : func->getBlocks())
    {
        if (as<IRClassType>(constructedType))
        {
            for (auto inst : block->getChildren())
            {
                if (inst->getOp() == kIROp_AllocObj && inst->getDataType() == func->getResultType())
                    origins.add(inst);
            }
        }
        else if (auto ret = as<IRReturn>(block->getTerminator()))
        {
            auto value = ret->getVal();
            if (auto load = as<IRLoad>(value); load && as<IRVar>(load->getPtr()))
                origins.add(load->getPtr());
        }
    }
    return origins;
}

void checkConstructor(IRFunc* func, DiagnosticSink* sink)
{
    auto constructor = func->findDecoration<IRConstructorDecoration>();
    if (!constructor)
        return;

    auto checkStorage = [&](TrackedStorage::Kind kind, IRInst* base, IRInst* constructedType)
    {
        ClassReferenceInitializationChecker checker;
        checker.func = func;
        checker.sink = sink;
        checker.storage.kind = kind;
        checker.storage.base = base;
        if (kind == TrackedStorage::Kind::ClassUnderConstruction)
            checker.storage.referenceVar = findReferenceVar(base);
        FieldPath prefix;
        collectSlots(constructedType, prefix, checker.storage.slots, 0);
        if (checker.storage.slots.getCount() == 0)
            return;
        checker.isSynthesizedConstructor = constructor->getSynthesizedStatus();
        checker.constructedType = constructedType;
        checker.check();
    };

    if (auto destination = findReturnDestinationParam(func))
    {
        auto valueType = cast<IROutParamType>(destination->getDataType())->getValueType();
        if (auto constructedType = getAggregateTypeOfFields(valueType))
            checkStorage(
                TrackedStorage::Kind::ConstructorReturnDestination,
                destination,
                constructedType);
        return;
    }

    auto constructedType = getAggregateTypeOfFields(func->getResultType());
    if (!constructedType)
        return;
    for (auto origin : findConstructedValueOrigins(func, constructedType))
    {
        checkStorage(
            origin->getOp() == kIROp_AllocObj ? TrackedStorage::Kind::ClassUnderConstruction
                                              : TrackedStorage::Kind::StructUnderConstruction,
            origin,
            constructedType);
    }
}

void checkOutParams(IRFunc* func, DiagnosticSink* sink)
{
    // The return destination of a constructor is checked as the value under construction.
    IRParam* returnDestination = nullptr;
    if (func->findDecoration<IRConstructorDecoration>())
        returnDestination = findReturnDestinationParam(func);

    for (auto param : func->getParams())
    {
        if (param == returnDestination || !param->findDecoration<IRHoldsClassReferenceDecoration>())
            continue;
        ClassReferenceInitializationChecker checker;
        checker.func = func;
        checker.sink = sink;
        checker.storage.kind = TrackedStorage::Kind::OutParam;
        checker.storage.base = param;
        checker.storage.slots =
            collectSlotsOfValue(cast<IRPtrTypeBase>(param->getDataType())->getValueType());
        checker.check();
    }
}

void checkFunc(IRFunc* func, DiagnosticSink* sink)
{
    if (!func->getFirstBlock())
        return;
    checkConstructor(func, sink);
    checkOutParams(func, sink);
}
} // namespace

void checkClassReferenceInitialization(IRModule* module, DiagnosticSink* sink)
{
    for (auto inst : module->getGlobalInsts())
    {
        if (auto func = as<IRFunc>(inst))
        {
            checkFunc(func, sink);
        }
        else if (auto generic = as<IRGeneric>(inst))
        {
            // A generic constructor of a generic type is a generic nested in another generic.
            if (auto genericFunc = as<IRFunc>(findInnerMostGenericReturnVal(generic)))
                checkFunc(genericFunc, sink);
        }
    }
}

} // namespace Slang
