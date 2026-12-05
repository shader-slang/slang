// slang-ir-expand-aggregate-ops.cpp
#include "slang-ir-expand-aggregate-ops.h"

#include "slang-ir-explicit-ownership.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
namespace
{

// ## The element-wise instructions
//
// The two functions below are the only places that name particular opcodes. The rest of the
// pass works for any instruction that takes one operand and returns nothing.

/// Return whether `op` is an instruction that the pass expands: one whose effect on an aggregate
/// is its effect on every element of the aggregate.
bool isElementwiseOp(IROp op)
{
    switch (op)
    {
    case kIROp_Retain:
    case kIROp_Release:
        return true;
    default:
        return false;
    }
}

/// Return whether the element-wise instruction `op` does anything to a value of `type`. The pass
/// emits nothing for an element that the instruction does not affect, such as the `int` field of
/// a struct that is released.
bool doesElementwiseOpAffectType(IROp op, IRType* type)
{
    switch (op)
    {
    case kIROp_Retain:
    case kIROp_Release:
        return holdsCountedReferences(type);
    default:
        SLANG_UNEXPECTED("not an element-wise instruction");
    }
}

/// Identifies the function that applies `op` to every element of an array of type `arrayType`.
struct ArrayHelperKey
{
    IROp op;
    IRArrayType* arrayType;

    bool operator==(ArrayHelperKey const& other) const
    {
        return op == other.op && arrayType == other.arrayType;
    }
    HashCode getHashCode() const
    {
        return combineHash(Slang::getHashCode(Int(op)), Slang::getHashCode(arrayType));
    }
};

struct ExpandAggregateOpsContext
{
    explicit ExpandAggregateOpsContext(IRModule* module)
        : m_module(module)
    {
    }

    /// Return whether a value of `type` has elements that an element-wise instruction is
    /// applied to one by one.
    static bool isAggregateType(IRType* type)
    {
        switch (type->getOp())
        {
        case kIROp_StructType:
        case kIROp_TupleType:
        case kIROp_ArrayType:
            return true;
        default:
            return false;
        }
    }

    /// Emit the element-wise instruction `op` for `value`.
    ///
    /// A struct or a tuple is visited element by element, skipping the elements that `op` does
    /// not affect, so releasing a `Holder` releases its `node` field. An array is visited by a
    /// generated function with a loop, so an array of any length needs one call where it is
    /// used. Every other value gets the instruction itself.
    void emitElementwiseOp(IRBuilder& builder, IROp op, IRInst* value)
    {
        auto type = (IRType*)unwrapAttributedType(value->getDataType());
        switch (type->getOp())
        {
        case kIROp_StructType:
            for (auto field : cast<IRStructType>(type)->getFields())
            {
                auto fieldType = field->getFieldType();
                if (!doesElementwiseOpAffectType(op, fieldType))
                    continue;
                emitElementwiseOp(
                    builder,
                    op,
                    builder.emitFieldExtract(fieldType, value, field->getKey()));
            }
            return;
        case kIROp_TupleType:
            for (UInt i = 0; i < type->getOperandCount(); i++)
            {
                auto elementType = (IRType*)type->getOperand(i);
                if (!doesElementwiseOpAffectType(op, elementType))
                    continue;
                emitElementwiseOp(builder, op, builder.emitGetTupleElement(elementType, value, i));
            }
            return;
        case kIROp_ArrayType:
            {
                auto arrayType = cast<IRArrayType>(type);
                if (!doesElementwiseOpAffectType(op, arrayType->getElementType()))
                    return;
                auto helper = getArrayHelper(op, arrayType);
                builder.emitCallInst(builder.getVoidType(), helper, 1, &value);
                return;
            }
        default:
            SLANG_ASSERT(doesElementwiseOpAffectType(op, type));
            builder.emitIntrinsicInst(builder.getVoidType(), op, 1, &value);
            return;
        }
    }

    /// Return a function that applies `op` to every element of an array of type `arrayType`.
    ///
    /// For example, releasing a `Node[64]` calls a function whose loop releases each element.
    /// One function per instruction and array type is created on demand.
    IRFunc* getArrayHelper(IROp op, IRArrayType* arrayType)
    {
        ArrayHelperKey key = {op, arrayType};
        if (auto helper = m_arrayHelpers.tryGetValue(key))
            return *helper;

        // An array whose elements an element-wise instruction affects has a known element
        // count once the code is specialized.
        auto elementCount = as<IRIntLit>(arrayType->getElementCount());
        SLANG_RELEASE_ASSERT(elementCount);

        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        IRType* paramType = arrayType;
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(1, &paramType, builder.getVoidType()));
        StringBuilder name;
        name << "_" << getIROpInfo(op).name << "ArrayElements";
        builder.addNameHintDecoration(func, name.getUnownedSlice());
        builder.setInsertInto(func);
        builder.emitBlock();
        auto array = builder.emitParam(paramType);

        // The loop counter lives in a variable rather than a block parameter; `eliminatePhis`
        // would turn a block parameter into the same variable.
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
        emitElementwiseOp(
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

        m_arrayHelpers[key] = func;
        return func;
    }

    void processModule()
    {
        // We collect the instructions first, because expanding one of them creates the array
        // helper functions at the end of the module, and those are already expanded.
        List<IRInst*> aggregateOps;
        for (auto globalInst : m_module->getGlobalInsts())
        {
            auto code = as<IRGlobalValueWithCode>(globalInst);
            if (!code)
                continue;
            for (auto block : code->getBlocks())
            {
                for (auto inst : block->getChildren())
                {
                    if (!isElementwiseOp(inst->getOp()))
                        continue;
                    auto operandType = inst->getOperand(0)->getDataType();
                    if (isAggregateType((IRType*)unwrapAttributedType(operandType)))
                        aggregateOps.add(inst);
                }
            }
        }

        IRBuilder builder(m_module);
        for (auto inst : aggregateOps)
        {
            builder.setInsertBefore(inst);
            emitElementwiseOp(builder, inst->getOp(), inst->getOperand(0));
            inst->removeAndDeallocate();
        }
    }

    IRModule* m_module;
    Dictionary<ArrayHelperKey, IRFunc*> m_arrayHelpers;
};

} // namespace

void expandAggregateOps(IRModule* module)
{
    ExpandAggregateOpsContext context(module);
    context.processModule();
}

} // namespace Slang
