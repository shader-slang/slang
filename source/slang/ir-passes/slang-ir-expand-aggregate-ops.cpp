// slang-ir-expand-aggregate-ops.cpp
#include "slang-ir-expand-aggregate-ops.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
namespace
{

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
    ExpandAggregateOpsContext(IRModule* module, const ElementwiseOpPolicy& policy)
        : m_module(module), m_policy(policy)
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
    /// used. Every other value gets the instruction itself. The elements are visited in the
    /// order that the policy gives for `op`.
    void emitElementwiseOp(IRBuilder& builder, IROp op, IRInst* value)
    {
        auto type = (IRType*)unwrapAttributedType(value->getDataType());
        const bool reverse = m_policy.visitsElementsInReverse(op);
        switch (type->getOp())
        {
        case kIROp_StructType:
            {
                List<IRStructField*> fields;
                for (auto field : cast<IRStructType>(type)->getFields())
                    fields.add(field);
                if (reverse)
                    fields.reverse();
                for (auto field : fields)
                {
                    auto fieldType = field->getFieldType();
                    if (!m_policy.doesOpAffectType(op, fieldType))
                        continue;
                    emitElementwiseOp(
                        builder,
                        op,
                        builder.emitFieldExtract(fieldType, value, field->getKey()));
                }
                return;
            }
        case kIROp_TupleType:
            {
                const UInt elementCount = type->getOperandCount();
                for (UInt i = 0; i < elementCount; i++)
                {
                    const UInt index = reverse ? elementCount - 1 - i : i;
                    auto elementType = (IRType*)type->getOperand(index);
                    if (!m_policy.doesOpAffectType(op, elementType))
                        continue;
                    emitElementwiseOp(
                        builder,
                        op,
                        builder.emitGetTupleElement(elementType, value, index));
                }
                return;
            }
        case kIROp_ArrayType:
            {
                auto arrayType = cast<IRArrayType>(type);
                if (!m_policy.doesOpAffectType(op, arrayType->getElementType()))
                    return;
                auto helper = getArrayHelper(op, arrayType);
                builder.emitCallInst(builder.getVoidType(), helper, 1, &value);
                return;
            }
        default:
            SLANG_ASSERT(m_policy.doesOpAffectType(op, type));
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

        // The counter runs from zero up to the element count, and an instruction that visits
        // the elements in reverse reaches the last element first.
        bodyBlock->insertAtEnd(func);
        builder.setInsertInto(bodyBlock);
        IRInst* elementIndex = builder.emitLoad(counter);
        if (m_policy.visitsElementsInReverse(op))
        {
            elementIndex = builder.emitSub(
                intType,
                builder.getIntValue(intType, elementCount->getValue() - 1),
                elementIndex);
        }
        emitElementwiseOp(builder, op, builder.emitElementExtract(array, elementIndex));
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
                    if (!m_policy.isElementwiseOp(inst->getOp()))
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
    const ElementwiseOpPolicy& m_policy;
    Dictionary<ArrayHelperKey, IRFunc*> m_arrayHelpers;
};

} // namespace

void expandAggregateOps(IRModule* module, const ElementwiseOpPolicy& policy)
{
    ExpandAggregateOpsContext context(module, policy);
    context.processModule();
}

} // namespace Slang
