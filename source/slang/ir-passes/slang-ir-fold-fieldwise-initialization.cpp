// slang-ir-fold-fieldwise-initialization.cpp
//
// A struct variable may be declared first and then assigned one field at a time:
//
//     struct Pair { Counter first; Counter second; }
//
//     Pair pair;
//     pair.first = a;
//     pair.second = b;
//     use(pair);
//
// Lowering emits a `var` followed by one store through a `get_field_addr` for each assignment:
//
//     %pair = var : Ptr<Pair>
//     %firstAddr = get_field_addr(%pair, first)
//     store(%firstAddr, %a)
//     %secondAddr = get_field_addr(%pair, second)
//     store(%secondAddr, %b)
//
// SSA construction promotes a variable only when every store writes the whole variable, so
// `%pair` stays in memory. When `Counter` is a class, that costs more than the memory:
// `insertExplicitOwnership` cannot tell that the stores are the first ones, so it starts the
// variable out with null references and makes each store load and release the reference that it
// overwrites.
//
// Once the stores have assigned every field, the variable holds the same value as after one
// store of a `makeStruct`, which is what this pass turns them into:
//
//     %pair = var : Ptr<Pair>
//     %value = makeStruct(%a, %b) : Pair
//     store(%pair, %value)
//
// The variable is then initialized by a single store, and SSA construction can promote it.
//
// We fold only the stores that initialize the variable, which are its first accesses in the block
// that declares it; `insertExplicitOwnership` recognizes the initializing store of a variable by
// the same condition. Stores that come later overwrite the references that the variable holds,
// and each of them releases the one it overwrites, so folding them would move those releases to
// another place in the code.
//
// We fold only variables whose type holds a counted reference, which exist only in host code,
// so the code that the other targets generate for a struct stays the way it is written.

#include "slang-ir-fold-fieldwise-initialization.h"

#include "slang-ir-explicit-ownership.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
namespace
{
// What the initializing stores have assigned to a struct variable or to one of its nested fields:
// nothing yet, one value for the whole part, or the fields of the part one at a time.
class AssignedPart
{
public:
    bool isUnassigned() const { return !m_value && m_fields.getCount() == 0; }
    bool isAssignedAsWhole() const { return m_value != nullptr; }
    bool isAssignedByField() const { return m_fields.getCount() != 0; }

    // Return whether the stores have assigned the whole part.
    bool isComplete() const
    {
        if (isAssignedAsWhole())
            return true;
        if (!isAssignedByField())
            return false;
        for (auto const& field : m_fields)
        {
            if (!field.isComplete())
                return false;
        }
        return true;
    }

    // Return the value that a store assigned to the part as a whole.
    IRInst* getValue() const
    {
        SLANG_ASSERT(isAssignedAsWhole());
        return m_value;
    }

    void assignAsWhole(IRInst* value)
    {
        SLANG_ASSERT(isUnassigned());
        m_value = value;
    }

    // Return what the stores have assigned to the field at `fieldIndex` of the part, which is
    // of a struct type with `fieldCount` fields and becomes a part that is assigned by field.
    AssignedPart& getFieldToAssign(Index fieldIndex, Index fieldCount)
    {
        SLANG_ASSERT(!isAssignedAsWhole());
        if (!isAssignedByField())
            m_fields.setCount(fieldCount);
        return m_fields[fieldIndex];
    }

    AssignedPart const& getField(Index fieldIndex) const
    {
        SLANG_ASSERT(isAssignedByField());
        return m_fields[fieldIndex];
    }

private:
    IRInst* m_value = nullptr;

    // What the stores have assigned to each field, in the order of the fields of the struct
    // type; empty unless the part is assigned by field.
    List<AssignedPart> m_fields;
};

// Return whether `use`, an argument of `call`, is passed to a parameter that refers to the
// argument only for the duration of the call.
bool isBorrowedByCall(IRCall* call, IRUse* use)
{
    auto funcType = as<IRFuncType>(call->getCallee()->getDataType());
    auto operandIndex = UInt(use - call->getOperands());
    if (!funcType || operandIndex < 1 || operandIndex - 1 >= funcType->getParamCount())
        return false;
    auto paramType = funcType->getParamType(operandIndex - 1);
    return as<IROutParamTypeBase>(paramType) || as<IRBorrowInParamType>(paramType);
}

// Folds the stores that initialize one struct variable field by field.
struct FieldwiseInitializationFolder
{
    IRVar* var;
    IRStructType* structType;

    // `var` and every `get_field_addr` that is based on it or on another one of these, which are
    // the addresses of the parts that a store can initialize.
    HashSet<IRInst*> fieldAddresses;

    // The instructions that read or write the variable, through `var` or through an address
    // derived from it.
    HashSet<IRInst*> accesses;

    // The initializing stores that we have followed, and what they have assigned so far.
    List<IRStore*> run;
    AssignedPart assigned;

    // Collect the instructions that access the variable through `address`, which is `var` or
    // the address of a part of it. Return false if a use hands the address to code that we do
    // not follow, which could then access the variable anywhere.
    bool collectAccesses(IRInst* address)
    {
        for (auto use = address->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            switch (user->getOp())
            {
            case kIROp_FieldAddress:
            case kIROp_GetElementPtr:
                // Computing the address of a part accesses nothing, but what uses that address
                // does, wherever the address itself is computed. Consider:
                //
                //     int* count = &table.counts[0];
                //     table.counts = { 1, 2 };
                //     int seen = *count;
                //     table.slot = c;
                //
                // The load through `count` reads the variable between the two stores, and
                // `count` is computed before the first of them.
                if (use != user->getOperands())
                    return false;
                if (user->getOp() == kIROp_FieldAddress && fieldAddresses.contains(address))
                    fieldAddresses.add(user);
                if (!collectAccesses(user))
                    return false;
                continue;

            case kIROp_DebugDeclare:
                // A debug declaration says where the variable lives and accesses nothing.
                continue;

            case kIROp_Load:
                break;

            case kIROp_Store:
                // A store of the address itself, as opposed to a store through it, lets
                // whatever loads that pointer reach the variable.
                if (use != cast<IRStore>(user)->getPtrUse())
                    return false;
                break;

            case kIROp_Call:
                if (!isBorrowedByCall(cast<IRCall>(user), use))
                    return false;
                break;

            default:
                return false;
            }

            accesses.add(user);
        }
        return true;
    }

    // If `store` writes to a field of the variable and the stores before it have not assigned
    // any part of that field, record the assignment and return true.
    bool tryAddToRun(IRStore* store)
    {
        // A store through any other address, such as that of an array element, writes only a
        // part of a field.
        if (!fieldAddresses.contains(store->getPtr()))
            return false;

        // The keys of the `get_field_addr` chain lead from the field back to the variable.
        List<IRStructKey*> reversedPath;
        for (IRInst* address = store->getPtr(); address != var;)
        {
            auto fieldAddress = cast<IRFieldAddress>(address);
            auto key = as<IRStructKey>(fieldAddress->getField());
            if (!key)
                return false;
            reversedPath.add(key);
            address = fieldAddress->getBase();
        }
        if (reversedPath.getCount() == 0)
            return false;

        AssignedPart* part = &assigned;
        IRType* partType = structType;
        for (Index i = reversedPath.getCount() - 1; i >= 0; i--)
        {
            // A store to a field of a part that already has a value would change that value,
            // which a single `makeStruct` cannot express.
            auto partStructType = as<IRStructType>(partType);
            if (!partStructType || part->isAssignedAsWhole())
                return false;

            Index fieldIndex = 0;
            Index fieldCount = 0;
            IRStructField* matchingField = nullptr;
            for (auto field : partStructType->getFields())
            {
                if (field->getKey() == reversedPath[i])
                {
                    matchingField = field;
                    fieldIndex = fieldCount;
                }
                fieldCount++;
            }
            if (!matchingField)
                return false;

            part = &part->getFieldToAssign(fieldIndex, fieldCount);
            partType = matchingField->getFieldType();
        }
        if (!part->isUnassigned())
            return false;
        part->assignAsWhole(store->getVal());
        run.add(store);
        return true;
    }

    // Return the value of type `type` that the stores have assigned to `part`.
    IRInst* emitAssignedValue(IRBuilder& builder, AssignedPart const& part, IRType* type)
    {
        if (part.isAssignedAsWhole())
            return part.getValue();
        List<IRInst*> fieldValues;
        Index fieldIndex = 0;
        for (auto field : cast<IRStructType>(type)->getFields())
        {
            fieldValues.add(
                emitAssignedValue(builder, part.getField(fieldIndex), field->getFieldType()));
            fieldIndex++;
        }
        return builder.emitMakeStruct(type, fieldValues);
    }

    // Replace the initializing stores, which have assigned every field, with one store of the
    // whole value at the place of the last of them.
    void foldRun()
    {
        auto lastStore = run.getLast();
        IRBuilder builder(var);
        builder.setInsertBefore(lastStore);
        IRBuilderSourceLocRAII sourceLocScope(&builder, lastStore->sourceLoc);
        builder.emitStore(var, emitAssignedValue(builder, assigned, structType));

        for (auto store : run)
        {
            auto address = store->getPtr();
            store->removeAndDeallocate();
            // A `get_field_addr` whose only use was the store is removed along with it.
            while (address != var && !address->hasUses())
            {
                auto base = cast<IRFieldAddress>(address)->getBase();
                address->removeAndDeallocate();
                address = base;
            }
        }
    }

    // Fold the stores that initialize the variable, if they assign every field.
    void process()
    {
        fieldAddresses.add(var);
        if (!collectAccesses(var))
            return;

        // The stores that initialize the variable are its first accesses in the block that
        // declares it, and `collectAccesses` has found every instruction that can access it.
        // The fields therefore hold the same values at the last of these stores whether each
        // store writes its field on its own or the last one writes them all, and nothing can
        // tell the difference before that store.
        //
        // We leave every later store alone, because it overwrites a value. Consider:
        //
        //     pair.first = c;
        //     log();
        //     pair.second = d;
        //
        // The first store releases the reference that it overwrites, which can destroy an
        // object, before `log()` runs. One store of the whole value in place of the second
        // store would release that reference after `log()`.
        for (auto inst = var->getNextInst(); inst; inst = inst->getNextInst())
        {
            if (!accesses.contains(inst))
                continue;

            // A read sees the fields that are assigned so far, and a second store to a field
            // overwrites the first, so either one ends the initialization.
            auto store = as<IRStore>(inst);
            if (!store || !tryAddToRun(store))
                return;
            if (assigned.isComplete())
            {
                foldRun();
                return;
            }
        }
    }
};

// Fold the field-wise initialization of every variable of `func` whose type is a struct that
// holds a counted reference; only for those does the ownership pass add work to separate stores.
// A variable whose first accesses do not assign every field is left as it is.
void foldFieldwiseInitializationInFunc(IRFunc* func, ExplicitOwnershipContext& ownershipContext)
{
    List<IRVar*> vars;
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            auto var = as<IRVar>(inst);
            if (!var)
                continue;
            auto structType = as<IRStructType>(var->getDataType()->getValueType());
            if (structType && holdsCountedReferences(ownershipContext, structType))
                vars.add(var);
        }
    }

    for (auto var : vars)
    {
        FieldwiseInitializationFolder folder;
        folder.var = var;
        folder.structType = cast<IRStructType>(var->getDataType()->getValueType());
        folder.process();
    }
}
} // namespace

void foldFieldwiseInitialization(IRModule* module)
{
    // The pass changes no type, so one context serves every function of the module.
    ExplicitOwnershipContext ownershipContext;
    for (auto inst : module->getGlobalInsts())
    {
        if (auto func = as<IRFunc>(inst))
            foldFieldwiseInitializationInFunc(func, ownershipContext);
    }
}

} // namespace Slang
