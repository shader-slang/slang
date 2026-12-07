#include "slang-ir-check-class-reference-initialization.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{
namespace
{
// Storage whose class references must be assigned before they are observed, together with the
// parts of it that the check tracks. Consider:
//
//     class Node
//     {
//         Counter counter;
//         int count;
//         __init() { counter = new Counter(); }
//     }
//
// The constructor of `Node` lowers to an `allocObj` followed by stores through
// `get_field_addr(%obj, %counter)`. Its tracked storage is `%obj`, with one slot for the key of
// `counter`; `count` does not hold a class reference and is not tracked. For an `out` parameter,
// the storage is the parameter itself, with a single slot for the whole parameter.
struct TrackedStorage
{
    enum class Kind
    {
        // The `allocObj` of a class constructor: a reference whose fields are slots.
        ClassUnderConstruction,
        // The `var` of a struct constructor: an address whose fields are slots.
        StructUnderConstruction,
        // An `out` parameter: an address that is a single slot.
        OutParam,
    };

    Kind kind;
    IRInst* base = nullptr;

    // The field key of each slot. An `out` parameter has a single null key.
    List<IRStructKey*> slotKeys;

    // Whether `base` is an address, so that storing to it assigns every slot.
    bool isBaseAddress() const { return kind != Kind::ClassUnderConstruction; }
};

// How one operand use affects the tracked storage. `slot` is the affected slot, or `kAllSlots`.
struct UseEffect
{
    enum class Kind
    {
        None,
        Assign,
        Read,
        Return,
    };

    static const Index kAllSlots = -1;

    Kind kind = Kind::None;
    Index slot = kAllSlots;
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
// generic constructor uses for its own type.
IRInst* getAggregateTypeOfFields(IRType* type)
{
    IRInst* resolved = type;
    if (auto specialize = as<IRSpecialize>(resolved))
    {
        if (auto generic = as<IRGeneric>(specialize->getBase()))
            resolved = findGenericReturnVal(generic);
    }
    if (as<IRStructType>(resolved) || as<IRClassType>(resolved))
        return resolved;
    return nullptr;
}

// Collect the keys of the fields of `aggregateType` that lowering marked as holding a class
// reference.
List<IRStructKey*> collectClassReferenceFieldKeys(IRInst* aggregateType)
{
    List<IRStructKey*> keys;
    auto addKeys = [&](IRFilteredInstList<IRStructField> fields)
    {
        for (auto field : fields)
        {
            auto key = field->getKey();
            if (key->findDecoration<IRHoldsClassReferenceDecoration>())
                keys.add(key);
        }
    };
    if (auto structType = as<IRStructType>(aggregateType))
        addKeys(structType->getFields());
    else if (auto classType = as<IRClassType>(aggregateType))
        addKeys(classType->getFields());
    return keys;
}

// Return the instruction that a constructor returns as the value under construction: the
// `allocObj` of a class, or the `var` that a struct constructor loads its result from.
IRInst* getConstructedValueOrigin(IRReturn* ret)
{
    IRInst* value = ret->getVal();
    if (auto load = as<IRLoad>(value))
        value = load->getPtr();
    if (value->getOp() == kIROp_AllocObj || as<IRVar>(value))
        return value;
    return nullptr;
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

// Classify a use of `address`, which refers to `slot` of `storage`, as operand `operandIndex` of
// `user`.
UseEffect classifyAddressUse(
    TrackedStorage const& storage,
    IRInst* user,
    UInt operandIndex,
    Index slot)
{
    auto address = user->getOperand(operandIndex);

    if (auto store = as<IRStore>(user); store && operandIndex == 0)
        return {UseEffect::Kind::Assign, slot};

    // The address of a field of a value under construction names a slot of its own (or an
    // untracked field), whose uses we classify separately. An `out` parameter is a single slot,
    // so the address of a part of it is a read of the whole parameter.
    if (address == storage.base && as<IRFieldAddress>(user) && operandIndex == 0 &&
        storage.kind != TrackedStorage::Kind::OutParam)
        return {};

    if (auto call = as<IRCall>(user); call && operandIndex >= 1)
    {
        auto funcType = as<IRFuncType>(call->getCallee()->getDataType());
        auto paramIndex = operandIndex - 1;
        if (funcType && paramIndex < funcType->getParamCount() &&
            as<IROutParamType>(funcType->getParamType(paramIndex)))
            return {UseEffect::Kind::Assign, slot};
        return {UseEffect::Kind::Read, slot};
    }

    if (storage.kind == TrackedStorage::Kind::StructUnderConstruction && address == storage.base &&
        as<IRLoad>(user) && isOnlyReturned(user))
        return {UseEffect::Kind::Return, UseEffect::kAllSlots};

    return {UseEffect::Kind::Read, slot};
}

// Classify operand `operandIndex` of `user` with respect to `storage`.
UseEffect classifyUse(TrackedStorage const& storage, IRInst* user, UInt operandIndex)
{
    auto operand = user->getOperand(operandIndex);

    if (operand == storage.base)
    {
        if (storage.isBaseAddress())
            return classifyAddressUse(storage, user, operandIndex, UseEffect::kAllSlots);

        // A class object under construction is a reference: taking the address of one of its
        // fields names a slot, returning it ends construction, and any other use lets the object
        // escape.
        if (as<IRFieldAddress>(user) && operandIndex == 0)
            return {};
        if (as<IRReturn>(user))
            return {UseEffect::Kind::Return, UseEffect::kAllSlots};
        return {UseEffect::Kind::Read, UseEffect::kAllSlots};
    }

    if (auto fieldAddress = as<IRFieldAddress>(operand);
        fieldAddress && fieldAddress->getBase() == storage.base)
    {
        auto slot = storage.slotKeys.indexOf(as<IRStructKey>(fieldAddress->getField()));
        if (slot < 0)
            return {};
        return classifyAddressUse(storage, user, operandIndex, slot);
    }

    return {};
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
        set.setCount(storage.slotKeys.getCount());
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

        // Leaving an `out`-parameter function by any return requires the parameter to be
        // assigned, whatever the return value is.
        if (storage.kind == TrackedStorage::Kind::OutParam && as<IRReturn>(inst) && diagnose)
            diagnoseUnassignedSlots(
                inst,
                {UseEffect::Kind::Return, UseEffect::kAllSlots},
                assigned);

        for (auto assignment : assignments)
        {
            if (assignment.slot == UseEffect::kAllSlots)
                assigned = makeSlotSet(true);
            else
                assigned[assignment.slot] = true;
        }
    }

    void diagnoseUnassignedSlots(IRInst* inst, UseEffect effect, SlotSet const& assigned)
    {
        for (Index slot = 0; slot < storage.slotKeys.getCount(); slot++)
        {
            if (assigned[slot])
                continue;
            if (effect.slot != UseEffect::kAllSlots && effect.slot != slot)
                continue;
            diagnoseUnassignedSlot(inst, effect, slot);
        }
    }

    SourceLoc getLocation(IRInst* inst)
    {
        if (inst->sourceLoc.isValid())
            return inst->sourceLoc;
        return func->sourceLoc;
    }

    void diagnoseUnassignedSlot(IRInst* inst, UseEffect effect, Index slot)
    {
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

        auto key = storage.slotKeys[slot];
        StringBuilder fieldName;
        printDiagnosticArg(fieldName, key);

        if (effect.kind == UseEffect::Kind::Return)
        {
            if (isSynthesizedConstructor)
            {
                // A synthesized constructor has no source of its own, so we point at the field.
                StringBuilder typeName;
                printDiagnosticArg(typeName, constructedType);
                SourceLoc loc = key->sourceLoc;
                if (!loc.isValid())
                    loc = constructedType->sourceLoc;
                if (!loc.isValid())
                    loc = func->sourceLoc;
                sink->diagnose(
                    Diagnostics::SynthesizedConstructorDoesNotInitializeClassReferenceField{
                        .fieldName = fieldName.produceString(),
                        .typeName = typeName.produceString(),
                        .location = loc,
                    });
            }
            else
            {
                sink->diagnose(Diagnostics::ConstructorDoesNotInitializeClassReferenceField{
                    .fieldName = fieldName.produceString(),
                    .location = getLocation(inst),
                });
            }
        }
        else if (effect.slot == UseEffect::kAllSlots)
        {
            sink->diagnose(Diagnostics::ConstructedValueUsedBeforeClassReferenceFieldInitialization{
                .fieldName = fieldName.produceString(),
                .location = getLocation(inst),
            });
        }
        else
        {
            sink->diagnose(Diagnostics::ClassReferenceFieldUsedBeforeInitialization{
                .fieldName = fieldName.produceString(),
                .location = getLocation(inst),
            });
        }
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

void checkConstructor(IRFunc* func, DiagnosticSink* sink)
{
    auto constructor = func->findDecoration<IRConstructorDecoration>();
    if (!constructor)
        return;

    auto constructedType = getAggregateTypeOfFields(func->getResultType());
    if (!constructedType)
        return;
    auto keys = collectClassReferenceFieldKeys(constructedType);
    if (keys.getCount() == 0)
        return;

    // A struct constructor that delegates with `this = S(...)` returns the result of another
    // constructor instead of its own `var`, and that constructor is checked on its own.
    HashSet<IRInst*> origins;
    for (auto block : func->getBlocks())
    {
        if (auto ret = as<IRReturn>(block->getTerminator()))
        {
            if (auto origin = getConstructedValueOrigin(ret))
                origins.add(origin);
        }
    }

    for (auto origin : origins)
    {
        ClassReferenceInitializationChecker checker;
        checker.func = func;
        checker.sink = sink;
        checker.storage.kind = origin->getOp() == kIROp_AllocObj
                                   ? TrackedStorage::Kind::ClassUnderConstruction
                                   : TrackedStorage::Kind::StructUnderConstruction;
        checker.storage.base = origin;
        checker.storage.slotKeys = keys;
        checker.isSynthesizedConstructor = constructor->getSynthesizedStatus();
        checker.constructedType = constructedType;
        checker.check();
    }
}

void checkOutParams(IRFunc* func, DiagnosticSink* sink)
{
    for (auto param : func->getParams())
    {
        if (!param->findDecoration<IRHoldsClassReferenceDecoration>())
            continue;
        ClassReferenceInitializationChecker checker;
        checker.func = func;
        checker.sink = sink;
        checker.storage.kind = TrackedStorage::Kind::OutParam;
        checker.storage.base = param;
        checker.storage.slotKeys.add(nullptr);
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
            if (auto genericFunc = as<IRFunc>(findGenericReturnVal(generic)))
                checkFunc(genericFunc, sink);
        }
    }
}

} // namespace Slang
