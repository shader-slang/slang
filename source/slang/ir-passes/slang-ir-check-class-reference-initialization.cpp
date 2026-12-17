// slang-ir-check-class-reference-initialization.cpp
//
// The passes in this file enforce that storage holding a class reference is assigned before
// anything can observe it: a constructor initializes every field that holds a class reference,
// and a function assigns every `out` parameter and every local variable that holds one
// (`checkClassReferenceInitialization` lists the rules).
//
// `checkClassReferenceInitialization` works on the IR right after lowering, where every local
// variable is still a `var`. For each constructor, each decorated `out` parameter and each
// decorated local variable it first finds the *tracked storage*: the object or address under
// construction, the parameter, or the variable. The `HoldsClassReference` and
// `MayHoldClassReference` decorations that lowering put on the storage give its *class reference
// field paths*: each is the path of field keys that leads to a part of the storage that holds a
// class reference and is assigned on its own. The pass then classifies every use of an address
// derived from the storage as an assignment, a read or a return of some of these parts, and runs
// a forward must-analysis over the control-flow graph: a part is assigned at the start of a
// block only if it is assigned at the end of every predecessor. Once the analysis converges, a
// second walk over each block finds every read or return of a part that is not assigned on
// every way to it.
//
// What happens to such a use depends on the decoration that names the part. A part named by
// `HoldsClassReference` holds a class reference whatever the type arguments are, and the use is
// reported at once. A part named by `MayHoldClassReference`, such as a field `T item;`, holds
// one only for some type arguments, so we emit a `DeferredClassReferenceCheck` in front of the
// use. `checkSpecializedClassReferenceInitialization` reports it for each specialization of the
// function in which the part does hold a class reference and the use is still reachable.
//
// We analyze the generic function before SSA construction, and not its specializations, because
// the optimizations that run before specialization remove what the analysis looks for. Consider:
//
//     T pick<T>(bool flag, T a)
//     {
//         T result;
//         if (flag)
//             result = a;
//         return result;
//     }
//
// SSA construction turns `result` into a phi of `a` and an undefined value, and constant
// propagation folds that phi to `a`. By the time `pick<Counter>` exists, its body is `return a;`.
//
// `checkSpecializedClassReferenceInitialization` reports two more things that only the
// specialized types show: a default-constructed value that holds a required class reference,
// and a constant whose value holds a class reference.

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

// The path to a part of tracked storage that holds a class reference and is assigned on its own.
struct ClassReferenceFieldPath
{
    // The field keys that lead from the base of the storage to the part. There are none when the
    // part is the whole storage.
    FieldPath keys;

    // Whether the part holds a class reference only for some type arguments. A violation in such
    // a part is recorded for the specializations of the function instead of reported.
    bool isDependent = false;
};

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
// `get_field_addr` rooted at it. Its tracked storage is the `allocObj`, with two class reference
// field paths: `inner.counter`, because a field of a struct type whose own fields hold class
// references is split into those fields, and `counters`, because an array is assigned as a
// whole. `inner.count` holds no class reference and is not tracked.
struct TrackedStorage
{
    enum class Kind
    {
        // The `allocObj` of a class constructor: a reference to the object whose fields the
        // check tracks.
        ClassUnderConstruction,
        // The `var` of a struct constructor, which the constructor loads and returns.
        StructUnderConstruction,
        // The return-destination parameter through which the constructor of a non-copyable type
        // returns the value it constructs (see `maybeAddReturnDestinationParam` in lowering).
        ConstructorReturnDestination,
        // An `out` parameter.
        OutParam,
        // A local variable that is declared without an initializer.
        LocalVar,
    };

    Kind kind;
    IRInst* base = nullptr;

    // The parts of the storage that hold a class reference, which are the ones that the check
    // tracks.
    List<ClassReferenceFieldPath> fieldPaths;

    // The type of the value that the storage holds, as the function refers to it. In a generic
    // it can be a type parameter or a `specialize`, which specialization makes concrete.
    IRType* valueType = nullptr;

    // For a class constructor, the local `var` that lowering stores the `allocObj` into and that
    // the body loads to refer to `this`. A load of it is the object under construction itself.
    IRVar* referenceVar = nullptr;

    // Whether `base` is an address, so that storing to it assigns every tracked part.
    bool isBaseAddress() const { return kind != Kind::ClassUnderConstruction; }

    // Whether every return from the function hands the storage to the caller, so that each
    // return requires every tracked part to be assigned.
    bool isHandedOverAtEveryReturn() const
    {
        return kind == Kind::ConstructorReturnDestination || kind == Kind::OutParam;
    }

    // Whether diagnostics name the storage itself, as opposed to the fields of a value under
    // construction.
    bool isNamed() const { return kind == Kind::OutParam || kind == Kind::LocalVar; }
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

    // The indices in `TrackedStorage::fieldPaths` of the parts that the use affects.
    List<Index> fieldPathIndices;

    // The path of the address that the use refers to; empty for the whole storage.
    FieldPath path;

    // Whether the use takes the address of an element of a tracked array in order to write the
    // element.
    bool isElementWrite = false;
};

// Return the name of `path` as written in source, such as `inner.counter`.
String getPathName(FieldPath const& path)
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

// A use of tracked storage that breaks the rules for class references, with what the diagnostic
// for it says. We keep it as data because a violation in a dependent part is reported only after
// specialization, from the `DeferredClassReferenceCheck` that stores it.
struct Violation
{
    // A `DeferredClassReferenceCheck` stores the kind as an integer, and a serialized module
    // keeps that instruction, so a new kind goes after the existing ones.
    enum class Kind
    {
        ConstructorDoesNotInitializeField,
        SynthesizedConstructorDoesNotInitializeField,
        FieldUsedBeforeInitialization,
        ConstructedValueUsedBeforeFieldInitialization,
        OutParameterNotAssigned,
        OutParameterUsedBeforeAssignment,
        ArrayInitializedByElement,
        VariableUsedBeforeAssignment,
    };

    Kind kind;

    // The field, parameter, array or variable that the diagnostic is about.
    String name;

    SourceLoc location;

    // Return whether the violation is about a part of an `out` parameter or of a variable.
    bool isAboutPartOfNamedStorage() const
    {
        return kind == Kind::OutParameterNotAssigned ||
               kind == Kind::OutParameterUsedBeforeAssignment ||
               kind == Kind::VariableUsedBeforeAssignment;
    }

    // Set the path from the `out` parameter or variable to the part that is unassigned, which
    // is empty when the violation is about the whole of it.
    void setPartPath(FieldPath const& path)
    {
        SLANG_RELEASE_ASSERT(isAboutPartOfNamedStorage());
        m_partPath = path;
    }

    // Return the name that the diagnostic shows for the `out` parameter or variable, or for
    // the unassigned part of it, such as `pair.second`.
    String getDiagnosticName() const
    {
        SLANG_RELEASE_ASSERT(isAboutPartOfNamedStorage());
        if (m_partPath.getCount() == 0)
            return name;
        return name + "." + getPathName(m_partPath);
    }

    // Return whether the diagnostic names the constructed type in addition to the field.
    bool namesConstructedType() const
    {
        return kind == Kind::SynthesizedConstructorDoesNotInitializeField;
    }

    String const& getConstructedTypeName() const
    {
        SLANG_RELEASE_ASSERT(namesConstructedType());
        return m_constructedTypeName;
    }

    void setConstructedTypeName(String const& typeName)
    {
        SLANG_RELEASE_ASSERT(namesConstructedType());
        m_constructedTypeName = typeName;
    }

private:
    FieldPath m_partPath;
    String m_constructedTypeName;
};

void reportViolation(DiagnosticSink* sink, Violation const& violation)
{
    switch (violation.kind)
    {
    case Violation::Kind::ConstructorDoesNotInitializeField:
        sink->diagnose(Diagnostics::ConstructorDoesNotInitializeClassReferenceField{
            .fieldName = violation.name,
            .location = violation.location,
        });
        break;
    case Violation::Kind::SynthesizedConstructorDoesNotInitializeField:
        sink->diagnose(Diagnostics::SynthesizedConstructorDoesNotInitializeClassReferenceField{
            .fieldName = violation.name,
            .typeName = violation.getConstructedTypeName(),
            .location = violation.location,
        });
        break;
    case Violation::Kind::FieldUsedBeforeInitialization:
        sink->diagnose(Diagnostics::ClassReferenceFieldUsedBeforeInitialization{
            .fieldName = violation.name,
            .location = violation.location,
        });
        break;
    case Violation::Kind::ConstructedValueUsedBeforeFieldInitialization:
        sink->diagnose(Diagnostics::ConstructedValueUsedBeforeClassReferenceFieldInitialization{
            .fieldName = violation.name,
            .location = violation.location,
        });
        break;
    case Violation::Kind::OutParameterNotAssigned:
        sink->diagnose(Diagnostics::OutParameterHoldingClassReferenceNotAssigned{
            .paramName = violation.getDiagnosticName(),
            .location = violation.location,
        });
        break;
    case Violation::Kind::OutParameterUsedBeforeAssignment:
        sink->diagnose(Diagnostics::OutParameterHoldingClassReferenceUsedBeforeAssignment{
            .paramName = violation.getDiagnosticName(),
            .location = violation.location,
        });
        break;
    case Violation::Kind::ArrayInitializedByElement:
        sink->diagnose(Diagnostics::ArrayHoldingClassReferenceInitializedByElement{
            .name = violation.name,
            .location = violation.location,
        });
        break;
    case Violation::Kind::VariableUsedBeforeAssignment:
        sink->diagnose(Diagnostics::VariableHoldingClassReferenceUsedBeforeAssignment{
            .name = violation.getDiagnosticName(),
            .location = violation.location,
        });
        break;
    }
}

// Return the name of `type` as diagnostics show it.
String getTypeName(IRInst* type)
{
    StringBuilder name;
    printDiagnosticArg(name, type);

    // `printDiagnosticArg` has no name for some types, such as a tuple.
    if (name.getLength() == 0)
        name << "<unnamed type>";
    return name.produceString();
}

// Return whether `inst` refers to storage without reading or writing it.
bool isNonAccessingInst(IRInst* inst)
{
    if (isDebugInfoInst(inst))
        return true;

    // Lowering marks where a local variable goes out of scope, and where an assignment replaces
    // its value, with a `keepAliveUntilHere` of a `load` of the variable. The marker is not an
    // operation of the program, so `T result; result = a;` does not read `result` before it is
    // assigned: the ownership pass releases the null reference that an unassigned variable
    // holds.
    if (isLoadForKeepAliveMarker(inst))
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

// Return the struct that `type` names or the class that `type` refers to an instance of, looking
// through the `specialize` that a generic type uses for itself, or null if `type` is neither.
IRInst* getAggregateTypeOfFields(IRType* type)
{
    IRInst* resolved = type;
    if (auto classRefType = as<IRClassRefType>(resolved))
        resolved = classRefType->getClassDataType();
    if (auto specialize = as<IRSpecialize>(resolved))
    {
        if (auto generic = as<IRGeneric>(specialize->getBase()))
            resolved = findInnerMostGenericReturnVal(generic);
    }
    if (as<IRStructType>(resolved) || as<IRClassDataType>(resolved))
        return resolved;
    return nullptr;
}

// Return the fields of `aggregateType`, a struct or a class.
IRFilteredInstList<IRStructField> getFieldsOfAggregate(IRInst* aggregateType)
{
    if (auto structType = as<IRStructType>(aggregateType))
        return structType->getFields();
    return cast<IRClassDataType>(aggregateType)->getFields();
}

// Return the class reference field paths that the decorations on `storage`, a field key, a
// parameter or a variable, name, with `prefix` in front of each.
List<ClassReferenceFieldPath> getClassReferenceFieldPathsFromDecorations(
    IRInst* storage,
    FieldPath const& prefix = FieldPath())
{
    // Lowering finds the parts from the AST type of the storage
    // (`addHoldsClassReferenceDecorationsOnVarOrParam`). The IR type cannot tell us what they
    // are: a field `Box<Counter> box;` has a `specialize` as its type, and the field `item` of
    // `struct Box<T> { T item; }` has the type `T`.
    List<ClassReferenceFieldPath> fieldPaths;
    for (auto decoration : storage->getDecorations())
    {
        auto op = decoration->getOp();
        if (op != kIROp_HoldsClassReferenceDecoration &&
            op != kIROp_MayHoldClassReferenceDecoration)
            continue;
        ClassReferenceFieldPath fieldPath;
        fieldPath.keys = prefix;
        for (UInt i = 0; i < decoration->getOperandCount(); i++)
            fieldPath.keys.add(cast<IRStructKey>(decoration->getOperand(i)));
        fieldPath.isDependent = op == kIROp_MayHoldClassReferenceDecoration;
        fieldPaths.add(fieldPath);
    }

    // `addDecoration` puts a new decoration in front of the earlier ones. We restore the order
    // in which lowering added them, the order of the field declarations, so that a diagnostic
    // about several unassigned parts names the one that is declared first.
    fieldPaths.reverse();
    return fieldPaths;
}

// Return the class reference field paths of a value of `compositeType`, a struct or class type:
// those of each of its fields, with the key of the field in front.
List<ClassReferenceFieldPath> getClassReferenceFieldPathsOfCompositeType(IRInst* compositeType)
{
    List<ClassReferenceFieldPath> fieldPaths;
    FieldPath prefix;
    for (auto field : getFieldsOfAggregate(compositeType))
    {
        prefix.add(field->getKey());
        fieldPaths.addRange(getClassReferenceFieldPathsFromDecorations(field->getKey(), prefix));
        prefix.removeLast();
    }
    return fieldPaths;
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

// Return the effect of `kind` on the tracked parts of `storage` that the address `path` covers.
// A write through `path` assigns the parts at or below it, but a write into a tracked part does
// not assign that part. A read through `path` observes every tracked part that overlaps it.
UseEffect makeEffect(TrackedStorage const& storage, UseEffect::Kind kind, FieldPath const& path)
{
    UseEffect effect;
    effect.kind = kind;
    effect.path = path;
    for (Index i = 0; i < storage.fieldPaths.getCount(); i++)
    {
        auto const& fieldPath = storage.fieldPaths[i].keys;
        bool isAffected = kind == UseEffect::Kind::Assign
                              ? isPathPrefix(path, fieldPath)
                              : isPathPrefix(path, fieldPath) || isPathPrefix(fieldPath, path);
        if (isAffected)
            effect.fieldPathIndices.add(i);
    }
    if (kind == UseEffect::Kind::Assign && effect.fieldPathIndices.getCount() == 0)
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

// Return whether a store or an `out` argument writes to `address` or to a part of it.
bool isWrittenThrough(IRInst* address)
{
    for (auto use = address->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        if (auto store = as<IRStore>(user); store && store->getPtr() == address)
            return true;
        if (auto call = as<IRCall>(user);
            call && isPassedToOutParam(call, UInt(use - call->getOperands())))
            return true;
        bool isAddressOfPart = as<IRFieldAddress>(user) || user->getOp() == kIROp_GetElementPtr;
        if (isAddressOfPart && user->getOperand(0) == address && isWrittenThrough(user))
            return true;
    }
    return false;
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

    // Taking the address of an element does not assign the array, so it counts as a read of
    // the array. `counters[0] = a;` takes it in order to write the element, which we report as
    // an array that is initialized by element, while `counters[0].value` only reads the array.
    auto effect = makeEffect(storage, UseEffect::Kind::Read, path);
    effect.isElementWrite =
        user->getOp() == kIROp_GetElementPtr && operandIndex == 0 && isWrittenThrough(user);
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

    // Says, for each entry of `storage.fieldPaths`, whether the part is assigned.
    using FieldPathSet = List<bool>;

    FieldPathSet makeFieldPathSet(bool value) const
    {
        FieldPathSet set;
        set.setCount(storage.fieldPaths.getCount());
        for (Index i = 0; i < set.getCount(); i++)
            set[i] = value;
        return set;
    }

    static bool areFieldPathSetsEqual(FieldPathSet const& left, FieldPathSet const& right)
    {
        for (Index i = 0; i < left.getCount(); i++)
        {
            if (left[i] != right[i])
                return false;
        }
        return true;
    }

    // Apply the effects of `inst` on `assigned`, and, if `diagnose` is true, report each use of
    // a part that `assigned` does not contain. We apply reads before assignments, because a
    // store reads its value operand before it writes its address operand: consider
    // `next = this;` in a constructor, where `this` escapes before `next` is assigned.
    void applyInst(IRInst* inst, FieldPathSet& assigned, bool diagnose)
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
                    diagnoseUnassignedFieldPaths(inst, effect, assigned);
                break;
            }
        }

        if (storage.isHandedOverAtEveryReturn() && as<IRReturn>(inst) && diagnose)
            diagnoseUnassignedFieldPaths(
                inst,
                makeEffect(storage, UseEffect::Kind::Return, FieldPath()),
                assigned);

        for (auto const& assignment : assignments)
        {
            for (auto fieldPathIndex : assignment.fieldPathIndices)
                assigned[fieldPathIndex] = true;
        }
    }

    // Report, or record for the specializations of the function, each part that `inst` uses as
    // `effect` describes and that `assigned` does not contain.
    void diagnoseUnassignedFieldPaths(
        IRInst* inst,
        UseEffect const& effect,
        FieldPathSet const& assigned)
    {
        // One report covers every unassigned part of an `out` parameter or a variable, and it
        // names the first of them. A part that certainly holds a class reference makes the
        // checks of the dependent parts redundant.
        if (storage.isNamed())
        {
            for (auto fieldPathIndex : effect.fieldPathIndices)
            {
                if (assigned[fieldPathIndex] || storage.fieldPaths[fieldPathIndex].isDependent)
                    continue;
                reportViolation(sink, makeViolation(inst, effect, fieldPathIndex));
                return;
            }
        }

        for (auto fieldPathIndex : effect.fieldPathIndices)
        {
            if (assigned[fieldPathIndex])
                continue;
            auto violation = makeViolation(inst, effect, fieldPathIndex);
            if (storage.fieldPaths[fieldPathIndex].isDependent)
                deferViolation(inst, violation, fieldPathIndex);
            else
                reportViolation(sink, violation);
        }
    }

    // Emit a `DeferredClassReferenceCheck` for `violation` of the dependent part at
    // `fieldPathIndex` in front of `inst`, the instruction that commits it.
    void deferViolation(IRInst* inst, Violation const& violation, Index fieldPathIndex)
    {
        // The check is in the block of `inst`, so it goes away with `inst` if the type arguments
        // make that block unreachable.
        IRBuilder builder(func);
        builder.setInsertBefore(inst);

        // Specialization turns the type operand into the concrete type of the storage, from
        // which `checkSpecializedClassReferenceInitialization` finds out whether the part holds
        // a class reference.
        List<IRInst*> operands;
        operands.add(storage.valueType);
        operands.add(builder.getIntValue(builder.getIntType(), IRIntegerValue(violation.kind)));
        operands.add(builder.getStringValue(violation.name.getUnownedSlice()));


        // The operand for the name of the constructed type is empty for a violation whose
        // diagnostic does not name it.
        String constructedTypeName;
        if (violation.namesConstructedType())
            constructedTypeName = violation.getConstructedTypeName();
        operands.add(builder.getStringValue(constructedTypeName.getUnownedSlice()));

        for (auto key : storage.fieldPaths[fieldPathIndex].keys)
            operands.add(key);
        auto check = builder.emitIntrinsicInst(
            builder.getVoidType(),
            kIROp_DeferredClassReferenceCheck,
            operands.getCount(),
            operands.getBuffer());
        check->sourceLoc = violation.location;
    }

    // Return the name of the storage as written in source.
    String getStorageName() const
    {
        StringBuilder name;
        printDiagnosticArg(name, storage.base);
        if (name.getLength() == 0)
            name << "<unnamed>";
        return name.produceString();
    }

    SourceLoc getLocation(IRInst* inst)
    {
        if (inst->sourceLoc.isValid())
            return inst->sourceLoc;
        return func->sourceLoc;
    }

    // Return the violation that `inst` commits by using the part at `fieldPathIndex`, which is
    // unassigned, as `effect` describes.
    Violation makeViolation(IRInst* inst, UseEffect const& effect, Index fieldPathIndex)
    {
        Violation violation;
        violation.location = getLocation(inst);

        if (effect.isElementWrite)
        {
            violation.kind = Violation::Kind::ArrayInitializedByElement;
            StringBuilder name;
            if (storage.isNamed())
            {
                name << getStorageName();
                if (effect.path.getCount() != 0)
                    name << "." << getPathName(effect.path);
            }
            else
            {
                name << getPathName(effect.path);
            }
            violation.name = name.produceString();
            return violation;
        }

        auto const& fieldPath = storage.fieldPaths[fieldPathIndex].keys;
        if (storage.kind == TrackedStorage::Kind::OutParam)
        {
            violation.kind = effect.kind == UseEffect::Kind::Return
                                 ? Violation::Kind::OutParameterNotAssigned
                                 : Violation::Kind::OutParameterUsedBeforeAssignment;
            violation.name = getStorageName();
            violation.setPartPath(fieldPath);
            return violation;
        }

        if (storage.kind == TrackedStorage::Kind::LocalVar)
        {
            violation.kind = Violation::Kind::VariableUsedBeforeAssignment;
            violation.name = getStorageName();
            violation.setPartPath(fieldPath);
            return violation;
        }

        violation.name = getPathName(fieldPath);

        if (effect.kind == UseEffect::Kind::Return)
        {
            if (isSynthesizedConstructor)
            {
                // A synthesized constructor has no source of its own, so we point at the field.
                violation.kind = Violation::Kind::SynthesizedConstructorDoesNotInitializeField;
                violation.setConstructedTypeName(getTypeName(constructedType));
                SourceLoc loc = fieldPath.getCount() ? fieldPath[0]->sourceLoc : SourceLoc();
                if (!loc.isValid())
                    loc = constructedType->sourceLoc;
                if (!loc.isValid())
                    loc = func->sourceLoc;
                violation.location = loc;
            }
            else
            {
                violation.kind = Violation::Kind::ConstructorDoesNotInitializeField;
            }
        }
        else if (effect.path.getCount() == 0)
        {
            violation.kind = Violation::Kind::ConstructedValueUsedBeforeFieldInitialization;
        }
        else
        {
            violation.kind = Violation::Kind::FieldUsedBeforeInitialization;
        }
        return violation;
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

    // Compute, for each block, the parts that are assigned on every path from the entry to the
    // start of the block, and then report each use that is not covered. A block that no path
    // reaches keeps every part assigned, so we report nothing in it.
    void check()
    {
        Dictionary<IRBlock*, FieldPathSet> assignedAtEnd;
        auto entry = func->getFirstBlock();
        for (auto block : func->getBlocks())
            assignedAtEnd[block] = makeFieldPathSet(true);

        auto computeAssignedAtStart = [&](IRBlock* block)
        {
            if (block == entry)
                return makeFieldPathSet(false);
            FieldPathSet assigned = makeFieldPathSet(true);
            for (auto pred : block->getPredecessors())
            {
                if (!canBranchTo(pred, block))
                    continue;
                auto& predAssigned = assignedAtEnd[pred];
                for (Index i = 0; i < assigned.getCount(); i++)
                    assigned[i] = assigned[i] && predAssigned[i];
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
                if (!areFieldPathSetsEqual(assigned, assignedAtEnd[block]))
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
        if (as<IRClassDataType>(constructedType))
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

    auto checkStorage =
        [&](TrackedStorage::Kind kind, IRInst* base, IRType* valueType, IRInst* constructedType)
    {
        ClassReferenceInitializationChecker checker;
        checker.func = func;
        checker.sink = sink;
        checker.storage.kind = kind;
        checker.storage.base = base;
        checker.storage.valueType = valueType;
        if (kind == TrackedStorage::Kind::ClassUnderConstruction)
            checker.storage.referenceVar = findReferenceVar(base);
        checker.storage.fieldPaths = getClassReferenceFieldPathsOfCompositeType(constructedType);
        if (checker.storage.fieldPaths.getCount() == 0)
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
                valueType,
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
            func->getResultType(),
            constructedType);
    }
}

// Check the storage `base` of `func`, an `out` parameter or a local variable, if lowering
// decorated it with a part that holds a class reference.
void checkNamedStorage(IRFunc* func, DiagnosticSink* sink, TrackedStorage::Kind kind, IRInst* base)
{
    ClassReferenceInitializationChecker checker;
    checker.storage.fieldPaths = getClassReferenceFieldPathsFromDecorations(base);
    if (checker.storage.fieldPaths.getCount() == 0)
        return;
    checker.func = func;
    checker.sink = sink;
    checker.storage.kind = kind;
    checker.storage.base = base;
    checker.storage.valueType = cast<IRPtrTypeBase>(base->getDataType())->getValueType();
    checker.check();
}

void checkOutParams(IRFunc* func, DiagnosticSink* sink)
{
    // The return destination of a constructor is checked as the value under construction.
    IRParam* returnDestination = nullptr;
    if (func->findDecoration<IRConstructorDecoration>())
        returnDestination = findReturnDestinationParam(func);

    for (auto param : func->getParams())
    {
        if (param != returnDestination)
            checkNamedStorage(func, sink, TrackedStorage::Kind::OutParam, param);
    }
}

// Check each local variable of `func` that lowering decorated: one that is declared without an
// initializer and that holds a class reference, such as `Counter counter;` or `T result;`.
void checkLocalVars(IRFunc* func, DiagnosticSink* sink)
{
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (auto var = as<IRVar>(inst))
                checkNamedStorage(func, sink, TrackedStorage::Kind::LocalVar, var);
        }
    }
}

void checkFunc(IRFunc* func, DiagnosticSink* sink)
{
    if (!func->getFirstBlock())
        return;
    checkConstructor(func, sink);
    checkOutParams(func, sink);
    checkLocalVars(func, sink);
}

// The class references that a value of a specialized IR type holds, as `HeldClassReferenceKind`
// describes them for AST types. The enumerators are ordered so that the larger of two kinds
// describes a value that holds the references of both.
enum class HeldReferenceKind
{
    None,
    Optional,
    Required,
};

// Classifies specialized IR types by the class references that their values hold, and remembers
// the kind of each type it has classified.
struct SpecializedTypeClassifier
{
    Dictionary<IRType*, HeldReferenceKind> knownKinds;

    // Return the kind of class reference that a value of `type` holds. A type that
    // specialization left unresolved, such as a type parameter, counts as holding none.
    HeldReferenceKind getKind(IRType* type)
    {
        for (;;)
        {
            if (auto attributedType = as<IRAttributedType>(type))
                type = attributedType->getBaseType();
            else if (auto rateQualifiedType = as<IRRateQualifiedType>(type))
                type = rateQualifiedType->getValueType();
            else
                break;
        }
        if (!type)
            return HeldReferenceKind::None;
        if (auto knownKind = knownKinds.tryGetValue(type))
            return *knownKind;

        // A struct cannot contain itself by value, and we do not walk into the object that a
        // class reference refers to, so the walk below ends. The entry we record first stands
        // for a type that we are still visiting, which contributes nothing new.
        knownKinds[type] = HeldReferenceKind::None;

        auto kind = HeldReferenceKind::None;
        auto addMember = [&](IRType* memberType)
        {
            auto memberKind = getKind(memberType);
            if (memberKind > kind)
                kind = memberKind;
        };

        if (as<IRClassRefType>(type) || as<IRRuntimeArrayObjectType>(type))
        {
            // `RuntimeArrayObject<T>` is a class, so a value of it is a class reference as well.
            kind = HeldReferenceKind::Required;
        }
        else if (auto optionalType = as<IROptionalType>(type))
        {
            // `none` is a value of `Optional<Counter>`, so every reference that the value type
            // holds is optional here.
            addMember(optionalType->getValueType());
            if (kind != HeldReferenceKind::None)
                kind = HeldReferenceKind::Optional;
        }
        else if (auto arrayType = as<IRArrayTypeBase>(type))
        {
            addMember(arrayType->getElementType());
        }
        else if (auto tupleType = as<IRTupleType>(type))
        {
            for (UInt i = 0; i < tupleType->getOperandCount(); i++)
            {
                auto operand = tupleType->getOperand(i);
                if (as<IRAttr>(operand))
                    break;
                addMember((IRType*)operand);
            }
        }
        else if (auto structType = as<IRStructType>(type))
        {
            for (auto field : structType->getFields())
                addMember(field->getFieldType());
        }
        knownKinds[type] = kind;
        return kind;
    }
};

// The operands of a `DeferredClassReferenceCheck` from this index on are the keys of the path
// to the part that the check is about.
const UInt kFirstKeyOperandOfDeferredCheck = 4;

// Return the type of the part of the storage that `check` is about, or null if the type of the
// storage is not specialized far enough to have the fields on the path to that part.
IRType* getTypeOfCheckedPart(IRDeferredClassReferenceCheck* check)
{
    IRType* type = check->getStorageType();
    for (UInt i = kFirstKeyOperandOfDeferredCheck; i < check->getOperandCount(); i++)
    {
        // The storage of a class under construction is the instance that the reference refers
        // to. Only the storage as a whole can be one, because a field that holds a reference
        // is a single slot; see `collectSlots`.
        IRInst* aggregateType = type;
        if (auto classRefType = as<IRClassRefType>(type))
            aggregateType = classRefType->getClassDataType();
        if (!as<IRStructType>(aggregateType) && !as<IRClassDataType>(aggregateType))
            return nullptr;
        IRType* fieldType = nullptr;
        for (auto field : getFieldsOfAggregate(aggregateType))
        {
            if (field->getKey() == check->getOperand(i))
            {
                fieldType = field->getFieldType();
                break;
            }
        }
        // Specialization keeps the field keys of a struct, so the key that the generic
        // recorded is the key of one of the fields.
        SLANG_RELEASE_ASSERT(fieldType);
        type = fieldType;
    }
    return type;
}

// Report each `DeferredClassReferenceCheck` in `code` whose part of the storage holds a class
// reference now that its type is concrete, and remove the checks.
void reportDeferredChecks(
    SpecializedTypeClassifier& classifier,
    IRGlobalValueWithCode* code,
    DiagnosticSink* sink)
{
    // A check that is still in `code` is in a block that the type arguments left reachable.
    // Consider:
    //
    //     T choose<T : IValue>(T a)
    //     {
    //         if (a is Counter)
    //             return a;
    //         T value;
    //         return value;
    //     }
    //
    // `checkClassReferenceInitialization` emits the check in front of `return value;`. In
    // `choose<Counter>` the type test is true, so simplification removes the block of
    // `return value;` and the check with it, and nothing is reported. In `choose<Other>`, with
    // `Other` another class, the block stays and the check is reported.
    List<IRDeferredClassReferenceCheck*> checks;
    for (auto block : code->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (auto check = as<IRDeferredClassReferenceCheck>(inst))
                checks.add(check);
        }
    }

    // A use of an `out` parameter or a variable has one check for each unassigned part. We
    // report the use once, for the first of those parts that holds a class reference.
    HashSet<String> reported;
    for (auto check : checks)
    {
        auto partType = getTypeOfCheckedPart(check);
        if (partType && classifier.getKind(partType) != HeldReferenceKind::None)
        {
            Violation violation;
            violation.kind = Violation::Kind(getIntVal(check->getViolationKindOperand()));
            violation.name = check->getNameOperand()->getStringSlice();
            if (violation.isAboutPartOfNamedStorage())
            {
                FieldPath partPath;
                for (UInt i = kFirstKeyOperandOfDeferredCheck; i < check->getOperandCount(); i++)
                    partPath.add(cast<IRStructKey>(check->getOperand(i)));
                violation.setPartPath(partPath);
            }
            if (violation.namesConstructedType())
            {
                violation.setConstructedTypeName(check->getTypeNameOperand()->getStringSlice());
            }
            violation.location = check->sourceLoc.isValid() ? check->sourceLoc : code->sourceLoc;

            StringBuilder key;
            key << Int(violation.kind) << ":" << violation.location.getRaw() << ":"
                << violation.name;
            if (reported.add(key.produceString()))
            {
                reportViolation(sink, violation);

                // The error depends on the type arguments, so we show which call the
                // specialization is for.
                diagnoseCallStack(check, sink);
            }
        }
        check->removeAndDeallocate();
    }
}

// Report each value in `code` that holds a required class reference and is default-constructed.
void checkDefaultConstructedValues(
    SpecializedTypeClassifier& classifier,
    IRGlobalValueWithCode* code,
    DiagnosticSink* sink)
{
    // Consider a generic function that is called as `makeDefault<Counter>()`:
    //
    //     T makeDefault<T>()
    //     {
    //         T result = {};
    //         return result;
    //     }
    //
    // `{}`, `__default<T>()` and an element that an initializer list omits all lower to a
    // `defaultConstruct`, which the specialization keeps with the type `Counter`. A class
    // reference has no default value, because only `new` creates the object it refers to, so no
    // pass can replace the instruction with a value. A type that holds only optional references
    // has `none` as its default value.
    for (auto block : code->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() != kIROp_DefaultConstruct || !inst->hasUses())
                continue;
            if (classifier.getKind(inst->getDataType()) != HeldReferenceKind::Required)
                continue;
            sink->diagnose(Diagnostics::ClassReferenceDefaultInitialized{
                .typeName = getTypeName(inst->getDataType()),
                .location = inst->sourceLoc.isValid() ? inst->sourceLoc : code->sourceLoc,
            });
            diagnoseCallStack(inst, sink);
        }
    }
}

// Return whether `inst` is a value at module scope that holds a class reference, which makes it
// the value of a constant or a part of one.
bool isConstantValueHoldingClassReference(
    SpecializedTypeClassifier& classifier,
    IRModule* module,
    IRInst* inst)
{
    // A global parameter is storage that the host provides, not a constant.
    if (inst->getParent() != module->getModuleInst() || as<IRGlobalParam>(inst))
        return false;
    return classifier.getKind(inst->getDataType()) != HeldReferenceKind::None;
}

// Report each constant of `module` whose value holds a class reference.
void checkConstants(SpecializedTypeClassifier& classifier, IRModule* module, DiagnosticSink* sink)
{
    // Consider a generic type that is used as `Registry<Counter>`, with `Counter` a class:
    //
    //     struct Registry<T : IMake>
    //     {
    //         static const T first = T.make();
    //     }
    //
    // Semantic checking rejects a `static const` variable whose type it can see holds a class
    // reference (E31233), and `T` is not such a type. A constant is not storage, so no code
    // retains or releases what it holds, and its value is repeated at each use, while an object
    // exists once and is created when the program runs. `replaceGlobalConstants` has replaced
    // each constant with its value, so the constant of `Registry<Counter>` is the call of
    // `Counter.make` at module scope here, whose type is a class reference.
    //
    // A value at module scope can be a part of another one, as each call is in
    // `static const Pair<T> both = Pair<T>(T.make(), T.make());`. We report the whole value,
    // which is the one that no other value holding a class reference uses.
    for (auto inst : module->getGlobalInsts())
    {
        if (!isConstantValueHoldingClassReference(classifier, module, inst))
            continue;
        bool isPartOfReportedValue = false;
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            if (isConstantValueHoldingClassReference(classifier, module, use->getUser()))
            {
                isPartOfReportedValue = true;
                break;
            }
        }
        if (isPartOfReportedValue)
            continue;
        sink->diagnose(Diagnostics::ConstantHoldsClassReference{
            .typeName = getTypeName(inst->getDataType()),
            .location = inst->sourceLoc,
        });
    }
}
} // namespace

void checkClassReferenceInitialization(IRModule* module, DiagnosticSink* sink)
{
    // A required class reference always refers to an object and an optional one is `none` or
    // refers to an object, while storage that was never assigned holds neither, so we require
    // the following on every control-flow path:
    //
    // - A constructor initializes each field that holds a class reference before it returns.
    //   Until that field is initialized, the constructor neither reads it nor uses the value
    //   under construction in any other way, for example by passing `this` to a function.
    // - A function assigns each `out` parameter that holds a class reference before it returns,
    //   and does not read the parameter before assigning it.
    // - A function assigns each local variable that holds a class reference before it reads the
    //   variable.
    //
    // Storage of a struct type is assigned as a whole or one field at a time: `Pair pair;` and
    // `out Pair pair` are both assigned after `pair.first = a; pair.second = b;`. Only the
    // fields that hold a class reference are tracked, so a field such as `int count;` that is
    // never assigned is left to the warnings about uninitialized values. An array is assigned
    // as a whole: writing its elements one at a time does not count as initializing it (E41044).
    //
    // In a constructor, a field such as `Optional<Counter> spare;` passes without an explicit
    // assignment, because the default constructor of `Optional` gives it an initializer that
    // every constructor runs; `Optional<Counter> spares[2];` has no such initializer and needs
    // one. A variable `Holder holder;` runs no field initializer, so each of its fields that
    // holds a class reference, whether or not the reference is wrapped in `Optional<>`, is
    // unassigned until the function assigns it.
    //
    // Lowering decorates fields, parameters and variables with the parts of them that hold a
    // class reference (`addHoldsClassReferenceDecorationsOnVarOrParam`), because the AST type of
    // the storage is needed to decide it.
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

void checkSpecializedClassReferenceInitialization(IRModule* module, DiagnosticSink* sink)
{
    // Consider:
    //
    //     T pick<T>(bool flag, T a)
    //     {
    //         T result;
    //         if (flag)
    //             result = a;
    //         return result;
    //     }
    //     ...
    //     Counter counter = pick<Counter>(false, other);
    //
    // Semantic checking requires an initializer for a variable whose type it can see holds a
    // class reference, and `T` is not such a type, so `pick<Counter>(false, other)` would return
    // a reference that was never assigned. Once the type arguments are known, we report three
    // things:
    //
    // - Each violation that `checkClassReferenceInitialization` recorded for the generic, if
    //   the storage it is about holds a class reference in this specialization and the
    //   instruction that commits the violation is still reachable. `pick<Counter>` is reported
    //   (E41046), and `pick<float>` is not.
    // - Each use of a default-constructed value that holds a required class reference (E41047),
    //   such as `T value = {};` with `T` a class, or an element that an initializer list omits.
    // - Each constant whose value holds a class reference (E41049), such as
    //   `static const T first = T.make();` with `T` a class.
    //
    // The `Optional` types of the module tell an optional reference from a required one. A type
    // parameter that is bound only at run time, as in dynamic dispatch through an interface,
    // stays unchecked.
    SpecializedTypeClassifier classifier;
    for (auto inst : module->getGlobalInsts())
    {
        // A generic that is still in the module was not specialized, so its types are not
        // concrete and no code runs it as it is.
        auto code = as<IRGlobalValueWithCode>(inst);
        if (!code || as<IRGeneric>(code))
            continue;
        reportDeferredChecks(classifier, code, sink);
        checkDefaultConstructedValues(classifier, code, sink);
    }
    checkConstants(classifier, module, sink);
}

} // namespace Slang
