#include "slang-ir-lower-hgbc-buffer-element-access.h"

#include "slang-ir-inst-pass-base.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/slang-hgbc.h"

namespace Slang
{
namespace
{
/// Return whether `inst` computes the address of a part of the value at its base address operand.
bool isSubAddress(IRInst* inst)
{
    switch (inst->getOp())
    {
    case kIROp_FieldAddress:
    case kIROp_GetElementPtr:
        return true;
    default:
        return false;
    }
}

/// Lowers every access through one element address `buffer[index]` in host code.
struct BufferElementAccessLowering
{
    IRBuilder builder;
    IRRWStructuredBufferGetElementPtr* elementAddress;
    IRInst* buffer;
    IRType* elementType;
    IRInst* index = nullptr;

    explicit BufferElementAccessLowering(IRRWStructuredBufferGetElementPtr* inElementAddress)
        : builder(inElementAddress)
        , elementAddress(inElementAddress)
        , buffer(inElementAddress->getBase())
        , elementType(as<IRPtrTypeBase>(inElementAddress->getDataType())->getValueType())
    {
    }

    /// Emit an `HGBCAsm` block of `type` holding one `opcode` instruction, whose operands
    /// `emitOperands` creates inside the block.
    template<typename EmitOperands>
    IRInst* emitHGBCInstruction(IRType* type, HGBCOpcode opcode, const EmitOperands& emitOperands)
    {
        IRHGBCAsm* hgbcAsm = builder.emitHGBCAsm(type);
        IRBuilderInsertLocScope insertScope(&builder);
        builder.setInsertInto(hgbcAsm);
        List<IRInst*> operands;
        emitOperands(operands);
        builder.emitHGBCAsmInst(
            builder.getIntValue(builder.getUIntType(), IRIntegerValue(opcode)),
            operands);
        return hgbcAsm;
    }

    /// Emit a readback of the element, which waits for prior device work on the buffer.
    IRInst* emitReadBack()
    {
        return emitHGBCInstruction(
            elementType,
            HGBCOpcode::ReadBackBufferElement,
            [&](List<IRInst*>& operands)
            {
                operands.add(builder.emitHGBCAsmOperandType(elementType));
                operands.add(builder.emitHGBCAsmOperandResult());
                operands.add(builder.emitHGBCAsmOperandType(buffer->getDataType()));
                operands.add(builder.emitHGBCAsmOperandValue(buffer));
                operands.add(builder.emitHGBCAsmOperandValue(index));
            });
    }

    /// Emit an upload of `value` into the element through a one-element host array.
    void emitUpload(IRInst* value)
    {
        IRType* arrayType = builder.getType(kIROp_HGVMRuntimeArrayType, elementType);
        IRInst* zero = builder.getIntValue(builder.getUIntType(), 0);
        IRInst* one = builder.getIntValue(builder.getUIntType(), 1);
        IRInst* staging = emitHGBCInstruction(
            arrayType,
            HGBCOpcode::AllocateRuntimeArray,
            [&](List<IRInst*>& operands)
            {
                operands.add(builder.emitHGBCAsmOperandType(arrayType));
                operands.add(builder.emitHGBCAsmOperandResult());
                operands.add(builder.emitHGBCAsmOperandValue(one));
            });

        IRInst* stagingElementArgs[] = {staging, zero};
        IRInst* stagingElement = builder.emitIntrinsicInst(
            builder.getPtrType(elementType),
            kIROp_HGVMRuntimeArrayGetElementPtr,
            2,
            stagingElementArgs);
        builder.emitStore(stagingElement, value);

        emitHGBCInstruction(
            builder.getVoidType(),
            HGBCOpcode::CopyArrayRange,
            [&](List<IRInst*>& operands)
            {
                operands.add(builder.emitHGBCAsmOperandType(buffer->getDataType()));
                operands.add(builder.emitHGBCAsmOperandType(arrayType));
                operands.add(builder.emitHGBCAsmOperandValue(buffer));
                operands.add(builder.emitHGBCAsmOperandValue(index));
                operands.add(builder.emitHGBCAsmOperandValue(staging));
                operands.add(builder.emitHGBCAsmOperandValue(zero));
                operands.add(builder.emitHGBCAsmOperandValue(one));
            });
    }

    /// Collect the uses that access memory through `address`, which is the element address or a
    /// sub-address of it, and the sub-addresses in the order they are found.
    void collectAccesses(IRInst* address, List<IRUse*>& outAccesses, List<IRInst*>& outSubAddresses)
    {
        for (auto use = address->firstUse; use; use = use->nextUse)
        {
            IRInst* user = use->getUser();
            if (isSubAddress(user) && user->getOperand(0) == address)
            {
                outSubAddresses.add(user);
                collectAccesses(user, outAccesses, outSubAddresses);
            }
            else
            {
                outAccesses.add(use);
            }
        }
    }

    /// Return the address that `address` denotes when the element lives at `newBase` instead.
    IRInst* rebaseAddress(IRInst* address, IRInst* newBase)
    {
        if (address == elementAddress)
            return newBase;
        IRInst* oldBase = address->getOperand(0);
        IRCloneEnv cloneEnv;
        cloneEnv.mapOldValToNew.add(oldBase, rebaseAddress(oldBase, newBase));
        return cloneInst(&cloneEnv, &builder, address);
    }

    /// Lower the access `use`, which uses the element address or a sub-address of it.
    void lowerAccess(IRUse* use)
    {
        IRInst* user = use->getUser();
        IRInst* address = use->get();
        builder.setInsertBefore(user);

        if (address == elementAddress)
        {
            if (auto load = as<IRLoad>(user))
            {
                load->replaceUsesWith(emitReadBack());
                load->removeAndDeallocate();
                return;
            }
            if (auto store = as<IRStore>(user); store && store->getPtrUse() == use)
            {
                emitUpload(store->getVal());
                store->removeAndDeallocate();
                return;
            }
        }

        // An instruction that produces an address of the element would let a later instruction
        // access it after the element has been uploaded again.
        SLANG_RELEASE_ASSERT(!as<IRPtrTypeBase>(user->getDataType()));
        SLANG_RELEASE_ASSERT(!as<IRTerminatorInst>(user));

        IRVar* local = builder.emitVar(elementType);
        builder.emitStore(local, emitReadBack());
        builder.replaceOperand(use, rebaseAddress(address, local));
        if (as<IRLoad>(user))
            return;
        builder.setInsertAfter(user);
        emitUpload(builder.emitLoad(local));
    }

    /// Consider this host code:
    ///
    ///     RWStructuredBuffer<Payload> data = ...;
    ///     data[0] = Payload(1, true);
    ///     bool enabled = data[1].enabled;
    ///     counter[0] += 2u;
    ///
    /// Each subscript lowers to `rwstructuredBufferGetElementPtr`, an address in device memory
    /// that host code cannot dereference. A load of the whole element becomes a readback and a
    /// store of the whole element becomes an upload. Any other access, such as a field load, the
    /// store of `+=`, or an `inout` argument, works on a local copy that is read back just before
    /// the access and, unless the access only reads, uploaded again just after it. Every access
    /// transfers at its own program point, so it observes device work that precedes it even when
    /// several accesses share one address.
    void lower()
    {
        builder.setInsertBefore(elementAddress);
        index = elementAddress->getIndex();
        if (index->getDataType()->getOp() != kIROp_UIntType)
            index = builder.emitCast(builder.getUIntType(), index);

        List<IRUse*> accesses;
        List<IRInst*> subAddresses;
        collectAccesses(elementAddress, accesses, subAddresses);
        for (IRUse* access : accesses)
            lowerAccess(access);

        // A sub-address is found after its base, so removing them in reverse order removes each
        // one after every sub-address that uses it.
        for (Index i = subAddresses.getCount() - 1; i >= 0; --i)
            subAddresses[i]->removeAndDeallocate();
        elementAddress->removeAndDeallocate();
    }
};
} // namespace

void lowerHGBCBufferElementAccess(IRModule* module)
{
    List<IRRWStructuredBufferGetElementPtr*> elementAddresses;
    InstPassBase pass(module);
    pass.processInstsOfType<IRRWStructuredBufferGetElementPtr>(
        kIROp_RWStructuredBufferGetElementPtr,
        [&](IRRWStructuredBufferGetElementPtr* elementAddress)
        { elementAddresses.add(elementAddress); });

    for (auto elementAddress : elementAddresses)
        BufferElementAccessLowering(elementAddress).lower();
}
} // namespace Slang
