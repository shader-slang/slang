// slang-ir-spirv-legalize.cpp
#include "slang-ir-spirv-legalize.h"

#include "slang-ir-call-graph.h"
#include "slang-ir-check-push-constant-blocks.h"
#include "slang-ir-check-specialization-constant-defaults.h"
#include "slang-ir-dce.h"
#include "slang-ir-dominators.h"
#include "slang-ir-eliminate-undefined-opaque-handles.h"
#include "slang-ir-float-non-uniform-resource-index.h"
#include "slang-ir-glsl-legalize.h"
#include "slang-ir-inline.h"
#include "slang-ir-insert-debug-value-store.h"
#include "slang-ir-legalize-composite-select.h"
#include "slang-ir-legalize-global-values.h"
#include "slang-ir-legalize-mesh-outputs.h"
#include "slang-ir-loop-unroll.h"
#include "slang-ir-lower-buffer-element-type.h"
#include "slang-ir-lower-copy-logical.h"
#include "slang-ir-peephole.h"
#include "slang-ir-redundancy-removal.h"
#include "slang-ir-sccp.h"
#include "slang-ir-simplify-cfg.h"
#include "slang-ir-specialize-address-space.h"
#include "slang-legalize-types.h"
#include "slang/emission/slang-emit-base.h"
#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir-validate.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

// Prepare function control flow before queuing its blocks for SPIR-V legalization.
// After the worklist finishes, simplify the IR and remove unreachable and dead code.

// Check that the arm entry blocks are distinct and referenced only by this selection.
static bool hasPrivateSelectionArms(IRIfElse* selection)
{
    auto trueBlock = selection->getTrueBlock();
    auto falseBlock = selection->getFalseBlock();
    if (trueBlock == falseBlock)
        return false;
    for (auto block : {trueBlock, falseBlock})
    {
        for (auto use = block->firstUse; use; use = use->nextUse)
        {
            if (use->getUser() != selection)
                return false;
        }
    }
    return true;
}

// Check that the selection has private arms and its merge is one of the arm entry blocks.
static bool isPrivateFallthroughSelection(IRIfElse* selection)
{
    if (!selection || !hasPrivateSelectionArms(selection))
        return false;
    auto merge = selection->getAfterBlock();
    return merge == selection->getTrueBlock() || merge == selection->getFalseBlock();
}

static IRUnconditionalBranch* getPlainBranch(IRBlock* block)
{
    // Match only the plain branch opcode, excluding IRLoop.
    auto terminator = block->getTerminator();
    return terminator->getOp() == kIROp_UnconditionalBranch
               ? cast<IRUnconditionalBranch>(terminator)
               : nullptr;
}

// Check that two distinct branches target the join and allow only the given structural use
// in addition to those branches.
static bool isExclusiveJoin(
    IRBlock* join,
    IRUse* structuralUse,
    IRUnconditionalBranch* first,
    IRUnconditionalBranch* second)
{
    if (!first || !second || first == second || first->getTargetBlock() != join ||
        second->getTargetBlock() != join)
        return false;
    for (auto use = join->firstUse; use; use = use->nextUse)
    {
        if (use != structuralUse && use != first->getTargetBlockUse() &&
            use != second->getTargetBlockUse())
            return false;
    }
    return true;
}

// Remove the inliner's loop wrapper and use its exit as the selection merge.
static void mergeSimpleBreakableRegion(IRLoop* loop)
{
    auto entry = loop->getTargetBlock();
    for (auto use = entry->firstUse; use; use = use->nextUse)
    {
        if (use->getUser() != loop)
            return;
    }
    auto selection = as<IRIfElse>(entry->getTerminator());
    auto join = loop->getBreakBlock();
    if (!isPrivateFallthroughSelection(selection) || loop->getArgCount() != 0 ||
        !isExclusiveJoin(
            join,
            &loop->breakBlock,
            getPlainBranch(selection->getTrueBlock()),
            getPlainBranch(selection->getFalseBlock())))
        return;

    selection->afterBlock.set(join);
    IRBuilder builder(loop);
    IRBuilderSourceLocRAII sourceLoc(&builder, loop->sourceLoc);
    builder.setInsertBefore(loop);
    builder.emitBranch(entry);
    loop->removeAndDeallocate();
}

// Find the branch to the requested join through private blocks and fully joined selections.
static IRUnconditionalBranch* findSelectionArmExit(IRBlock* block, IRBlock* join)
{
    for (;;)
    {
        if (auto branch = getPlainBranch(block))
        {
            auto target = branch->getTargetBlock();
            if (target == join)
                return branch;
            if (target->firstUse != branch->getTargetBlockUse() || target->hasMoreThanOneUse())
                return nullptr;
            block = target;
            continue;
        }

        auto selection = as<IRIfElse>(block->getTerminator());
        if (!selection || !hasPrivateSelectionArms(selection))
            return nullptr;
        auto merge = selection->getAfterBlock();
        if (merge == join || !isExclusiveJoin(
                                 merge,
                                 &selection->afterBlock,
                                 getPlainBranch(selection->getTrueBlock()),
                                 getPlainBranch(selection->getFalseBlock())))
            return nullptr;
        block = merge;
    }
}

// Use the continue block as the selection merge and set the loop's continue target to its entry.
// Return false without changing the IR if the rewrite does not apply.
static bool tryMergeSimpleContinue(IRLoop* loop)
{
    auto join = loop->getContinueBlock();
    auto predecessors = join->getPredecessors();
    if (predecessors.getCount() != 2)
        return false;
    for (auto predecessor : predecessors)
    {
        auto armPredecessors = predecessor->getPredecessors();
        if (armPredecessors.getCount() != 1)
            continue;
        auto header = *armPredecessors.begin();
        auto selection = as<IRIfElse>(header->getTerminator());
        if (!isPrivateFallthroughSelection(selection))
            continue;
        if (!isExclusiveJoin(
                join,
                &loop->continueBlock,
                findSelectionArmExit(selection->getTrueBlock(), join),
                findSelectionArmExit(selection->getFalseBlock(), join)))
            continue;

        // Preserve the branch arguments that carry loop state to the merge.
        selection->afterBlock.set(join);
        loop->continueBlock.set(loop->getTargetBlock());
        return true;
    }
    return false;
}

// Redirect the two return arms to a shared return block before SPIRV-Tools inlining.
static void mergeSimpleReturns(IRFunc* func)
{
    auto entry = func->getFirstBlock();
    if (!entry)
        return;
    auto selection = as<IRIfElse>(entry->getTerminator());
    if (!selection || !hasPrivateSelectionArms(selection))
        return;

    auto trueBlock = selection->getTrueBlock();
    auto falseBlock = selection->getFalseBlock();
    for (auto block : func->getBlocks())
    {
        if (block != entry && block != trueBlock && block != falseBlock)
            return;
    }

    auto trueReturn = as<IRReturn>(trueBlock->getTerminator());
    auto falseReturn = as<IRReturn>(falseBlock->getTerminator());
    if (!trueReturn || !falseReturn)
        return;

    IRBuilder builder(func);
    builder.setInsertInto(func);
    auto mergeBlock = builder.emitBlock();
    auto resultType = as<IRFuncType>(func->getDataType())->getResultType();
    const bool returnsValue = resultType->getOp() != kIROp_VoidType;
    if (returnsValue)
        builder.emitReturn(builder.emitParam(resultType));
    else
        builder.emitReturn();

    for (auto returnInst : {trueReturn, falseReturn})
    {
        IRBuilderSourceLocRAII sourceLoc(&builder, returnInst->sourceLoc);
        builder.setInsertBefore(returnInst);
        auto value = returnsValue ? returnInst->getVal() : nullptr;
        builder.emitBranch(mergeBlock, returnsValue ? 1 : 0, &value);
        returnInst->removeAndDeallocate();
    }
    selection->afterBlock.set(mergeBlock);
}

struct SPIRVLegalizationContext : public SourceEmitterBase
{
    SPIRVEmitSharedContext* m_sharedContext;

    IRModule* m_module;

    CodeGenContext* m_codeGenContext;

    DiagnosticSink* m_sink;

    struct LoweredStructuredBufferTypeInfo
    {
        IRType* structType;
        IRStructKey* arrayKey;
        IRArrayTypeBase* runtimeArrayType;
    };
    Dictionary<IRType*, LoweredStructuredBufferTypeInfo> m_loweredStructuredBufferTypes;

    struct WrappedCBufferElementInfo
    {
        IRStructType* structType;
        IRStructKey* key;
        IRParameterGroupType* parameterGroupType;
    };

    IRInst* lowerTextureFootprintType(IRInst* footprintType)
    {
        // Lowers `IRTextureFootprintType` to a struct with the following definition:
        /*
            ```
            struct __SpvTextureFootprintData<let ND : int>
            {
                bool isSingleLevel;
                vector<uint, ND> anchor;
                vector<uint, ND> offset;
                uint2 mask;
                uint lod;
                uint granularity;
            }
            ```
        */

        auto ND = footprintType->getOperand(0);

        IRBuilder builder(footprintType);
        builder.setInsertBefore(footprintType);
        auto structType = builder.createStructType();
        auto isSingleLevel = builder.createStructKey();
        builder.addNameHintDecoration(isSingleLevel, UnownedStringSlice("isSingleLevel"));
        builder.createStructField(structType, isSingleLevel, builder.getBoolType());

        auto anchor = builder.createStructKey();
        builder.addNameHintDecoration(anchor, UnownedStringSlice("anchor"));
        builder.createStructField(
            structType,
            anchor,
            builder.getVectorType(builder.getUIntType(), ND));

        auto offset = builder.createStructKey();
        builder.addNameHintDecoration(offset, UnownedStringSlice("offset"));
        builder.createStructField(
            structType,
            offset,
            builder.getVectorType(builder.getUIntType(), ND));

        auto mask = builder.createStructKey();
        builder.addNameHintDecoration(mask, UnownedStringSlice("mask"));
        builder.createStructField(
            structType,
            mask,
            builder.getVectorType(
                builder.getUIntType(),
                builder.getIntValue(builder.getIntType(), 2)));

        auto lod = builder.createStructKey();
        builder.addNameHintDecoration(lod, UnownedStringSlice("lod"));
        builder.createStructField(structType, lod, builder.getUIntType());

        auto granularity = builder.createStructKey();
        builder.addNameHintDecoration(granularity, UnownedStringSlice("granularity"));
        builder.createStructField(structType, granularity, builder.getUIntType());

        return structType;
    }

    LoweredStructuredBufferTypeInfo lowerStructuredBufferType(IRHLSLStructuredBufferTypeBase* inst)
    {
        IRBuilder builder(m_sharedContext->m_irModule);
        builder.setInsertBefore(inst);

        // A sized buffer and its unsized view have the same SPIR-V block representation.
        // For example, converting StructuredBuffer<float> to __UnsizedStructuredBuffer<float>
        // leaves the storage pointer unchanged. Share the physical block type so that conversion
        // can be removed after type lowering, while keeping the logical IR types distinct.
        auto representationOp = inst->getOp();
        switch (representationOp)
        {
        case kIROp_HLSLUnsizedStructuredBufferType:
            representationOp = kIROp_HLSLStructuredBufferType;
            break;
        case kIROp_HLSLUnsizedRWStructuredBufferType:
            representationOp = kIROp_HLSLRWStructuredBufferType;
            break;
        default:
            break;
        }
        IRType* representationType = inst;
        if (representationOp != inst->getOp())
        {
            ShortList<IRInst*> operands;
            for (UInt i = 0; i < inst->getOperandCount(); i++)
                operands.add(inst->getOperand(i));
            representationType = builder.getType(
                representationOp,
                (UInt)operands.getCount(),
                operands.getArrayView().getBuffer());
        }
        LoweredStructuredBufferTypeInfo result;
        if (m_loweredStructuredBufferTypes.tryGetValue(representationType, result))
            return result;

        auto layoutRules = getTypeLayoutRuleForBuffer(m_sharedContext->m_targetProgram, inst);
        auto elementType = inst->getElementType();
        IRSizeAndAlignment elementSize;
        getSizeAndAlignment(
            m_sharedContext->m_targetRequest,
            layoutRules,
            elementType,
            &elementSize);
        elementSize = layoutRules->alignCompositeElement(elementSize);

        const auto arrayType = builder.getUnsizedArrayType(
            inst->getElementType(),
            builder.getIntValue(builder.getUIntType(), elementSize.getStride()));
        const auto structType = builder.createStructType();
        builder.addPhysicalTypeDecoration(structType);
        const auto arrayKey = builder.createStructKey();
        builder.createStructField(structType, arrayKey, arrayType);
        IRSizeAndAlignment structSize;
        getSizeAndAlignment(m_sharedContext->m_targetRequest, layoutRules, structType, &structSize);

        StringBuilder nameSb;
        switch (inst->getOp())
        {
        case kIROp_HLSLRWStructuredBufferType:
        case kIROp_HLSLUnsizedRWStructuredBufferType:
            nameSb << "RWStructuredBuffer";
            break;
        case kIROp_HLSLAppendStructuredBufferType:
            nameSb << "AppendStructuredBuffer";
            break;
        case kIROp_HLSLConsumeStructuredBufferType:
            nameSb << "ConsumeStructuredBuffer";
            break;
        case kIROp_HLSLRasterizerOrderedStructuredBufferType:
            nameSb << "RasterizerOrderedStructuredBuffer";
            break;
        default:
            nameSb << "StructuredBuffer";
            break;
        }
        builder.addNameHintDecoration(structType, nameSb.getUnownedSlice());
        if (m_sharedContext->isSpirv14OrLater())
            builder.addDecorationIfNotExist(structType, kIROp_SPIRVBlockDecoration);
        else
            builder.addDecorationIfNotExist(structType, kIROp_SPIRVBufferBlockDecoration);

        result.structType = structType;
        result.arrayKey = arrayKey;
        result.runtimeArrayType = arrayType;
        m_loweredStructuredBufferTypes[representationType] = result;
        return result;
    }

    // We will use a single work list of instructions that need
    // to be considered for specialization or simplification,
    // whether generic, existential, etc.
    //
    OrderedHashSet<IRInst*> workList;

    void addToWorkList(IRInst* inst) { workList.add(inst); }

    void addUsersToWorkList(IRInst* inst)
    {
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();

            addToWorkList(user);
        }
    }

    SPIRVLegalizationContext(
        SPIRVEmitSharedContext* sharedContext,
        IRModule* module,
        CodeGenContext* codeGenContext,
        DiagnosticSink* sink)
        : m_sharedContext(sharedContext)
        , m_module(module)
        , m_codeGenContext(codeGenContext)
        , m_sink(sink)
    {
    }

    // Creates the wrapper struct and matching parameter-group type for a non-struct constant
    // buffer element, preserving layout operands and caching the wrapper layout decorations.
    WrappedCBufferElementInfo createWrappedConstantBufferElementType(
        IRParameterGroupType* parameterGroupType)
    {
        auto innerType = parameterGroupType->getElementType();
        IRBuilder builder(parameterGroupType);
        builder.setInsertBefore(parameterGroupType);
        auto structType = builder.createStructType();
        builder.addPhysicalTypeDecoration(structType);
        addToWorkList(structType);
        StringBuilder sb;
        sb << "cbuffer_";
        getTypeNameHint(sb, innerType);
        sb << "_t";
        builder.addNameHintDecoration(structType, sb.produceString().getUnownedSlice());
        auto key = builder.createStructKey();
        builder.createStructField(structType, key, innerType);

        List<IRInst*> bufferTypeOperands;
        bufferTypeOperands.add(structType);
        for (UInt i = 1; i < parameterGroupType->getOperandCount(); i++)
            bufferTypeOperands.add(parameterGroupType->getOperand(i));

        auto newCbType = as<IRParameterGroupType>(builder.getType(
            parameterGroupType->getOp(),
            (UInt)bufferTypeOperands.getCount(),
            bufferTypeOperands.getArrayView().getBuffer()));
        auto rules = getTypeLayoutRuleForBuffer(m_sharedContext->m_targetProgram, newCbType);
        IRSizeAndAlignment sizeAlignment;
        getSizeAndAlignment(m_sharedContext->m_targetRequest, rules, structType, &sizeAlignment);
        return WrappedCBufferElementInfo{structType, key, newCbType};
    }

    // Rewrites value users of a constant-buffer value to read through the single field of the
    // synthesized wrapper struct.
    void replaceUsesWithWrappedConstantBufferElement(
        IRInst* cbParamInst,
        IRStructKey* key,
        IRType* innerType)
    {
        IRBuilder builder(cbParamInst);
        traverseUses(
            cbParamInst,
            [&](IRUse* use)
            {
                builder.setInsertBefore(use->getUser());
                auto addr = builder.emitFieldAddress(
                    builder.getPtrType(
                        innerType,
                        AccessQualifier::Read,
                        AddressSpace::Uniform,
                        getTypeLayoutTypeForBuffer(
                            m_sharedContext->m_targetProgram,
                            builder,
                            cbParamInst->getDataType())),
                    cbParamInst,
                    key);
                use->set(addr);
            });
    }

    // Wraps the element type of a non-array constant buffer or parameter block in a struct. This
    // mutates cbParamInst in place by changing its full type to the wrapped parameter-group type
    // and rewriting existing value uses to field addresses. Returns the wrapper struct type.
    IRType* wrapConstantBufferElement(IRInst* cbParamInst)
    {
        auto parameterGroupType = as<IRParameterGroupType>(cbParamInst->getDataType());
        auto innerType = parameterGroupType->getElementType();
        auto wrapped = createWrappedConstantBufferElementType(parameterGroupType);
        cbParamInst->setFullType(wrapped.parameterGroupType);
        replaceUsesWithWrappedConstantBufferElement(cbParamInst, wrapped.key, innerType);
        return wrapped.structType;
    }

    // Wraps used non-struct IRConstantBufferType globals before SPIR-V type translation. This
    // handles descriptor-handle operands that refer to the type directly rather than going
    // through processGlobalParam.
    void wrapRemainingConstantBufferElementTypes()
    {
        List<IRConstantBufferType*> constantBufferTypes;
        for (auto globalInst : m_module->getGlobalInsts())
        {
            auto constantBufferType = as<IRConstantBufferType>(globalInst);
            if (!constantBufferType)
                continue;
            if (!constantBufferType->hasUses())
                continue;
            if (as<IRStructType>(constantBufferType->getElementType()))
                continue;
            constantBufferTypes.add(constantBufferType);
        }

        for (auto constantBufferType : constantBufferTypes)
        {
            List<IRInst*> instsToUnwrap;
            traverseUses(
                constantBufferType,
                [&](IRUse* use)
                {
                    auto user = use->getUser();
                    if (user->getFullType() == constantBufferType)
                        instsToUnwrap.add(user);
                });

            auto innerType = constantBufferType->getElementType();
            auto wrapped = createWrappedConstantBufferElementType(constantBufferType);
            constantBufferType->replaceUsesWith(wrapped.parameterGroupType);
            for (auto inst : instsToUnwrap)
            {
                replaceUsesWithWrappedConstantBufferElement(inst, wrapped.key, innerType);
            }
        }
    }

    static void insertLoadAtLatestLocation(
        IRInst* addrInst,
        IRUse* inUse,
        AddressSpace addressSpace)
    {
        struct WorkItem
        {
            IRInst* addr;
            IRUse* use;
        };
        List<WorkItem> workList;
        List<IRInst*> instsToRemove;
        workList.add(WorkItem{addrInst, inUse});
        for (Index i = 0; i < workList.getCount(); i++)
        {
            auto use = workList[i].use;
            auto addr = workList[i].addr;
            auto user = use->getUser();
            IRBuilder builder(user);
            builder.setInsertBefore(user);

            if (user->getOp() == kIROp_GetLegalizedSPIRVGlobalParamAddr)
            {
                user->replaceUsesWith(addr);
                user->removeAndDeallocate();
            }
            else if (
                (as<IRGetElement>(user) || as<IRFieldExtract>(user)) && use == user->getOperands())
            {
                // If the use is the address operand of a getElement or FieldExtract,
                // replace the inst with the updated address and continue to follow the use chain.
                auto basePtrType = as<IRPtrTypeBase>(addr->getDataType());
                IRType* ptrType = nullptr;
                if (basePtrType->hasAddressSpace())
                    ptrType = builder.getPtrType(user->getDataType(), basePtrType);
                else
                    ptrType = builder.getPtrType(user->getDataType());
                IRInst* subAddr = nullptr;
                if (user->getOp() == kIROp_GetElement)
                    subAddr = builder.emitElementAddress(
                        ptrType,
                        addr,
                        as<IRGetElement>(user)->getIndex());
                else
                    subAddr = builder.emitFieldAddress(
                        ptrType,
                        addr,
                        as<IRFieldExtract>(user)->getField());

                for (auto u = user->firstUse; u; u = u->nextUse)
                {
                    workList.add(WorkItem{subAddr, u});
                }
                instsToRemove.add(user);
            }
            else if (const auto spirvAsmOperand = as<IRSPIRVAsmOperandInst>(user))
            {
                // Skip load's for referenced `Input` variables since a ref implies
                // passing as is, which needs to be a pointer (pass as is).
                if (user->getDataType() && user->getDataType()->getOp() == kIROp_RefParamType &&
                    (addressSpace == AddressSpace::Input ||
                     addressSpace == AddressSpace::BuiltinInput))
                {
                    builder.replaceOperand(use, addr);
                    continue;
                }
                // If this is being used in an asm block, insert the load to
                // just prior to the block.
                const auto asmBlock = spirvAsmOperand->getAsmBlock();
                builder.setInsertBefore(asmBlock);
                auto loadedValue = builder.emitLoad(addr);
                builder.setInsertBefore(spirvAsmOperand);
                auto loadedValueOperand = builder.emitSPIRVAsmOperandInst(loadedValue);
                spirvAsmOperand->replaceUsesWith(loadedValueOperand);
                spirvAsmOperand->removeAndDeallocate();
            }
            else
            {
                if (!as<IRDecoration>(use->getUser()))
                {
                    auto val = builder.emitLoad(addr);
                    builder.replaceOperand(use, val);
                }
            }
        }

        for (auto i : instsToRemove)
        {
            i->removeAndDeallocate();
        }
    }

    // Returns true if the given type that should be decorated as in `UniformConstant` address
    // space. These are typically opaque resource handles that can't be marked as `Uniform`.
    bool isSpirvUniformConstantType(IRType* type)
    {
        if (as<IRTextureTypeBase>(type))
            return true;
        if (as<IRSubpassInputType>(type))
            return true;
        if (as<IRSamplerStateTypeBase>(type))
            return true;
        if (const auto arr = as<IRArrayTypeBase>(type))
            return isSpirvUniformConstantType(arr->getElementType());
        switch (type->getOp())
        {
        case kIROp_RaytracingAccelerationStructureType:
        case kIROp_GLSLAtomicUintType:
        case kIROp_RayQueryType:
            return true;
        default:
            return false;
        }
    }

    Stage getReferencingEntryPointStage(IRInst* inst)
    {
        for (auto use = inst->firstUse; use; use = use->nextUse)
        {
            if (auto f = getParentFunc(use->getUser()))
            {
                if (auto d = f->findDecoration<IREntryPointDecoration>())
                    return d->getProfile().getStage();
            }
        }
        return Stage::Unknown;
    }

    bool translatePerVertexInputType(IRInst* param)
    {
        if (auto interpolationModeDecor = param->findDecoration<IRInterpolationModeDecoration>())
        {
            if (interpolationModeDecor->getMode() == IRInterpolationMode::PerVertex)
            {
                if (getReferencingEntryPointStage(param) == Stage::Fragment)
                {
                    auto originalType = param->getFullType();
                    IRBuilder builder(param);
                    builder.setInsertBefore(param);
                    auto arrayType = builder.getArrayType(
                        originalType,
                        builder.getIntValue(builder.getIntType(), 3));
                    param->setFullType(arrayType);
                    return true;
                }
            }
        }
        return false;
    }

    void processGlobalParam(IRGlobalParam* inst)
    {
        // If the global param is not a pointer type, make it so and insert explicit load insts.
        auto ptrType = as<IRPtrTypeBase>(inst->getDataType());
        if (!ptrType)
        {
            bool needLoad = true;

            if (translatePerVertexInputType(inst))
                needLoad = false;

            auto innerType = inst->getFullType();

            auto arrayType = as<IRArrayTypeBase>(inst->getDataType());
            IRInst* arraySize = nullptr;
            if (arrayType)
            {
                arraySize = arrayType->getElementCount();
                innerType = arrayType->getElementType();
            }

            AddressSpace addressSpace = AddressSpace::ThreadLocal;
            // Figure out storage class based on builtin info or var layout.
            auto cls = getGlobalParamAddressSpace(inst);
            if (cls != AddressSpace::Generic)
                addressSpace = cls;

            // Don't do any processing for specialization constants.
            if (addressSpace == AddressSpace::SpecializationConstant)
            {
                return;
            }

            AccessQualifier access = AccessQualifier::ReadWrite;
            // Opaque resource handles can't be in Uniform for Vulkan, if they are
            // placed here then put them in UniformConstant instead
            if (isSpirvUniformConstantType(inst->getDataType()))
            {
                addressSpace = AddressSpace::UniformConstant;
            }

            // Strip any HLSL wrappers
            IRBuilder builder(m_sharedContext->m_irModule);
            IRType* dataLayout = builder.getDefaultBufferLayoutType();
            auto cbufferType = as<IRConstantBufferType>(innerType);
            auto paramBlockType = as<IRParameterBlockType>(innerType);
            IRStructKey* wrappedArrayElementKey = nullptr;
            IRType* wrappedArrayElementType = nullptr;
            if (cbufferType || paramBlockType)
            {
                auto uniformParamGroupType = as<IRUniformParameterGroupType>(innerType);
                innerType = uniformParamGroupType->getElementType();
                dataLayout = uniformParamGroupType->getDataLayout();
                if (!dataLayout)
                    dataLayout = builder.getDefaultBufferLayoutType();
                if (addressSpace == AddressSpace::ThreadLocal)
                    addressSpace = AddressSpace::Uniform;
                // Constant buffer is already treated like a pointer type, and
                // we are not adding another layer of indirection when replacing it
                // with a pointer type. Therefore we don't need to insert a load at
                // use sites.
                needLoad = false;
                // If inner element type is not a struct type, we need to wrap it with
                // a struct.
                if (!as<IRStructType>(innerType))
                {
                    if (arrayType)
                    {
                        wrappedArrayElementType = innerType;
                        auto wrapped =
                            createWrappedConstantBufferElementType(uniformParamGroupType);
                        innerType = wrapped.structType;
                        wrappedArrayElementKey = wrapped.key;
                    }
                    else
                    {
                        innerType = wrapConstantBufferElement(inst);
                    }
                }
                builder.addDecorationIfNotExist(innerType, kIROp_SPIRVBlockDecoration);

                auto varLayoutInst = inst->findDecoration<IRLayoutDecoration>();
                if (paramBlockType)
                {
                    // A parameter block typed global parameter will have a VarLayout
                    // that contains an OffsetAttr(RegisterSpace, spaceId).
                    // We need to turn this VarLayout into a standard cbuffer VarLayout
                    // in the form of OffsetAttr(ConstantBuffer, 0, spaceId).
                    builder.setInsertBefore(inst);
                    IRVarLayout* varLayout = nullptr;
                    if (varLayoutInst)
                        varLayout = as<IRVarLayout>(varLayoutInst->getLayout());
                    if (varLayout)
                    {
                        auto registerSpaceOffsetAttr =
                            varLayout->findOffsetAttr(LayoutResourceKind::SubElementRegisterSpace);
                        if (registerSpaceOffsetAttr)
                        {
                            List<IRInst*> operands;
                            for (UInt i = 0; i < varLayout->getOperandCount(); i++)
                                operands.add(varLayout->getOperand(i));
                            operands.add(builder.getVarOffsetAttr(
                                LayoutResourceKind::ConstantBuffer,
                                0,
                                registerSpaceOffsetAttr->getOffset()));
                            auto newLayout = builder.getVarLayout(operands);
                            varLayoutInst->setOperand(0, newLayout);
                            varLayout->removeAndDeallocate();
                        }
                    }
                }
                else if (addressSpace == AddressSpace::PushConstant)
                {
                    // Push constant params does not need a VarLayout.
                    varLayoutInst->removeAndDeallocate();
                }
            }
            else if (auto structuredBufferType = as<IRHLSLStructuredBufferTypeBase>(innerType))
            {
                innerType = lowerStructuredBufferType(structuredBufferType).structType;
                addressSpace = getStorageBufferAddressSpace();
                dataLayout = structuredBufferType->getDataLayout();
                needLoad = false;

                auto memoryFlags = MemoryQualifierSetModifier::Flags::kNone;

                // structured buffers in GLSL should be annotated as ReadOnly
                if (as<IRHLSLStructuredBufferType>(structuredBufferType) ||
                    as<IRHLSLUnsizedStructuredBufferType>(structuredBufferType))
                {
                    access = AccessQualifier::Immutable;
                    memoryFlags = MemoryQualifierSetModifier::Flags::kReadOnly;
                }
                if (as<IRHLSLRasterizerOrderedStructuredBufferType>(structuredBufferType))
                    memoryFlags = MemoryQualifierSetModifier::Flags::kRasterizerOrdered;

                if (memoryFlags != MemoryQualifierSetModifier::Flags::kNone)
                    builder.addMemoryQualifierSetDecoration(inst, memoryFlags);
            }
            else if (
                auto glslShaderStorageBufferType = as<IRGLSLShaderStorageBufferType>(innerType))
            {
                innerType = glslShaderStorageBufferType->getElementType();
                dataLayout = glslShaderStorageBufferType->getDataLayout();
                if (m_sharedContext->isSpirv14OrLater())
                {
                    builder.addDecorationIfNotExist(innerType, kIROp_SPIRVBlockDecoration);
                    addressSpace = AddressSpace::StorageBuffer;
                }
                else
                {
                    builder.addDecorationIfNotExist(innerType, kIROp_SPIRVBufferBlockDecoration);
                    addressSpace = AddressSpace::Uniform;
                }
                needLoad = false;
            }

            auto innerElementType = innerType;
            if (arrayType)
            {
                innerType =
                    (IRType*)builder.getArrayTypeBase(arrayType->getOp(), innerType, arraySize);
                if (!arraySize)
                {
                    builder.addRequireSPIRVDescriptorIndexingExtensionDecoration(inst);
                }
            }

            // Make a pointer type of storageClass.
            builder.setInsertBefore(inst);
            ptrType = builder.getPtrType(innerType, access, addressSpace, dataLayout);
            inst->setFullType(ptrType);
            if (needLoad)
            {
                // Insert an explicit load at each use site.
                traverseUses(
                    inst,
                    [&](IRUse* use) { insertLoadAtLatestLocation(inst, use, addressSpace); });
            }
            else if (arrayType)
            {
                traverseUses(
                    inst,
                    [&](IRUse* use)
                    {
                        auto user = use->getUser();
                        if (auto getElement = as<IRGetElement>(user))
                        {
                            // For array resources, getElement(r, index) ==> getElementPtr(r,
                            // index).
                            IRBuilder builder(getElement);
                            builder.setInsertBefore(user);
                            auto index = getElement->getIndex();

                            // The non-uniform-ness of this access can be recorded in
                            // any of three forms, depending on how far prior passes
                            // got: (1) the index is still a `NonUniformResourceIndex`
                            // inst, (2) that inst was already lowered away but left
                            // its decoration on the index, or (3) the decoration is
                            // on the getElement itself. All three must be detected
                            // and carried onto the access chain created below,
                            // because that rewrite drops the `NonUniformResourceIndex`
                            // -- so without re-attaching the decoration the NonUniform
                            // requirement (Vulkan VUID-RuntimeSpirv-None-10148) would
                            // be silently dropped here.
                            //
                            // Completeness: the base array (operand 0 of getElement)
                            // is not checked because the float pass places NonUniform
                            // on the getElement or its index, never on the base --
                            // the base is `inst` (the global param being processed),
                            // a module-level variable that is uniform by construction.
                            bool isNonUniform =
                                (index->getOp() == kIROp_NonUniformResourceIndex) ||
                                index->findDecoration<IRSPIRVNonUniformResourceDecoration>() !=
                                    nullptr ||
                                user->findDecoration<IRSPIRVNonUniformResourceDecoration>() !=
                                    nullptr;
                            // Unwrap so the access chain indexes with the raw value.
                            // We decorate the access chain (`newAddr`) below, which
                            // is the resource-operand precursor the consuming load/
                            // store will use; per VUID-RuntimeSpirv-None-10148 it is
                            // that operand, not the raw index, that must carry
                            // NonUniform, so the unwrapped index is intentionally
                            // left undecorated here.
                            if (index->getOp() == kIROp_NonUniformResourceIndex)
                                index = index->getOperand(0);

                            auto newAddr = builder.emitElementAddress(
                                builder.getPtrType(
                                    innerElementType,
                                    ptrType->getAccessQualifier(),
                                    addressSpace,
                                    dataLayout),
                                inst,
                                index);
                            if (isNonUniform)
                                builder.addSPIRVNonUniformResourceDecoration(newAddr);
                            IRInst* replacementAddr = newAddr;
                            if (wrappedArrayElementKey)
                            {
                                replacementAddr = builder.emitFieldAddress(
                                    builder.getPtrType(
                                        wrappedArrayElementType,
                                        AccessQualifier::Read,
                                        addressSpace,
                                        dataLayout),
                                    newAddr,
                                    wrappedArrayElementKey);
                            }
                            user->replaceUsesWith(replacementAddr);
                            user->removeAndDeallocate();
                            return;
                        }
                    });
            }
        }
        processGlobalVar(inst);
    }

    AddressSpace getAddressSpaceFromGlobalParamResourceKind(LayoutResourceKind kind)
    {
        AddressSpace addressSpace = AddressSpace::Generic;
        switch (kind)
        {
        case LayoutResourceKind::Uniform:
        case LayoutResourceKind::DescriptorTableSlot:
        case LayoutResourceKind::ConstantBuffer:
            addressSpace = AddressSpace::Uniform;
            break;
        case LayoutResourceKind::VaryingInput:
            addressSpace = AddressSpace::Input;
            break;
        case LayoutResourceKind::VaryingOutput:
            addressSpace = AddressSpace::Output;
            break;
        case LayoutResourceKind::ShaderResource:
        case LayoutResourceKind::UnorderedAccess:
            addressSpace = getStorageBufferAddressSpace();
            break;
        case LayoutResourceKind::PushConstantBuffer:
            addressSpace = AddressSpace::PushConstant;
            break;
        case LayoutResourceKind::SpecializationConstant:
            addressSpace = AddressSpace::SpecializationConstant;
            break;
        case LayoutResourceKind::RayPayload:
            addressSpace = AddressSpace::IncomingRayPayload;
            break;
        case LayoutResourceKind::CallablePayload:
            addressSpace = AddressSpace::IncomingCallableData;
            break;
        case LayoutResourceKind::HitAttributes:
            addressSpace = AddressSpace::HitAttribute;
            break;
        case LayoutResourceKind::ShaderRecord:
            addressSpace = AddressSpace::ShaderRecordBuffer;
            break;
        default:
            break;
        }
        return addressSpace;
    }

    AddressSpace getGlobalParamAddressSpace(IRInst* varInst)
    {
        if (auto builtinDecor = varInst->findDecoration<IRTargetBuiltinVarDecoration>())
        {
            switch (builtinDecor->getBuiltinVarName())
            {
            case IRTargetBuiltinVarName::SpvInstanceIndex:
            case IRTargetBuiltinVarName::SpvBaseInstance:
            case IRTargetBuiltinVarName::SpvVertexIndex:
            case IRTargetBuiltinVarName::SpvBaseVertex:
                return AddressSpace::BuiltinInput;
            }
        }

        auto varLayout = getVarLayout(varInst);
        if (!varLayout)
            return AddressSpace::Generic;

        auto typeLayout = varLayout->getTypeLayout()->unwrapArray();
        if (auto parameterGroupTypeLayout = as<IRParameterGroupTypeLayout>(typeLayout))
        {
            varLayout = parameterGroupTypeLayout->getContainerVarLayout();
        }

        auto result = AddressSpace::Generic;
        for (auto rr : varLayout->getOffsetAttrs())
        {
            auto addressSpace = getAddressSpaceFromGlobalParamResourceKind(rr->getResourceKind());
            // If we haven't inferred a storage class yet, use the one we just found.
            if (result == AddressSpace::Generic)
                result = addressSpace;
            else if (result != addressSpace)
            {
                // If we have inferred an address space, and it is different from the one we just
                // found, then we have conflicting uses of the resource, and we cannot infer an
                // address space. An exception is that a uniform storage class can be further
                // specialized by PushConstants.
                if (result == AddressSpace::Uniform)
                    result = addressSpace;
                else
                    SLANG_UNEXPECTED("Var layout contains conflicting resource uses, cannot "
                                     "resolve a storage class address space.");
            }
        }
        auto systemValueAttr = varLayout->findSystemValueSemanticAttr();

        if (systemValueAttr)
        {
            // TODO: is this needed?
            String semanticName = systemValueAttr->getName();
            semanticName = semanticName.toLower();
            if (semanticName == "sv_pointsize")
                result = AddressSpace::BuiltinInput;
        }

        switch (result)
        {
        case AddressSpace::Input:
            if (systemValueAttr)
                result = AddressSpace::BuiltinInput;
            break;
        case AddressSpace::Output:
            if (systemValueAttr)
                result = AddressSpace::BuiltinOutput;
            break;
        }
        return result;
    }

    void processVar(IRInst* inst)
    {
        auto oldPtrType = as<IRPtrType>(inst->getDataType());
        if (!oldPtrType->hasAddressSpace())
        {
            IRBuilder builder(inst);
            builder.setInsertBefore(inst);
            auto newPtrType = builder.getPtrType(
                oldPtrType->getOp(),
                oldPtrType->getValueType(),
                oldPtrType->getAccessQualifier(),
                AddressSpace::Function,
                oldPtrType->getDataLayout());
            inst->setFullType(newPtrType);
            addUsersToWorkList(inst);
        }
    }

    void processParam(IRInst* inst)
    {
        auto block = getBlock(inst);
        auto func = getParentFunc(block);
        if (!block || !func)
            return;
        auto oldPtrType = as<IRPtrType>(inst->getDataType());
        if (!oldPtrType)
            return;
        if (!oldPtrType->hasAddressSpace())
        {
            AddressSpace addressSpace = AddressSpace::Generic;

            if (block == func->getFirstBlock())
            {
                // A pointer typed function parameter is in the storage buffer address
                // space or groupshared.
                if (as<IRGroupSharedRate>(inst->getRate()))
                    addressSpace = AddressSpace::GroupShared;
                else
                    addressSpace = AddressSpace::UserPointer;
            }
            else
            {
                // The address space of a phi inst should always be the same as arguments.
                auto args = getPhiArgs(inst);
                for (auto arg : args)
                {
                    auto argPtrType = as<IRPtrType>(arg->getDataType());
                    if (argPtrType->hasAddressSpace())
                    {
                        if (addressSpace == AddressSpace::Generic)
                            addressSpace = argPtrType->getAddressSpace();
                        else if (addressSpace != argPtrType->getAddressSpace())
                        {
                            m_sharedContext->m_sink->diagnose(
                                Diagnostics::InconsistentPointerAddressSpace{
                                    .inst = inst,
                                    .location = inst->sourceLoc});
                        }
                    }
                }
            }
            if (addressSpace != AddressSpace::Generic)
            {
                IRBuilder builder(inst);
                builder.setInsertBefore(inst);
                auto newPtrType = builder.getPtrType(
                    oldPtrType->getOp(),
                    oldPtrType->getValueType(),
                    oldPtrType->getAccessQualifier(),
                    AddressSpace::UserPointer,
                    oldPtrType->getDataLayout());
                inst->setFullType(newPtrType);
                addUsersToWorkList(inst);
            }
        }
    }

    void processGlobalVar(IRInst* inst)
    {
        auto oldPtrType = as<IRPtrTypeBase>(inst->getDataType());
        if (!oldPtrType)
            return;

        // Update the pointer value type with storage-buffer-address-space-decorated types.
        auto newPtrValueType = oldPtrType->getValueType();
        if (newPtrValueType != oldPtrType->getValueType())
        {
            IRBuilder builder(inst);
            builder.setInsertBefore(inst);
            IRType* newPtrType = oldPtrType->hasAddressSpace()
                                     ? builder.getPtrType(newPtrValueType, oldPtrType)
                                     : builder.getPtrType(oldPtrType->getOp(), newPtrValueType);
            inst->setFullType(newPtrType);
        }

        // If the pointer type is already qualified with address spaces (such as
        // lowered pointer type from a `HLSLStructuredBufferType`), make no
        // further modifications.
        if (oldPtrType->hasAddressSpace())
        {
            addUsersToWorkList(inst);
            return;
        }

        auto addressSpace = AddressSpace::ThreadLocal;
        if (as<IRGroupSharedRate>(inst->getRate()))
        {
            addressSpace = AddressSpace::GroupShared;
        }
        else
        {
            auto cls = getGlobalParamAddressSpace(inst);
            if (cls != AddressSpace::Generic)
                addressSpace = cls;
        }
        for (auto decor : inst->getDecorations())
        {
            switch (decor->getOp())
            {
            case kIROp_VulkanRayPayloadDecoration:
                addressSpace = AddressSpace::RayPayloadKHR;
                break;
            case kIROp_VulkanRayPayloadInDecoration:
                addressSpace = AddressSpace::IncomingRayPayload;
                break;
            case kIROp_VulkanCallablePayloadDecoration:
                addressSpace = AddressSpace::CallableDataKHR;
                break;
            case kIROp_VulkanCallablePayloadInDecoration:
                addressSpace = AddressSpace::IncomingCallableData;
                break;
            case kIROp_VulkanHitObjectAttributesDecoration:
                addressSpace = AddressSpace::HitObjectAttribute;
                break;
            case kIROp_VulkanHitAttributesDecoration:
                addressSpace = AddressSpace::HitAttribute;
                break;
            }
        }
        IRBuilder builder(m_sharedContext->m_irModule);
        builder.setInsertBefore(inst);
        auto newPtrType = builder.getPtrType(
            oldPtrType->getOp(),
            oldPtrType->getValueType(),
            oldPtrType->getAccessQualifier(),
            addressSpace,
            oldPtrType->getDataLayout());
        inst->setFullType(newPtrType);
        addUsersToWorkList(inst);
        return;
    }

    /// Return true if `rootAddr`, the root of an access chain, is known to point into
    /// StorageBuffer or Workgroup memory, the two storage classes for which the
    /// VariablePointers capabilities lift the memory-object restriction on `OpFunctionCall`
    /// pointer operands.
    ///
    /// Address-space specialization runs after `processCall`, so most pointers do not carry a
    /// concrete address space yet. A root qualifies only if it is a structured-buffer element
    /// pointer, has the `groupshared` rate (a call may be processed before
    /// `processGlobalVar` gives the variable its GroupShared pointer type), or already has an
    /// explicit StorageBuffer or GroupShared address space. Every other root, including a local
    /// variable or a parameter whose address space is still generic, is treated as Function
    /// memory.
    static bool isVariablePointerStorageAddress(IRInst* rootAddr)
    {
        if (!rootAddr)
            return false;
        if (rootAddr->getOp() == kIROp_RWStructuredBufferGetElementPtr)
            return true;
        if (as<IRGroupSharedRate>(rootAddr->getRate()))
            return true;
        auto ptrType = as<IRPtrTypeBase>(rootAddr->getDataType());
        if (!ptrType || !ptrType->hasAddressSpace())
            return false;
        switch (ptrType->getAddressSpace())
        {
        case AddressSpace::StorageBuffer:
        case AddressSpace::GroupShared:
            return true;
        default:
            return false;
        }
    }

    void processCall(IRCall* inst)
    {
        auto funcValue = inst->getOperand(0);
        if (auto targetIntrinsic = Slang::findBestTargetIntrinsicDecoration(
                funcValue,
                m_sharedContext->m_targetRequest->getTargetCaps()))
        {
            SpvSnippet* snippet = m_sharedContext->getParsedSpvSnippet(targetIntrinsic);
            if (!snippet)
                return;
            if (snippet->resultStorageClass != SpvStorageClassMax)
                SLANG_UNIMPLEMENTED_X(
                    "Specifying storage classes in spirv __target_intrinsic snippets");
            return;
        }

        // According to SPIRV spec, the if the operands of a call has pointer
        // type, then it can only be a memory-object. This means that if the
        // pointer is a result of `getElementPtr`, we cannot use it as an
        // argument. In this case, we have to allocate a temp var to pass the
        // value, and write them back to the original pointer after the call.
        //
        // > SPIRV Spec section 2.16.1:
        // >   - Any pointer operand to an OpFunctionCall must be a memory object
        // >     declaration, or
        // >     - a pointer to an element in an array that is a memory object
        // >       declaration, where the element type is OpTypeSampler or OpTypeImage.
        //
        // However, this restriction is removed for Workgroup and StorageBuffer if
        // VariablePointers or VariablePointersStorageBuffer is declared.
        // > If the VariablePointers or VariablePointersStorageBuffer capability is declared, (...)
        // > For pointer operands to OpFunctionCall, the memory object declaration-restriction is
        // > removed for the following storage classes:
        // > - StorageBuffer
        // > - Workgroup
        List<IRInst*> newArgs;
        struct WriteBackPair
        {
            IRInst* originalAddrArg;
            IRInst* tempVar;
        };
        List<WriteBackPair> writeBacks;
        IRBuilder builder(inst);
        builder.setInsertBefore(inst);
        auto funcType = as<IRFuncType>(funcValue->getFullType());
        bool argsChanged = false;
        for (UInt i = 0; i < inst->getArgCount(); i++)
        {
            auto arg = inst->getArg(i);
            auto paramType = funcType->getParamType(i);
            if (auto ptrType = as<IRPtrType>(paramType))
            {
                if (ptrType->getAddressSpace() == AddressSpace::GroupShared)
                {
                    // If the parameter has an explicit pointer type in groupshared space,
                    // then we know the user is using the variable pointer
                    // capability to pass a true pointer.
                    // In this case we should not rewrite the call.
                    newArgs.add(arg);
                    m_sharedContext->m_needVariablePointer = true;
                    continue;
                }
                if (ptrType->getAddressSpace() == AddressSpace::UserPointer)
                {
                    // If the parameter has an explicit pointer type,
                    // then we know the user is using the PhysicalStorageBuffer
                    // capability to pass a true pointer.
                    // In this case we should not rewrite the call.
                    newArgs.add(arg);
                    continue;
                }
            }
            auto ptrType = as<IRPtrTypeBase>(arg->getDataType());
            if (!as<IRPtrTypeBase>(arg->getDataType()))
            {
                newArgs.add(arg);
                continue;
            }
            // Is the arg already a memory-object by SPIRV definition?
            // If so we don't need to allocate a temp var.
            switch (arg->getOp())
            {
            case kIROp_Var:
            case kIROp_GlobalVar:
                newArgs.add(arg);
                continue;
            case kIROp_Param:
                if (arg->getParent() == getParentFunc(arg)->getFirstBlock())
                {
                    newArgs.add(arg);
                    continue;
                }
                break;
            default:
                break;
            }
            auto root = getRootAddr(arg);
            if (root)
            {
                switch (root->getOp())
                {
                case kIROp_RWStructuredBufferGetElementPtr:
                    if (funcType)
                    {
                        if (funcType->getParamCount() > i &&
                            as<IRRefParamType>(funcType->getParamType(i)))
                        {
                            // If we are passing an address from a structured buffer as a
                            // ref argument, pass the original pointer as is.
                            // This is to support core module atomic functions.
                            newArgs.add(arg);
                            continue;
                        }
                    }
                }
            }

            // Variable pointers lift the memory-object restriction only for StorageBuffer and
            // Workgroup pointers, so a module that enables them still needs a temp var for any
            // other argument, such as the address of a field of a local struct or of a `this`
            // parameter.
            if (m_sharedContext->m_needVariablePointer && isVariablePointerStorageAddress(root))
            {
                newArgs.add(arg);
                continue;
            }

            // If we reach here, we need to allocate a temp var.
            auto tempVar = builder.emitVar(ptrType->getValueType());
            builder.addDecoration(tempVar, kIROp_DisableCopyEliminationDecoration);
            auto load = builder.emitLoad(arg);
            builder.emitStore(tempVar, load);
            newArgs.add(tempVar);
            argsChanged = true;

            // We may need to write the value back to the original pointer argument
            // after the call.
            //
            // If callee doesn't modify the memory location, no need to write back.
            if (funcType && funcType->getParamCount() > i &&
                as<IRBorrowInParamType>(funcType->getParamType(i)))
                continue;
            // If the buffer location is immutable, don't write back.
            if (isPointerToImmutableLocation(root))
                continue;
            writeBacks.add(WriteBackPair{arg, tempVar});
        }
        SLANG_ASSERT((UInt)newArgs.getCount() == inst->getArgCount());
        if (argsChanged)
        {
            auto newCall = builder.emitCallInst(inst->getFullType(), inst->getCallee(), newArgs);
            for (auto wb : writeBacks)
            {
                auto newVal = builder.emitLoad(wb.tempVar);
                builder.emitStore(wb.originalAddrArg, newVal);
            }
            inst->replaceUsesWith(newCall);
            inst->removeAndDeallocate();
            addUsersToWorkList(newCall);
        }
    }

    Dictionary<IRInst*, IRInst*> m_mapArrayValueToVar;

    // Cache of `Abort` message struct types, keyed on a tuple type whose element
    // sequence matches the message field types. This keeps identical payload
    // signatures on one nominal struct type instead of bloating the module with
    // a fresh struct type per call site.
    Dictionary<IRTupleType*, IRStructType*> m_abortMessageTypes;

    // Replace getElement(x, i) with, y = store(x); p = getElementPtr(y, i); load(p),
    // when i is not a constant. SPIR-V has no support for dynamic indexing into values like we do.
    // It may be advantageous however to do this further up the pipeline
    void processGetElement(IRGetElement* inst)
    {
        IRInst* x = nullptr;
        List<IRInst*> indices;
        IRGetElement* c = inst;
        do
        {
            if (as<IRIntLit>(c->getIndex()))
                break;
            x = c->getBase();
            indices.add(c->getIndex());
        } while (c = as<IRGetElement>(c->getBase()), c);

        if (!x)
            return;

        IRBuilder builder(m_sharedContext->m_irModule);
        IRInst* y = nullptr;
        builder.setInsertBefore(inst);
        if (!m_mapArrayValueToVar.tryGetValue(x, y))
        {
            if (x->getParent()->getOp() == kIROp_ModuleInst)
                builder.setInsertBefore(inst);
            else
                setInsertAfterOrdinaryInst(&builder, x);
            y = builder.emitVar(x->getDataType(), AddressSpace::Function);
            builder.emitStore(y, x);
            if (x->getParent()->getOp() != kIROp_ModuleInst)
                m_mapArrayValueToVar.set(x, y);
        }
        builder.setInsertBefore(inst);
        for (Index i = indices.getCount() - 1; i >= 0; --i)
            y = builder.emitElementAddress(y, indices[i]);
        const auto newInst = builder.emitLoad(y);
        inst->replaceUsesWith(newInst);
        inst->removeAndDeallocate();
        addUsersToWorkList(newInst);
    }

    void processGetElementPtrImpl(IRInst* gepInst, IRInst* base, IRInst* index)
    {
        if (auto ptrType = as<IRPtrTypeBase>(base->getDataType()))
        {
            if (!ptrType->hasAddressSpace())
                return;
            auto oldResultType = as<IRPtrTypeBase>(gepInst->getDataType());
            // An element pointer of an untyped `SPIRVUntypedPtrType` base is itself untyped so
            // it emits `OpUntypedAccessChainKHR`; that typed->untyped transition happens at the
            // same (Uniform) address space, which the address-space check alone would miss.
            auto newOp = as<IRSPIRVUntypedPtrType>(ptrType) ? kIROp_SPIRVUntypedPtrType
                                                            : oldResultType->getOp();
            if (oldResultType->getAddressSpace() != ptrType->getAddressSpace() ||
                oldResultType->getOp() != newOp)
            {
                IRBuilder builder(m_sharedContext->m_irModule);
                builder.setInsertBefore(gepInst);
                auto newPtrType = builder.getPtrType(
                    newOp,
                    oldResultType->getValueType(),
                    ptrType->getAccessQualifier(),
                    ptrType->getAddressSpace(),
                    ptrType->getDataLayout());
                IRInst* args[2] = {base, index};
                auto newInst = builder.emitIntrinsicInst(newPtrType, gepInst->getOp(), 2, args);
                gepInst->replaceUsesWith(newInst);
                gepInst->removeAndDeallocate();
                addUsersToWorkList(newInst);
            }
        }
    }

    void processGetElementPtr(IRGetElementPtr* gepInst)
    {
        processGetElementPtrImpl(gepInst, gepInst->getBase(), gepInst->getIndex());
    }

    void processRWStructuredBufferGetElementPtr(IRRWStructuredBufferGetElementPtr* gepInst)
    {
        // If the base is already a Ptr, delegate to the generic path which
        // propagates the base's address space.
        auto base = gepInst->getBase();
        if (as<IRPtrTypeBase>(base->getDataType()))
        {
            processGetElementPtrImpl(gepInst, base, gepInst->getIndex());
            return;
        }

        // When the base is a structured-buffer resource type (e.g. the result
        // of `SPIRVLoadDescriptorFromHeap`), the SPIR-V emit path forces the
        // result pointer into the StorageBuffer (or Uniform, pre-1.4) storage
        // class in `emitStructuredBufferGetElementPtr`.  Mirror that decision
        // on the IR so downstream passes -- in particular processFieldAddress
        // walking into a struct-typed element -- can propagate the address
        // space to chained pointers.  Without this, a `things[i].field` chain
        // on a `DescriptorHandle<RWStructuredBuffer<Struct>>` produces a
        // `FieldAddress` whose result pointer still carries AddressSpace::Generic,
        // which the emitter then treats as Function -- yielding invalid SPIR-V
        // (issue #11027).
        //
        // The address-space choice here must stay in sync with the emitter's
        // `emitStructuredBufferGetElementPtr` in slang-emit-spirv.cpp; both
        // currently call `getStorageBufferAddressSpace()` (StorageBuffer on
        // SPIR-V 1.4+, Uniform otherwise).
        if (!as<IRHLSLStructuredBufferTypeBase>(base->getDataType()))
            return;
        auto oldResultType = as<IRPtrTypeBase>(gepInst->getDataType());
        if (!oldResultType || oldResultType->hasAddressSpace())
            return;
        IRBuilder builder(m_sharedContext->m_irModule);
        builder.setInsertBefore(gepInst);
        auto newPtrType = builder.getPtrType(
            oldResultType->getOp(),
            oldResultType->getValueType(),
            oldResultType->getAccessQualifier(),
            getStorageBufferAddressSpace(),
            oldResultType->getDataLayout());
        IRInst* args[2] = {base, gepInst->getIndex()};
        auto newInst = builder.emitIntrinsicInst(newPtrType, gepInst->getOp(), 2, args);
        gepInst->replaceUsesWith(newInst);
        gepInst->removeAndDeallocate();
        addUsersToWorkList(newInst);
    }

    // Retypes a descriptor-heap `ConstantBuffer<T>` fetch to a Uniform `SPIRVUntypedPtrType`.
    // The Uniform storage class preserves the uniform-buffer descriptor kind the application
    // binds into the heap slot, and the untyped pointer lets nested members be addressed with
    // `OpUntypedAccessChainKHR` (logical addressing off the block-struct layout decorations)
    // rather than a typed pointer that would need a pointer-type `ArrayStride`.
    void processConstantBufferDescriptorHeapLoad(IRSPIRVLoadDescriptorFromHeap* loadInst)
    {
        auto cbType = as<IRConstantBufferType>(loadInst->getDataType());
        if (!cbType)
            return;

        // Callers rewrite these loads only after `wrapRemainingConstantBufferElementTypes`, so
        // every element shape is a block struct by now.
        auto elementType = cbType->getElementType();
        SLANG_ASSERT(
            as<IRStructType>(elementType) &&
            "descriptor-heap ConstantBuffer element should be a block struct after wrapping");

        IRBuilder builder(m_sharedContext->m_irModule);
        builder.setInsertBefore(loadInst);
        builder.addDecorationIfNotExist(elementType, kIROp_SPIRVBlockDecoration);
        auto dataLayout = cbType->getDataLayout();
        if (!dataLayout)
            dataLayout = builder.getDefaultBufferLayoutType();
        auto newPtrType = builder.getPtrType(
            kIROp_SPIRVUntypedPtrType,
            elementType,
            AccessQualifier::Immutable,
            AddressSpace::Uniform,
            dataLayout);
        auto newLoad = builder.emitLoadDescriptorFromHeap(
            newPtrType,
            loadInst->getHeap(),
            loadInst->getIndex());
        loadInst->replaceUsesWith(newLoad);
        loadInst->removeAndDeallocate();
        addUsersToWorkList(newLoad);
    }

    // Rewrites descriptor-heap `ConstantBuffer<T>` loads to the untyped-Uniform pointer flavor.
    // Must run after `wrapRemainingConstantBufferElementTypes`: before wrapping,
    // scalar/vector/matrix elements are not yet block structs and would produce a non-block
    // buffer pointer.
    void processConstantBufferDescriptorHeapLoads()
    {
        List<IRSPIRVLoadDescriptorFromHeap*> loads;
        for (auto globalInst : m_module->getGlobalInsts())
        {
            auto cbType = as<IRConstantBufferType>(globalInst);
            if (!cbType)
                continue;
            traverseUses(
                cbType,
                [&](IRUse* use)
                {
                    if (auto load = as<IRSPIRVLoadDescriptorFromHeap>(use->getUser());
                        load && load->getFullType() == cbType)
                        loads.add(load);
                });
        }
        for (auto load : loads)
            processConstantBufferDescriptorHeapLoad(load);
    }

    void processMeshOutputGetElementPtr(IRMeshOutputRef* gepInst)
    {
        processGetElementPtrImpl(gepInst, gepInst->getBase(), gepInst->getIndex());
    }

    void processMeshOutputSet(IRMeshOutputSet* setInst)
    {
        IRBuilder builder(m_sharedContext->m_irModule);
        builder.setInsertBefore(setInst);
        const auto p = builder.emitElementAddress(setInst->getBase(), setInst->getIndex());
        const auto s = builder.emitStore(p, setInst->getElementValue());
        setInst->removeAndDeallocate();
        addToWorkList(p);
        addToWorkList(s);
    }

    void processGetOffsetPtr(IRInst* offsetPtrInst)
    {
        auto ptrOperandType = as<IRPtrType>(offsetPtrInst->getOperand(0)->getDataType());
        if (!ptrOperandType)
            return;
        if (!ptrOperandType->hasAddressSpace())
            return;
        auto resultPtrType = as<IRPtrType>(offsetPtrInst->getDataType());
        if (!resultPtrType)
            return;
        if (resultPtrType->getAddressSpace() != ptrOperandType->getAddressSpace())
        {
            IRBuilder builder(offsetPtrInst);
            builder.setInsertBefore(offsetPtrInst);
            auto newResultType = builder.getPtrType(
                resultPtrType->getOp(),
                resultPtrType->getValueType(),
                ptrOperandType->getAccessQualifier(),
                ptrOperandType->getAddressSpace(),
                ptrOperandType->getDataLayout());
            auto newInst = builder.replaceOperand(&offsetPtrInst->typeUse, newResultType);
            addUsersToWorkList(newInst);
        }
    }

    AddressSpace getStorageBufferAddressSpace()
    {
        return m_sharedContext->isSpirv14OrLater() ? AddressSpace::StorageBuffer
                                                   : AddressSpace::Uniform;
    }

    void processStructuredBufferLoad(IRInst* loadInst)
    {
        auto sb = loadInst->getOperand(0);
        auto index = loadInst->getOperand(1);
        IRBuilder builder(sb);
        builder.setInsertBefore(loadInst);
        IRInst* args[] = {sb, index};
        auto addrInst = builder.emitIntrinsicInst(
            builder.getPtrType(loadInst->getFullType(), getStorageBufferAddressSpace()),
            kIROp_RWStructuredBufferGetElementPtr,
            2,
            args);
        auto value = builder.emitLoad(addrInst);
        loadInst->replaceUsesWith(value);
        loadInst->removeAndDeallocate();
        addUsersToWorkList(value);
    }

    void processRWStructuredBufferStore(IRInst* storeInst)
    {
        auto sb = storeInst->getOperand(0);
        auto index = storeInst->getOperand(1);
        auto value = storeInst->getOperand(2);
        IRBuilder builder(sb);
        builder.setInsertBefore(storeInst);
        IRInst* args[] = {sb, index};
        auto addrInst = builder.emitIntrinsicInst(
            builder.getPtrType(value->getFullType(), getStorageBufferAddressSpace()),
            kIROp_RWStructuredBufferGetElementPtr,
            2,
            args);
        auto newStore = builder.emitStore(addrInst, value);
        storeInst->replaceUsesWith(newStore);
        storeInst->removeAndDeallocate();
        addUsersToWorkList(newStore);
    }

    void processImageSubscript(IRImageSubscript* subscript)
    {
        if (auto ptrType = as<IRPtrTypeBase>(subscript->getDataType()))
        {
            if (ptrType->hasAddressSpace())
                return;
            IRBuilder builder(m_sharedContext->m_irModule);
            builder.setInsertBefore(subscript);
            auto newPtrType = builder.getPtrType(
                ptrType->getOp(),
                ptrType->getValueType(),
                AddressSpace::Image,
                ptrType->getDataLayout());
            subscript->setFullType(newPtrType);

            // HACK: assumes the image operand is a load and replace it with
            // the pointer to satisfy SPIRV requirements.
            // We should consider changing the front-end to pass `this` by ref
            // for the __ref accessor so we will be guaranteed to have a pointer
            // image operand here.
            auto image = subscript->getImage();
            if (auto load = as<IRLoad>(image))
            {
                subscript->setOperand(0, load->getPtr());
                addUsersToWorkList(subscript);
            }
            else if (auto loadDescriptor = as<IRSPIRVLoadDescriptorFromHeap>(image))
            {
                // Descriptor heaps and NonUniform:
                // NonUniform is not propagated onto this heap texel pointer.
                // SPIRVLoadTexelPointerFromHeap is handled by neither the float
                // pass nor propagateNonUniformDecorations. Today that is harmless
                // because image atomics on descriptor-heap resources are rejected
                // by the atomic-destination validator (E41403, see
                // validateAtomicOperations in slang-ir-validate.cpp), so this op
                // never reaches an atomic that would require the decoration. If
                // heap image atomics are ever enabled, NonUniform handling for
                // this op must be added in tandem.
                auto texelPtr = builder.emitSPIRVLoadTexelPointerFromHeap(
                    newPtrType,
                    loadDescriptor->getHeap(),
                    loadDescriptor->getIndex(),
                    loadDescriptor->getDataType(),
                    subscript->getCoord(),
                    subscript->hasSampleCoord() ? subscript->getSampleCoord()
                                                : builder.getIntValue(builder.getIntType(), 0));
                subscript->replaceUsesWith(texelPtr);
                subscript->removeAndDeallocate();
                addUsersToWorkList(texelPtr);
            }
        }
    }

    void processFieldAddress(IRFieldAddress* inst)
    {
        if (auto ptrType = as<IRPtrTypeBase>(inst->getBase()->getDataType()))
        {
            if (!ptrType->hasAddressSpace())
                return;
            auto oldResultType = as<IRPtrTypeBase>(inst->getDataType());

            // A field pointer of an untyped `SPIRVUntypedPtrType` base is itself untyped so it
            // emits `OpUntypedAccessChainKHR`; that typed->untyped transition happens at the
            // same (Uniform) address space, which the address-space check alone would miss.
            auto newOp = as<IRSPIRVUntypedPtrType>(ptrType) ? kIROp_SPIRVUntypedPtrType
                                                            : oldResultType->getOp();
            if (oldResultType->getAddressSpace() != ptrType->getAddressSpace() ||
                oldResultType->getOp() != newOp)
            {
                IRBuilder builder(m_sharedContext->m_irModule);
                builder.setInsertBefore(inst);
                auto newPtrType = builder.getPtrType(
                    newOp,
                    oldResultType->getValueType(),
                    ptrType->getAccessQualifier(),
                    ptrType->getAddressSpace(),
                    ptrType->getDataLayout());
                auto newInst =
                    builder.emitFieldAddress(newPtrType, inst->getBase(), inst->getField());
                inst->replaceUsesWith(newInst);
                inst->removeAndDeallocate();
                addUsersToWorkList(newInst);
            }
        }
    }

    void processFieldExtract(IRFieldExtract* inst)
    {
        auto ptrType = as<IRPtrType>(inst->getDataType());
        if (!ptrType)
            return;
        auto newPtrType = ptrType;
        if (newPtrType == ptrType)
            return;
        IRBuilder builder(inst);
        auto newInst = builder.replaceOperand(&inst->typeUse, newPtrType);
        addUsersToWorkList(newInst);
    }

    void duplicateMergeBlockIfNeeded(IRUse* breakBlockUse)
    {
        auto breakBlock = as<IRBlock>(breakBlockUse->get());
        if (breakBlock->getFirstInst()->getOp() != kIROp_Unreachable)
        {
            return;
        }
        bool hasMoreThanOneUser = false;
        for (auto use = breakBlock->firstUse; use; use = use->nextUse)
        {
            if (use->getUser() != breakBlockUse->getUser())
            {
                hasMoreThanOneUser = true;
                break;
            }
        }
        if (!hasMoreThanOneUser)
            return;

        // Create a duplicate block for this use.
        IRBuilder builder(breakBlock);
        builder.setInsertBefore(breakBlock);
        auto block = builder.emitBlock();
        builder.emitUnreachable();
        breakBlockUse->set(block);
    }

    // Use standard continue elimination at -O0. With optimization, also simplify eligible loops
    // and merge simple returns in non-entry-point functions.
    void prepareFunctionControlFlow(IRFunc* func)
    {
        if (m_sharedContext->m_targetProgram->getOptionSet().getOptimizationLevel() ==
            OptimizationLevel::None)
        {
            eliminateContinueBlocksInFunc(m_module, func);
            return;
        }

        List<IRLoop*> loops;
        for (auto block : getPostorder(func))
        {
            if (auto loop = as<IRLoop>(block->getTerminator()))
                loops.add(loop);
        }
        // Rewrite inner breakable regions before matching the enclosing continue.
        for (auto loop : loops)
        {
            if (loop->getContinueBlock() == loop->getTargetBlock())
                mergeSimpleBreakableRegion(loop);
            else if (!tryMergeSimpleContinue(loop))
                eliminateContinueBlocks(m_module, loop);
        }

        if (!func->findDecoration<IREntryPointDecoration>())
            mergeSimpleReturns(func);
    }

    void processLoop(IRLoop* loop)
    {
        // 2.11.1. Rules for Structured Control-flow Declarations
        // Structured control flow declarations must satisfy the following
        // rules:
        //   - the merge block declared by a header block must not be a merge
        //     block declared by any other header block
        //   - each header block must strictly structurally dominate its merge
        //     block
        //   - all back edges must branch to a loop header, with each loop
        //     header having exactly one back edge branching to it
        //   - for a given loop header, its merge block, OpLoopMerge Continue
        //     Target, and corresponding back-edge block:
        //       - the Continue Target and merge block must be different blocks
        //       - the loop header must structurally dominate the Continue
        //         Target
        //       - the Continue Target must structurally dominate the back-edge
        //         block
        //       - the back-edge block must structurally post dominate the
        //         Continue Target

        // Control-flow preparation has already made each loop's continue block
        // the same as its target block.
        const auto t = loop->getTargetBlock();
        auto c = loop->getContinueBlock();

        // Our IR allows multiple back-edges to a loop header if this is also
        // the loop continue block. SPIR-V does not so replace them with a
        // single intermediate block
        if (c == t)
        {
            // Subtract one predecessor for the loop entry
            const auto numBackEdges = c->getPredecessors().getCount() - 1;

            // If we have multiple back-edges, make a new block at the end of
            // the loop to be the new continue block which jumps straight to
            // the loop header.
            //
            // If we have a single back-edge, we still may need to perform this
            // transformation to make sure that the back-edge block
            // structurally post-dominates the continue target. For example
            // consider the loop:
            //
            // int i = 0;
            // while(true)
            //     if(foo()) break;
            //
            // If we translate this to
            // loop target=t break=b, continue=t
            // t: if foo goto x else goto y
            // x: goto b -- break
            // y: goto t
            // b: ...
            //
            // The back edge block, y, does not post-dominate the continue target, t.
            //
            // So we transform this to:
            //
            // loop target=t break=b, continue=c
            // t: if foo goto x else goto y
            // x: goto b -- break
            // y: goto c
            // c: goto t
            // b: ...
            //
            // Now the back edge block and the continue target are one and the
            // same, so the condition trivially holds.
            //
            // TODO: We don't need to always perform this, we could replace the
            // below condition with `numBackEdges > 1 ||
            //     !postDominates(backJumpingBlock, c)`
            if (numBackEdges > 0)
            {
                IRBuilder builder(m_sharedContext->m_irModule);
                builder.setInsertInto(loop->getParent());
                IRCloneEnv cloneEnv;
                cloneEnv.squashChildrenMapping = true;

                // Insert a new continue block at the end of the loop
                const auto newContinueBlock = builder.emitBlock();
                addToWorkList(newContinueBlock);

                newContinueBlock->insertBefore(loop->getBreakBlock());

                // This block simply branches to the loop header, forwarding
                // any params
                List<IRInst*> ps;
                for (const auto p : c->getParams())
                {
                    const auto q = cast<IRParam>(cloneInst(&cloneEnv, &builder, p));
                    newContinueBlock->addParam(q);
                    ps.add(q);
                }
                // Replace all jumps to our loop header/old continue block
                c->replaceUsesWith(newContinueBlock);

                // Restore the target block
                loop->block.set(t);

                // Branch to the target in our new continue block
                auto branch = builder.emitBranch(t, ps.getCount(), ps.getBuffer());
                addToWorkList(branch);
            }
        }
        duplicateMergeBlockIfNeeded(&loop->breakBlock);
        addToWorkList(loop->getTargetBlock());
    }

    void processIfElse(IRIfElse* inst)
    {
        duplicateMergeBlockIfNeeded(&inst->afterBlock);

        // SPIRV does not allow using merge block directly as true/false block,
        // so we need to create an intermediate block if this is the case.
        IRBuilder builder(inst);

        auto addIntermediateBlock = [&](auto& replaceBlock)
        {
            builder.setInsertBefore(inst->getAfterBlock());
            auto newBlock = builder.emitBlock();

            // Add an IRDebugLine to the block we're creating. Find the first
            // IRDebugLine in the 'after' block, and copy that.
            for (auto afterInst : inst->getAfterBlock()->getChildren())
            {
                if (auto debugLine = as<IRDebugLine>(afterInst))
                {
                    IRCloneEnv cloneEnv;
                    cloneInst(&cloneEnv, &builder, debugLine);
                    break;
                }
            }

            builder.emitBranch(inst->getAfterBlock());
            replaceBlock.set(newBlock);
            addToWorkList(newBlock);
        };

        if (inst->getTrueBlock() == inst->getAfterBlock())
        {
            addIntermediateBlock(inst->trueBlock);
        }
        if (inst->getFalseBlock() == inst->getAfterBlock())
        {
            addIntermediateBlock(inst->falseBlock);
        }
    }

    void processSwitch(IRSwitch* inst)
    {
        duplicateMergeBlockIfNeeded(&inst->breakLabel);

        // SPIRV does not allow using merge block directly as case block,
        // so we need to create an intermediate block if this is the case.
        IRBuilder builder(inst);
        if (inst->getDefaultLabel() == inst->getBreakLabel())
        {
            builder.setInsertBefore(inst->getBreakLabel());
            auto newBlock = builder.emitBlock();
            builder.emitBranch(inst->getBreakLabel());
            inst->defaultLabel.set(newBlock);
            addToWorkList(newBlock);
        }
        for (UInt i = 0; i < inst->getCaseCount(); i++)
        {
            if (inst->getCaseLabel(i) == inst->getBreakLabel())
            {
                builder.setInsertBefore(inst->getBreakLabel());
                auto newBlock = builder.emitBlock();
                builder.emitBranch(inst->getBreakLabel());
                inst->getCaseLabelUse(i)->set(newBlock);
                addToWorkList(newBlock);
            }
        }
    }

    void maybeHoistConstructInstToGlobalScope(IRInst* inst)
    {
        // If all of the operands to this instruction are global, and are not global
        // variables, we can hoist this constructor to be a global too.
        // This is important to make sure
        // that vectors made of constant components end up being emitted as
        // constant vectors (using OpConstantComposite).
        UIndex opIndex = 0;
        for (auto operand = inst->getOperands(); opIndex < inst->getOperandCount();
             operand++, opIndex++)
        {
            if (operand->get()->getParent() != m_module->getModuleInst())
                return;

            if (as<IRGlobalParam>(operand->get()))
                return;
        }
        inst->insertAtEnd(m_module->getModuleInst());
    }

    void processDefaultConstruct(IRInst* inst)
    {
        // Handle DefaultConstruct for DescriptorHandleType.
        // In SPIRV, DescriptorHandle is lowered to uint64 (spvBindlessTextureNV, texture/sampler
        // kinds only) or uint2. A default-constructed handle should be a zero value.
        auto type = inst->getDataType();
        if (type && type->getOp() == kIROp_DescriptorHandleType)
        {
            IRBuilder builder(m_module);
            builder.setInsertBefore(inst);
            auto targetCaps = m_sharedContext->m_targetProgram->getTargetReq()->getTargetCaps();
            bool hasBindlessTextureNV = targetCaps.implies(CapabilityAtom::spvBindlessTextureNV);

            IRInst* castInst = nullptr;
            if (isDescriptorHandleRepresentedAsUInt64(type, hasBindlessTextureNV))
            {
                // uint64 form (texture/sampler kinds under spvBindlessTextureNV)
                auto uint64Type = builder.getUInt64Type();
                auto zero64 = builder.getIntValue(uint64Type, 0);
                castInst =
                    builder.emitIntrinsicInst(type, kIROp_CastUInt64ToDescriptorHandle, 1, &zero64);
            }
            else
            {
                // Default: DescriptorHandle is uint2
                auto uint32Type = builder.getUIntType();
                auto zero = builder.getIntValue(uint32Type, 0);
                auto vecType =
                    builder.getVectorType(uint32Type, builder.getIntValue(builder.getIntType(), 2));
                auto zeroVec =
                    builder.emitIntrinsicInst(vecType, kIROp_MakeVectorFromScalar, 1, &zero);
                castInst =
                    builder.emitIntrinsicInst(type, kIROp_CastUInt2ToDescriptorHandle, 1, &zeroVec);
            }
            inst->replaceUsesWith(castInst);
            inst->removeAndDeallocate();
        }
    }

    void processConstructor(IRInst* inst)
    {
        maybeHoistConstructInstToGlobalScope(inst);

        if (inst->getOp() == kIROp_MakeVector && inst->getParent()->getOp() == kIROp_ModuleInst &&
            inst->getOperandCount() !=
                (UInt)getIntVal(as<IRVectorType>(inst->getDataType())->getElementCount()))
        {
            // SPIRV's OpConstantComposite inst requires the number of operands to
            // exactly match the number of elements of the composite, so the general
            // form of vector construction will not work, and we need to convert it.
            //
            List<IRInst*> args;
            IRBuilder builder(inst);
            builder.setInsertBefore(inst);
            for (UInt i = 0; i < inst->getOperandCount(); i++)
            {
                auto operand = inst->getOperand(i);
                if (auto operandVecType = as<IRVectorType>(operand->getDataType()))
                {
                    auto operandVecSize = getIntVal(operandVecType->getElementCount());
                    for (IRIntegerValue j = 0; j < operandVecSize; j++)
                    {
                        args.add(builder.emitElementExtract(operand, j));
                    }
                }
                else
                {
                    args.add(operand);
                }
            }
            auto newMakeVector = builder.emitMakeVector(inst->getDataType(), args);
            inst->replaceUsesWith(newMakeVector);
        }
    }

    void processMakeCombinedTextureSamplerFromHandle(IRInst* inst)
    {
        // Rewrite `MakeCombinedTextureSamplerFromHandle(uint2_handle)` to
        // `MakeCombinedTextureSampler(
        //      LoadDescriptorFromHeap(ResourceHeap, uint2_handle.x),
        //      LoadDescriptorFromHeap(SamplerHeap, uint2_handle.y))`
        auto textureType = getTextureTypeFromCombinedTextureSampler(inst->getDataType());
        auto samplerType = getSamplerTypeFromCombinedTextureSampler(inst->getDataType());

        IRBuilder builder(inst);
        builder.setInsertBefore(inst);
        auto texture = builder.emitLoadDescriptorFromHeap(
            textureType,
            builder.emitSPIRVResourceDescriptorHeap(),
            builder.emitElementExtract(inst->getOperand(0), IRIntegerValue(0)));
        auto sampler = builder.emitLoadDescriptorFromHeap(
            samplerType,
            builder.emitSPIRVSamplerDescriptorHeap(),
            builder.emitElementExtract(inst->getOperand(0), IRIntegerValue(1)));
        auto newInst =
            builder.emitMakeCombinedTextureSampler(inst->getDataType(), texture, sampler);
        inst->replaceUsesWith(newInst);
        inst->removeAndDeallocate();
    }

    static bool isAsmInst(IRInst* inst)
    {
        return (as<IRSPIRVAsmInst>(inst) || as<IRSPIRVAsmOperand>(inst));
    }

    void processConvertTexel(IRInst* asmBlockInst, IRInst* inst)
    {
        // If we see `__convertTexel(x)`, we need to return a vector<__sampledElementType(x), 4>.
        IRInst* operand = inst->getOperand(0);
        auto elementType = getSPIRVSampledElementType(operand->getDataType());
        auto valueElementType = getVectorElementType(operand->getDataType());
        IRBuilder builder(inst);
        builder.setInsertBefore(asmBlockInst);
        if (elementType != valueElementType)
        {
            auto floatCastType = replaceVectorElementType(operand->getDataType(), elementType);
            operand = builder.emitCast(floatCastType, operand);
        }
        auto vecType = builder.getVectorType(elementType, 4);
        if (vecType != operand->getDataType())
        {
            if (!as<IRVectorType>(operand->getDataType()))
                operand = builder.emitMakeVectorFromScalar(vecType, operand);
            else
                operand = builder.emitVectorReshape(vecType, operand);
        }
        builder.setInsertBefore(inst);
        auto spvAsmOperand = builder.emitSPIRVAsmOperandInst(operand);
        inst->replaceUsesWith(spvAsmOperand);
        inst->removeAndDeallocate();
    }

    void processSPIRVAsm(IRSPIRVAsm* inst)
    {
        // Move anything that is not an spirv instruction to the outer parent.
        for (auto child : inst->getModifiableChildren())
        {
            if (!isAsmInst(child))
                child->insertBefore(inst);
            else if (child->getOp() == kIROp_SPIRVAsmOperandConvertTexel)
                processConvertTexel(inst, child);
        }
    }

    // TODO: Currently SPIRV doesn't support non-32-bit integer types for bitfield extract and
    // insert. We will relax this restriction once this is done:
    // https://github.com/shader-slang/slang/issues/7015.
    void processBitFieldOp(IRInst* inst)
    {
        auto dataType = inst->getDataType();
        IRVectorType* vectorType = as<IRVectorType>(dataType);
        Slang::IRType* elementType = dataType;
        if (vectorType)
            elementType = vectorType->getElementType();

        const IntInfo i = getIntTypeInfo(m_codeGenContext->getTargetReq(), elementType);

        // SPIRV doesn't support non-32bit integer types, so we need to convert
        if (i.width < 32)
        {
            IRBuilder builder(inst);
            builder.setInsertBefore(inst);
            IRType* intType = i.isSigned ? static_cast<IRType*>(builder.getIntType())
                                         : static_cast<IRType*>(builder.getUIntType());
            auto targetType = vectorType
                                  ? builder.getVectorType(intType, vectorType->getElementCount())
                                  : intType;
            auto baseInst = builder.emitCast(targetType, inst->getOperand(0));
            builder.replaceOperand(inst->getOperands(), baseInst);
            if (inst->getOp() == kIROp_BitfieldInsert)
            {
                auto insertInst = builder.emitCast(targetType, inst->getOperand(1));
                builder.replaceOperand(inst->getOperands() + 1, insertInst);
            }
            inst->setFullType(intType);
        }
    }

    // Creates a new function with a different parameter order.
    // OpCooperativeMatrixPerElementOpNV expects a callback function to have the parameter
    // in the following order:
    //   return-type CallbackFunction(uint, uint, coopmat1, functorThis, coopmat2, coopmat3, ...)
    // But what we have by default is:
    //   return-type CallbackFunction(functorThis, uint, uint, coopmat1, coopmat2, coopmat3, ...)
    //
    // The new function will do the following,
    //   return-type newCallback(uint a, uint b, T mat1, TFunc f, T mat2, T mat3, ...)
    //   { return targetFunc(f, a, b, mat1, mat2, mat3, ...); }
    IRFunc* createWrapperFunctionForPerElement(IRBuilder& builder, IRFunc* targetFunc)
    {
        List<IRType*> paramTypes;
        for (UInt i = 0; i < targetFunc->getParamCount(); i++)
        {
            paramTypes.add(targetFunc->getParamType(i));
        }

        SLANG_ASSERT(paramTypes.getCount() >= 4);

        // Consider `matrix.MapElement((..., value) => value * scale)`. The map instruction passes
        // the lambda's capture struct as an optional operand. The callback must accept that same
        // struct value so SPIR-V sees identical operand and parameter types.
        IRType* tempTypes[4];
        tempTypes[3] = paramTypes[0];
        tempTypes[0] = paramTypes[1];
        tempTypes[1] = paramTypes[2];
        tempTypes[2] = paramTypes[3];
        paramTypes[0] = tempTypes[0];
        paramTypes[1] = tempTypes[1];
        paramTypes[2] = tempTypes[2];
        paramTypes[3] = tempTypes[3];

        IRType* returnType = targetFunc->getDataType()->getResultType();

        IRBuilderInsertLocScope insertLocScope(&builder);
        auto wrapperFunc = builder.createFunc();
        builder.setDataType(wrapperFunc, builder.getFuncType(paramTypes, returnType));
        builder.setInsertInto(wrapperFunc);
        auto block = builder.emitBlock();
        builder.setInsertInto(block);

        List<IRInst*> params;
        for (Index i = 0; i < paramTypes.getCount(); i++)
        {
            params.add(builder.emitParam(paramTypes[i]));
        }

        IRInst* tempParams[4];
        tempParams[0] = params[3];
        tempParams[1] = params[0];
        tempParams[2] = params[1];
        tempParams[3] = params[2];
        params[0] = tempParams[0];
        params[1] = tempParams[1];
        params[2] = tempParams[2];
        params[3] = tempParams[3];

        auto result = builder.emitCallInst(returnType, targetFunc, params);
        builder.emitReturn(result);
        return wrapperFunc;
    }

    void processCoopMatMapElementIFunc(IRCoopMatMapElementIFunc* inst)
    {
        IRBuilder builder{inst};
        builder.setInsertBefore(inst);

        auto ifuncCall = inst->getIFuncCall();

        // `this` of the functor is optional.
        // Skip the synthesis if `this` is not passed.
        // If `this` parameter is present, then the first parameter of the functor should be
        // a struct instead of an int.
        if (inst->hasIFuncThis())
        {
            SLANG_ASSERT(ifuncCall->getParamType(0) == inst->getIFuncThis()->getDataType());
            auto funcSynth = createWrapperFunctionForPerElement(builder, ifuncCall);
            inst->setIFuncCall(funcSynth);
        }
    }

    void legalizeSPIRVEntryPoint(IRFunc* func, IREntryPointDecoration* entryPointDecor)
    {
        auto stage = entryPointDecor->getProfile().getStage();
        switch (stage)
        {
        case Stage::Geometry:
            if (!func->findDecoration<IRInstanceDecoration>())
            {
                IRBuilder builder(func);
                builder.addDecoration(
                    func,
                    kIROp_InstanceDecoration,
                    builder.getIntValue(builder.getUIntType(), 1));
            }
            break;
        case Stage::Compute:
            if (!func->findDecoration<IRNumThreadsDecoration>())
            {
                IRBuilder builder(func);
                auto one = builder.getIntValue(builder.getUIntType(), 1);
                IRInst* args[3] = {one, one, one};
                builder.addDecoration(func, kIROp_NumThreadsDecoration, args, 3);
            }
            break;
        }
    }

    struct GlobalInstInliningContext : public GlobalInstInliningContextGeneric
    {
        bool isLegalGlobalInstForTarget(IRInst* inst) override
        {
            // Spec-const-rate instructions must stay at their current scope
            // (module level or inside a generic) because SPIR-V requires
            // OpSpecConstantOp results to appear outside function bodies.
            // Only ops validated by canOperationBeSpecConst (via
            // shouldHaveSpecConstRate in _createInst) acquire this rate.
            if (isSpecConstRateType(inst->getFullType()))
                return true;
            switch (inst->getOp())
            {
            case kIROp_MakeStruct:
            case kIROp_MakeArray:
            case kIROp_MakeArrayFromElement:
            case kIROp_MakeVector:
            case kIROp_MakeMatrix:
            case kIROp_MakeMatrixFromScalar:
            case kIROp_MakeVectorFromScalar:
                return true;
            default:
                return as<IRSPIRVAsmOperand>(inst);
            };
        }

        bool isInlinableGlobalInstForTarget(IRInst* inst) override
        {
            switch (inst->getOp())
            {
            case kIROp_SPIRVAsm:
                return true;
            default:
                break;
            }

            if (as<IRSPIRVAsmInst>(inst))
                return true;
            if (as<IRSPIRVAsmOperand>(inst))
                return true;
            return false;
        }

        bool shouldBeInlinedForTarget(IRInst* user) override
        {
            if (as<IRSPIRVAsmOperand>(user) && as<IRSPIRVAsmOperandInst>(user))
                return true;
            else if (as<IRSPIRVAsmInst>(user))
                return true;
            return false;
        }

        IRInst* getOutsideASM(IRInst* beforeInst) override
        {
            auto parent = beforeInst->getParent();
            while (parent)
            {
                if (as<IRSPIRVAsm>(parent))
                {
                    return parent;
                }
                parent = parent->getParent();
            }
            return beforeInst;
        }
    };

    void processPtrLit(IRInst* inst)
    {
        IRBuilder builder(inst);
        builder.setInsertBefore(inst);
        auto newPtrType = as<IRPtrType>(inst->getFullType());
        auto newInst =
            builder.emitCastIntToPtr(newPtrType, builder.getIntValue(builder.getUInt64Type(), 0));
        inst->replaceUsesWith(newInst);
        addUsersToWorkList(newInst);
    }

    /// Lower an `Abort` instruction into the form expected by the SPIRV emitter.
    ///
    /// The instruction arrives as `Abort(format, args...)`, where `format` must be a
    /// string literal and each variadic argument is an operand of its own.
    /// `OpAbortKHR` takes a single message operand: a struct whose first member is
    /// the format string packed as a `uint` array (little-endian bytes, including
    /// the null terminator) followed by the argument values. This function builds
    /// that struct value in IR and rewrites the instruction to `Abort(message)`.
    ///
    /// The conversion is done here rather than at emit time so the array and
    /// struct types go through the regular deduplicated type-emission path
    /// instead of being created ad hoc per call site. The struct type is marked
    /// physical so the emitter decorates its members with explicit `Offset`s, and
    /// the array type carries an explicit stride so it receives an `ArrayStride`
    /// decoration; both are required for the explicitly laid out message payload.
    void processAbort(IRInst* inst)
    {
        // Skip instructions this function already rewrote: the lowered form has
        // the single packed message-struct operand instead of a format string.
        if (inst->getOperandCount() == 1 && as<IRMakeStruct>(inst->getOperand(0)))
            return;

        IRBuilder builder(inst);
        builder.setInsertBefore(inst);

        auto formatLit = as<IRStringLit>(inst->getOperand(0));
        if (!formatLit)
        {
            m_sharedContext->m_sink->diagnose(
                Diagnostics::AbortFormatMustBeStringLiteral{.location = inst->sourceLoc});
            // Compilation has failed; drop the malformed instruction so that
            // downstream emit logic does not also trip over its string-typed
            // operand and report a secondary internal error.
            inst->replaceUsesWith(builder.getVoidValue());
            inst->removeAndDeallocate();
            return;
        }

        // Pack the format string, including its null terminator, into uint words
        // (little-endian byte order).
        auto uintType = builder.getUIntType();
        auto format = formatLit->getStringSlice();
        Index wordCount = (format.getLength() + 1 + 3) / 4;
        List<IRInst*> words;
        for (Index w = 0; w < wordCount; w++)
        {
            uint32_t word = 0;
            for (Index b = 0; b < 4; b++)
            {
                Index byteIndex = w * 4 + b;
                if (byteIndex < format.getLength())
                    word |= uint32_t(uint8_t(format[byteIndex])) << (8 * b);
            }
            words.add(builder.getIntValue(uintType, word));
        }
        auto arrayType = builder.getArrayTypeBase(
            kIROp_ArrayType,
            uintType,
            builder.getIntValue(builder.getIntType(), wordCount),
            builder.getIntValue(builder.getIntType(), sizeof(uint32_t)));
        auto formatArray =
            builder.emitMakeArray(arrayType, (UInt)words.getCount(), words.getBuffer());

        // The variadic arguments follow the format string.
        List<IRInst*> args;
        for (UInt i = 1; i < inst->getOperandCount(); i++)
            args.add(inst->getOperand(i));

        // The message struct uses explicit layout, and `OpTypeBool` has no
        // physical size in SPIRV, so widen bool arguments (scalar or vector)
        // to uint before they are added to the physical message payload.
        // `legalizeAbort` has already diagnosed unsupported payload shapes;
        // the release assert below defends that explicit-layout invariant.
        for (auto& arg : args)
        {
            auto argType = arg->getDataType();
            if (as<IRBoolType>(argType))
            {
                arg = builder.emitCast(uintType, arg);
                continue;
            }
            auto elementType = argType;
            if (auto vectorType = as<IRVectorType>(argType))
            {
                elementType = vectorType->getElementType();
                if (as<IRBoolType>(elementType))
                {
                    arg = builder.emitCast(
                        builder.getVectorType(uintType, vectorType->getElementCount()),
                        arg);
                    continue;
                }
            }
            SLANG_RELEASE_ASSERT(as<IRBasicType>(elementType));
        }

        // Build the message struct type `{ uint format[]; args... }` and value,
        // reusing a previously created struct type when another abort site has
        // the same payload signature.
        List<IRType*> fieldTypes;
        fieldTypes.add(arrayType);
        for (auto arg : args)
            fieldTypes.add(arg->getDataType());

        auto typeKey = builder.getTupleType(fieldTypes.getArrayView());

        IRStructType* structType = nullptr;
        if (!m_abortMessageTypes.tryGetValue(typeKey, structType))
        {
            structType = builder.createStructType();
            builder.addNameHintDecoration(structType, toSlice("AbortMessage"));
            builder.addPhysicalTypeDecoration(structType);
            for (auto fieldType : fieldTypes)
                builder.createStructField(structType, builder.createStructKey(), fieldType);
            m_abortMessageTypes.add(typeKey, structType);
        }

        List<IRInst*> fieldValues;
        fieldValues.add(formatArray);
        for (auto arg : args)
            fieldValues.add(arg);
        auto message = builder.emitMakeStruct(structType, fieldValues);

        IRInst* newAbort =
            builder.emitIntrinsicInst(builder.getVoidType(), kIROp_Abort, 1, &message);
        newAbort->sourceLoc = inst->sourceLoc;
        inst->transferDecorationsTo(newAbort);
        inst->replaceUsesWith(newAbort);
        inst->removeAndDeallocate();

        // `OpAbortKHR` is a block terminator: everything after the abort in
        // this block is unreachable, and the block's original branch must not
        // survive in the IR — otherwise a successor's phi would still name
        // this block as a predecessor that never actually branches to it in
        // the emitted SPIRV. Strip the trailing instructions (including the
        // terminator) and end the block with `unreachable`, mirroring the
        // treatment `discard` gets for `OpKill` in
        // removeUnreachableCodeAfterDiscardForOpKill().
        List<IRInst*> unreachableInsts;
        for (auto next = newAbort->getNextInst(); next; next = next->getNextInst())
            unreachableInsts.add(next);
        for (auto deadInst : unreachableInsts)
            deadInst->removeAndDeallocate();
        builder.setInsertAfter(newAbort);
        builder.emitUnreachable();

        // Give the new composite values their normal worklist processing (e.g.
        // hoisting the all-constant format array to the global scope).
        addToWorkList(formatArray);
        addToWorkList(message);
    }

    void processStructField(IRStructField* field)
    {
        auto newFieldType = field->getFieldType();
        if (newFieldType != field->getFieldType())
            field->setFieldType(newFieldType);
    }

    void processComparison(IRInst* inst)
    {
        auto operand0 = inst->getOperand(0);
        if (as<IRPtrType>(operand0->getDataType()))
        {
            // If we are doing pointer comparison, convert the operands into uints first.
            IRBuilder builder(inst);
            builder.setInsertBefore(inst);
            auto castToUInt = [&](IRInst* operand)
            {
                if (as<IRPtrLit>(operand))
                    return builder.getIntValue(builder.getUInt64Type(), 0);
                else
                    return builder.emitCastPtrToInt(operand);
            };
            auto newOperand0 = castToUInt(operand0);
            SLANG_ASSERT(as<IRPtrType>(inst->getOperand(1)->getDataType()));
            auto newOperand1 = castToUInt(inst->getOperand(1));
            inst = builder.replaceOperand(inst->getOperands(), newOperand0);
            inst = builder.replaceOperand(inst->getOperands() + 1, newOperand1);
        }
    }

    void emitPerMemberDebugValue(IRBuilder& builder, IRInst* debugVar, IRInst* value)
    {
        auto valueType = as<IRType>(unwrapAttributedType(value->getDataType()));
        if (auto structType = as<IRStructType>(valueType))
        {
            for (auto field : structType->getFields())
            {
                auto fieldDebugVar = builder.emitFieldAddress(debugVar, field->getKey());
                auto fieldValue =
                    builder.emitFieldExtract(field->getFieldType(), value, field->getKey());
                emitPerMemberDebugValue(builder, fieldDebugVar, fieldValue);
            }
            return;
        }

        auto debugValue = builder.emitDebugValue(debugVar, value);
        addToWorkList(debugValue);
    }

    void processDebugValue(IRDebugValue* inst)
    {
        auto valueType = as<IRType>(unwrapAttributedType(inst->getValue()->getDataType()));
        if (as<IRStructType>(valueType))
        {
            // Decompose the struct into per-member DebugValue updates to help
            // shader debuggers resolve the struct value.
            IRBuilder builder(inst);
            builder.setInsertBefore(inst);
            emitPerMemberDebugValue(builder, inst->getDebugVar(), inst->getValue());
            inst->removeAndDeallocate();
            return;
        }

        // Keep the DebugValue only when its value is representable as an OpDebugValue operand: a
        // plain data value, or a leaf opaque handle (texture/sampler). A combined texture-sampler
        // is an OpTypeSampledImage value, which SPIR-V does not permit as an OpDebugValue operand,
        // so drop it — the variable is left without a current location rather than binding a
        // forbidden value.
        bool representable = valueType && isSimpleDataType(valueType);
        if (auto textureType = as<IRTextureTypeBase>(valueType))
            representable = !textureType->isCombined();
        else if (as<IRSamplerStateTypeBase>(valueType))
            representable = true;
        if (!representable)
            inst->removeAndDeallocate();
    }

    List<IRInst*> m_instsToRemove;
    OrderedHashSet<IRInst*> m_sizedBufferToUnsizedBufferInsts;
    void processWorkList()
    {
        while (workList.getCount() != 0)
        {
            IRInst* inst = workList.getLast();
            workList.removeLast();

            // Skip if inst has already been removed.
            if (!inst->parent)
                continue;

            switch (inst->getOp())
            {
            case kIROp_StructField:
                processStructField(as<IRStructField>(inst));
                break;
            case kIROp_GlobalParam:
                processGlobalParam(as<IRGlobalParam>(inst));
                break;
            case kIROp_GlobalVar:
                processGlobalVar(as<IRGlobalVar>(inst));
                break;
            case kIROp_Var:
                processVar(as<IRVar>(inst));
                break;
            case kIROp_Param:
                processParam(as<IRParam>(inst));
                break;
            case kIROp_Call:
                processCall(as<IRCall>(inst));
                break;
            case kIROp_SizedBufferToUnsizedBuffer:
                m_sizedBufferToUnsizedBufferInsts.add(inst);
                break;
            case kIROp_GetElement:
                processGetElement(as<IRGetElement>(inst));
                break;
            case kIROp_GetElementPtr:
                processGetElementPtr(as<IRGetElementPtr>(inst));
                break;
            case kIROp_GetOffsetPtr:
                processGetOffsetPtr(inst);
                break;
            case kIROp_FieldAddress:
                processFieldAddress(as<IRFieldAddress>(inst));
                break;
            case kIROp_FieldExtract:
                processFieldExtract(as<IRFieldExtract>(inst));
                break;
            case kIROp_ImageSubscript:
                processImageSubscript(as<IRImageSubscript>(inst));
                break;
            case kIROp_RWStructuredBufferGetElementPtr:
                processRWStructuredBufferGetElementPtr(
                    cast<IRRWStructuredBufferGetElementPtr>(inst));
                break;
            case kIROp_MeshOutputRef:
                processMeshOutputGetElementPtr(cast<IRMeshOutputRef>(inst));
                break;
            case kIROp_MeshOutputSet:
                processMeshOutputSet(cast<IRMeshOutputSet>(inst));
                break;
            case kIROp_RWStructuredBufferLoad:
            case kIROp_StructuredBufferLoad:
            case kIROp_RWStructuredBufferLoadStatus:
            case kIROp_StructuredBufferLoadStatus:
                processStructuredBufferLoad(inst);
                break;
            case kIROp_RWStructuredBufferStore:
                processRWStructuredBufferStore(inst);
                break;
            case kIROp_NonUniformResourceIndex:
                processNonUniformResourceIndex(inst, NonUniformResourceIndexFloatMode::SPIRV);
                break;
            case kIROp_Loop:
                processLoop(as<IRLoop>(inst));
                break;
            case kIROp_IfElse:
                processIfElse(as<IRIfElse>(inst));
                break;
            case kIROp_Switch:
                processSwitch(as<IRSwitch>(inst));
                break;
            case kIROp_Less:
            case kIROp_Leq:
            case kIROp_Eql:
            case kIROp_Geq:
            case kIROp_Greater:
            case kIROp_Neq:
                processComparison(inst);
                break;
            case kIROp_MakeVectorFromScalar:
            case kIROp_MakeUInt64:
            case kIROp_MakeVector:
            case kIROp_MakeMatrix:
            case kIROp_MakeMatrixFromScalar:
            case kIROp_MatrixReshape:
            case kIROp_MakeArray:
            case kIROp_MakeArrayFromElement:
            case kIROp_MakeStruct:
            case kIROp_MakeTuple:
            case kIROp_MakeTargetTuple:
            case kIROp_MakeResultValue:
            case kIROp_MakeResultError:
            case kIROp_MakeOptionalValue:
            case kIROp_MakeOptionalNone:
                processConstructor(inst);
                break;
            case kIROp_MakeCombinedTextureSamplerFromHandle:
                processMakeCombinedTextureSamplerFromHandle(inst);
                break;
            case kIROp_PtrLit:
                processPtrLit(inst);
                break;
            case kIROp_Abort:
                processAbort(inst);
                break;
            case kIROp_DefaultConstruct:
                processDefaultConstruct(inst);
                break;
            // kIROp_UnconditionalBranch is handled in default case that only
            // adds children inst and not target inst to work list.
            // Branch target should be added to work list via its parent,
            // to avoid cycle when branch target block has branch to the block
            // that's parent of this branch inst.
            case kIROp_SPIRVAsm:
                processSPIRVAsm(as<IRSPIRVAsm>(inst));
                break;
            case kIROp_BitfieldExtract:
            case kIROp_BitfieldInsert:
                processBitFieldOp(inst);
                break;
            case kIROp_CoopMatMapElementIFunc:
                processCoopMatMapElementIFunc(as<IRCoopMatMapElementIFunc>(inst));
                break;

            case kIROp_DebugValue:
                processDebugValue(as<IRDebugValue>(inst));
                break;
            case kIROp_DebugVar:
                if (!isSimpleDataType(as<IRDebugVar>(inst)->getDataType()))
                {
                    inst->removeFromParent();
                    m_instsToRemove.add(inst);
                }
                break;
            case kIROp_Func:
                prepareFunctionControlFlow(as<IRFunc>(inst));
                [[fallthrough]];
            default:
                for (auto child = inst->getLastChild(); child; child = child->getPrevInst())
                {
                    addToWorkList(child);
                }
                break;
            }
        }
    }

    void determineSpirvVersion()
    {
        // Determine minimum spirv version from target request.
        auto targetCaps = m_sharedContext->m_targetProgram->getTargetReq()->getTargetCaps();
        for (const auto& targetAtomSet : targetCaps.getAtomSets())
        {
            for (auto atom : targetAtomSet)
            {
                auto spirvAtom = ((CapabilityName)atom);
                switch (spirvAtom)
                {
                case CapabilityName::_spirv_1_0:
                    m_sharedContext->requireSpirvVersion(0x10000);
                    break;
                case CapabilityName::_spirv_1_1:
                    m_sharedContext->requireSpirvVersion(0x10100);
                    break;
                case CapabilityName::_spirv_1_2:
                    m_sharedContext->requireSpirvVersion(0x10200);
                    break;
                case CapabilityName::_spirv_1_3:
                    m_sharedContext->requireSpirvVersion(0x10300);
                    break;
                case CapabilityName::_spirv_1_4:
                    m_sharedContext->requireSpirvVersion(0x10400);
                    break;
                case CapabilityName::_spirv_1_5:
                    m_sharedContext->requireSpirvVersion(0x10500);
                    break;
                case CapabilityName::_spirv_1_6:
                    m_sharedContext->requireSpirvVersion(0x10600);
                    break;
                case CapabilityName::SPV_EXT_demote_to_helper_invocation:
                    m_sharedContext->m_useDemoteToHelperInvocationExtension = true;
                    break;
                default:
                    break;
                }
            }
        }

        // Scan through the entry points and find the max version required.
        auto processInst = [&](IRInst* globalInst)
        {
            switch (globalInst->getOp())
            {
            case kIROp_CoopVectorType:
            case kIROp_CoopMatrixType:
                m_sharedContext->m_memoryModel = SpvMemoryModelVulkan;
                break;
            }

            for (auto decor : globalInst->getDecorations())
            {
                switch (decor->getOp())
                {
                case kIROp_RequireCapabilityAtomDecoration:
                    {
                        auto atomDecor = as<IRRequireCapabilityAtomDecoration>(decor);
                        switch (atomDecor->getAtom())
                        {
                        case CapabilityName::_spirv_1_3:
                            m_sharedContext->requireSpirvVersion(0X10300);
                            break;
                        case CapabilityName::_spirv_1_4:
                            m_sharedContext->requireSpirvVersion(0X10400);
                            break;
                        case CapabilityName::_spirv_1_5:
                            m_sharedContext->requireSpirvVersion(0X10500);
                            break;
                        case CapabilityName::_spirv_1_6:
                            m_sharedContext->requireSpirvVersion(0X10600);
                            break;
                        }
                        break;
                    }
                }
            }
        };

        processInst(m_module->getModuleInst());
        for (auto globalInst : m_module->getGlobalInsts())
        {
            processInst(globalInst);
        }

        if (targetCaps.implies(CapabilityAtom::SPV_KHR_vulkan_memory_model))
        {
            m_sharedContext->m_memoryModel = SpvMemoryModelVulkan;
        }

        if (targetCaps.implies(CapabilityAtom::SPV_KHR_variable_pointers))
        {
            m_sharedContext->m_needVariablePointer = true;
        }

        if (m_sharedContext->m_spvVersion < 0x10300)
        {
            // Direct SPIRV backend does not support generating SPIRV before 1.3,
            // we will issue an error message here.
            m_sharedContext->m_sink->diagnose(Diagnostics::SpirvVersionNotSupported{});
        }
    }

    struct SpirvAddressSpaceAssigner : InitialAddressSpaceAssigner
    {
        virtual bool tryAssignAddressSpace(IRInst* inst, AddressSpace& outAddressSpace) override
        {
            SLANG_UNUSED(inst);
            // Don't assign address space to additional insts, since we should have
            // already assigned address space to them in earlier stages of legalization.
            outAddressSpace = AddressSpace::Generic;
            return false;
        }

        virtual AddressSpace getAddressSpaceFromVarType(IRInst* type) override
        {
            if (auto ptrType = as<IRPtrTypeBase>(type))
            {
                if (ptrType->hasAddressSpace())
                    return ptrType->getAddressSpace();
            }
            return AddressSpace::Generic;
        }

        virtual AddressSpace getLeafInstAddressSpace(IRInst* inst) override
        {
            // Don't assign address space to additional insts, since we should have
            // already assigned address space to them in earlier stages of legalization.
            auto type = inst->getDataType();
            for (;;)
            {
                auto newType = (IRType*)unwrapAttributedType(type);
                newType = unwrapArray(newType);
                if (newType == type)
                    break;
                type = newType;
            }
            if (!type)
                return AddressSpace::Generic;
            return getAddressSpaceFromVarType(type);
        }
    };

    void propagateAddressAlignment()
    {
        // Work list of load/store insts to add Aligned attribute to.
        List<IRInst*> loadStoreInsts;

        for (auto globalInst : m_module->getGlobalInsts())
        {
            auto func = as<IRFunc>(globalInst);
            if (!func)
                continue;
            for (auto block : func->getBlocks())
            {
                for (auto inst : block->getChildren())
                {
                    switch (inst->getOp())
                    {
                    case kIROp_GetElementPtr:
                    case kIROp_FieldAddress:
                        {
                            auto base = inst->getOperand(0);
                            auto ptrType = as<IRPtrTypeBase>(base->getDataType());
                            if (!ptrType)
                                break;
                            // Propagate address alignment if possible.
                            auto alignDecor = base->findDecoration<IRAlignedAddressDecoration>();
                            if (!alignDecor)
                                break;
                            auto valueType = ptrType->getValueType();
                            auto layout = valueType->findDecoration<IRSizeAndAlignmentDecoration>();
                            if (!layout)
                                break;
                            auto alignment = getIntVal(alignDecor->getAlignment());
                            if (inst->getOp() == kIROp_GetElementPtr)
                            {
                                if (alignment >= layout->getAlignment())
                                {
                                    IRBuilder builder(inst);
                                    builder.addAlignedAddressDecoration(
                                        inst,
                                        alignDecor->getAlignment());
                                }
                            }
                            else
                            {
                                IRTypeLayoutRuleName layoutRuleName = layout->getLayoutName();
                                auto field = findStructField(
                                    valueType,
                                    (IRStructKey*)as<IRFieldAddress>(inst)->getField());
                                if (!field)
                                    break;
                                IRIntegerValue offset = 0;
                                if (getOffset(
                                        m_sharedContext->m_targetRequest,
                                        IRTypeLayoutRules::get(layoutRuleName),
                                        field,
                                        &offset) != SLANG_OK)
                                    break;
                                if (offset % alignment == 0)
                                {
                                    IRBuilder builder(inst);
                                    builder.addAlignedAddressDecoration(
                                        inst,
                                        alignDecor->getAlignment());
                                }
                            }
                        }
                        break;
                    case kIROp_Load:
                    case kIROp_Store:
                        {
                            if (inst->findAttr<IRAlignedAttr>())
                                break;
                            loadStoreInsts.add(inst);
                        }
                        break;
                    }
                }
            }
        }

        // Process the work list.
        // If load/store doesn't have Aligned attribute, and the ptr has
        // a IRAlignedAddress decoration, we should create a load/store
        // with a Aligned attribute.
        for (auto inst : loadStoreInsts)
        {

            if (auto load = as<IRLoad>(inst))
            {
                auto ptr = load->getPtr();
                if (auto decor = ptr->findDecoration<IRAlignedAddressDecoration>())
                {
                    IRBuilder builder(inst);
                    builder.setInsertBefore(inst);
                    auto newLoad =
                        builder.emitLoad(load->getFullType(), ptr, decor->getAlignment());
                    load->replaceUsesWith(newLoad);
                    load->removeAndDeallocate();
                }
            }
            else if (auto store = as<IRStore>(inst))
            {
                auto ptr = store->getPtr();
                if (auto decor = ptr->findDecoration<IRAlignedAddressDecoration>())
                {
                    IRBuilder builder(inst);
                    builder.setInsertBefore(inst);
                    builder.emitStore(ptr, store->getVal(), decor->getAlignment());
                    store->removeAndDeallocate();
                }
            }
        }
    }

    // Recursively looks for member structs that have the Block / BufferBlock
    // decoration.
    void findEmbeddedBlockStructs(IRType* type, HashSet<IRStructType*>& embeddedBlockStructs)
    {
        if (auto structType = as<IRStructType>(type))
        {
            if (structType->findDecorationImpl(kIROp_SPIRVBlockDecoration) ||
                structType->findDecorationImpl(kIROp_SPIRVBufferBlockDecoration))
            {
                embeddedBlockStructs.add(structType);
            }
            for (auto field : structType->getFields())
                findEmbeddedBlockStructs(field->getFieldType(), embeddedBlockStructs);
        }
        else if (auto arrayType = as<IRArrayType>(type))
        {
            findEmbeddedBlockStructs(arrayType->getElementType(), embeddedBlockStructs);
        }
    }

    void legalizeStructBlocks()
    {
        // SPIRV does not allow using a struct with a block declaration as a field
        // of another struct. Only top-level usage (e.g., global parameter blocks) should
        // have the block decoration. If a struct is used both as a field and as a block,
        // we must move the top-level usage to a wrapper struct, and move the block
        // decoration to the wrapper struct.

        HashSet<IRStructType*> embeddedBlockStructs;
        List<IRGlobalParam*> structGlobalParams;

        for (auto globalInst : m_module->getGlobalInsts())
        {
            if (auto outerStruct = as<IRStructType>(globalInst))
            {
                // This search needs to be done recursively in order to find
                // structs nested deeper than one layer.
                for (auto field : outerStruct->getFields())
                    findEmbeddedBlockStructs(field->getFieldType(), embeddedBlockStructs);
            }
            else if (auto globalParam = as<IRGlobalParam>(globalInst))
            {
                if (auto ptrType = as<IRPtrTypeBase>(globalParam->getDataType()))
                {
                    if (as<IRStructType>(ptrType->getValueType()))
                    {
                        structGlobalParams.add(globalParam);
                    }
                }
            }
        }

        for (auto globalParam : structGlobalParams)
        {
            auto ptrType = as<IRPtrTypeBase>(globalParam->getDataType());
            auto structType = as<IRStructType>(ptrType->getValueType());

            if (!embeddedBlockStructs.contains(structType))
                continue;

            // Create a wrapper struct type
            IRBuilder builder(globalParam);
            builder.setInsertBefore(globalParam);

            auto wrapperStruct = builder.createStructType();
            auto key = builder.createStructKey();
            builder.createStructField(wrapperStruct, key, structType);

            // Copy the block decoration from the inner struct to the wrapper
            if (structType->findDecorationImpl(kIROp_SPIRVBlockDecoration))
            {
                builder.addDecorationIfNotExist(wrapperStruct, kIROp_SPIRVBlockDecoration);
            }
            if (structType->findDecorationImpl(kIROp_SPIRVBufferBlockDecoration))
            {
                builder.addDecorationIfNotExist(wrapperStruct, kIROp_SPIRVBufferBlockDecoration);
            }

            // Update the global param's type to use the wrapper struct
            auto newPtrType = builder.getPtrType(wrapperStruct, ptrType);
            globalParam->setFullType(newPtrType);

            // Traverse all uses of the global param and insert a FieldAddress to access the
            // inner struct
            traverseUses(
                globalParam,
                [&](IRUse* use)
                {
                    builder.setInsertBefore(use->getUser());
                    auto addr = builder.emitFieldAddress(
                        builder.getPtrType(structType, ptrType),
                        globalParam,
                        key);
                    use->set(addr);
                });
        }

        // Remove block/buffer block decorations from all embedded block structs
        for (auto structType : embeddedBlockStructs)
        {
            if (auto blockDecor = structType->findDecorationImpl(kIROp_SPIRVBlockDecoration))
            {
                blockDecor->removeAndDeallocate();
            }
            if (auto bufferBlockDecor =
                    structType->findDecorationImpl(kIROp_SPIRVBufferBlockDecoration))
            {
                bufferBlockDecor->removeAndDeallocate();
            }
        }
    }

    void processModule()
    {
        determineSpirvVersion();

        // Process global params before anything else, so we don't generate inefficient
        // array marhalling code for array-typed global params.
        for (auto globalInst : m_module->getGlobalInsts())
        {
            if (auto globalParam = as<IRGlobalParam>(globalInst))
            {
                processGlobalParam(globalParam);
            }
            else
            {
                addToWorkList(globalInst);
            }
        }
        processWorkList();

        for (auto inst : m_instsToRemove)
            inst->removeAndDeallocate();

        wrapRemainingConstantBufferElementTypes();

        // Now that every constant-buffer element is a block struct, rewrite descriptor-heap
        // `ConstantBuffer<T>` loads to the untyped-Uniform pointer flavor along one canonical
        // path.
        processConstantBufferDescriptorHeapLoads();
        // Drain the work list a second time: the rewrite above requeues each load's derived
        // field/element-address pointers so they pick up the untyped-Uniform flavor, and those
        // are produced after the first `processWorkList()` drain has already finished.
        processWorkList();

        // Translate types.
        List<IRType*> instsToProcess;
        List<IRInst*> textureFootprintTypes;

        for (auto globalInst : m_module->getGlobalInsts())
        {
            if (auto t = as<IRHLSLStructuredBufferTypeBase>(globalInst))
            {
                instsToProcess.add(t);
            }
            else if (auto constantBufferType = as<IRConstantBufferType>(globalInst))
            {
                if (constantBufferType->hasUses())
                    instsToProcess.add(constantBufferType);
            }
            else if (globalInst->getOp() == kIROp_TextureFootprintType)
            {
                textureFootprintTypes.add(globalInst);
            }
        }
        for (auto t : instsToProcess)
        {
            IRBuilder builder(t);

            builder.setInsertBefore(t);
            if (auto structuredBufferType = as<IRHLSLStructuredBufferTypeBase>(t))
            {
                auto lowered = lowerStructuredBufferType(structuredBufferType);

                AccessQualifier accessQualifier = AccessQualifier::ReadWrite;
                if (as<IRHLSLStructuredBufferType>(t) || as<IRHLSLUnsizedStructuredBufferType>(t))
                    accessQualifier = AccessQualifier::Immutable;

                t->replaceUsesWith(builder.getPtrType(
                    lowered.structType,
                    accessQualifier,
                    getStorageBufferAddressSpace(),
                    structuredBufferType->getDataLayout()));
            }
            else if (auto constantBufferType = as<IRConstantBufferType>(t))
            {
                auto elementType = constantBufferType->getElementType();
                SLANG_ASSERT(as<IRStructType>(elementType));
                builder.addDecorationIfNotExist(elementType, kIROp_SPIRVBlockDecoration);
                auto dataLayout = constantBufferType->getDataLayout();
                if (!dataLayout)
                    dataLayout = builder.getDefaultBufferLayoutType();
                t->replaceUsesWith(builder.getPtrType(
                    elementType,
                    AccessQualifier::Immutable,
                    AddressSpace::Uniform,
                    dataLayout));
            }
        }
        for (auto t : textureFootprintTypes)
        {
            auto lowered = lowerTextureFootprintType(t);
            IRBuilder builder(t);
            builder.setInsertBefore(t);
            t->replaceUsesWith(lowered);
        }

        // Type lowering has now given each view the same physical pointer type as its source.
        // Remove the conversion only at this boundary, after logical type specialization.
        for (auto inst : m_sizedBufferToUnsizedBufferInsts)
        {
            // Legalization can delete a recorded conversion, e.g. after an abort.
            if (!inst->parent)
                continue;

            auto buffer = inst->getOperand(0);
            SLANG_RELEASE_ASSERT(inst->getDataType() == buffer->getDataType());
            inst->replaceUsesWith(buffer);
            inst->removeAndDeallocate();
        }

        // If older than spirv 1.4, we need more legalization steps due to lack of opcodes.
        if (!m_sharedContext->isSpirv14OrLater())
        {
            // Legalize OpSelect returning non-vector-composites.
            if (m_codeGenContext->getRequiredLoweringPassSet().nonVectorCompositeSelect)
                legalizeNonVectorCompositeSelect(m_module);

            // Lower OpCopyLogical to element-wise stores.
            // Note that it is important to run this pass before processing functions, since we may
            // introduce new loops that needs to be legalized.
            lowerCopyLogical(m_module);
        }

        for (auto globalInst : m_module->getGlobalInsts())
        {
            if (auto func = as<IRFunc>(globalInst))
            {
                if (auto entryPointDecor = func->findDecoration<IREntryPointDecoration>())
                {
                    legalizeSPIRVEntryPoint(func, entryPointDecor);
                }
                // SPIRV requires a dominator block to appear before dominated blocks.
                // After legalizing the control flow, we need to sort our blocks to ensure this
                // is true.
                sortBlocksInFunc(func);
            }
        }

        GlobalInstInliningContext().inlineGlobalValuesAndRemoveIfUnused(m_module);

        // Some legalization processing may change the function parameter types,
        // so we need to update the function types to match that.
        updateFunctionTypes();

        // Look for structs that are both used as fields and marked with Block
        // decorations, and move the Block decoration to a wrapper struct.
        legalizeStructBlocks();

        // Inline all pack/unpack storage type functions generated during buffer element
        // lowering pass.
        performForceInlining(m_module);

        // Phase 2 of NonUniform propagation (defined in
        // slang-ir-float-non-uniform-resource-index.cpp). Must run here, as the final
        // legalize step: it decorates the emit-shape access chains / loads / field
        // accesses / image subscripts produced by the rewrites above (getElementPtr,
        // buffer-to-pointer lowering, legalizeStructBlocks, force-inlining).
        propagateNonUniformDecorations(m_module);

        // The above step may produce empty struct types, so we need to lower them out of
        // existence.
        legalizeEmptyTypes(m_module, m_sharedContext->m_targetProgram, m_sink);

        // Propagate alignment hints on address instructions.
        propagateAddressAlignment();

        // Specalize address space for all pointers.
        SpirvAddressSpaceAssigner addressSpaceAssigner;
        specializeAddressSpace(m_module, &addressSpaceAssigner, m_sink);

        // For SPIR-V, we don't skip this validation, because we might then be generating
        // invalid SPIR-V.
        bool skipFuncParamValidation = false;
        validateAtomicOperations(skipFuncParamValidation, m_sink, m_module->getModuleInst());
    }

    void updateFunctionTypes()
    {
        IRBuilder builder(m_module);
        for (auto globalInst : m_module->getGlobalInsts())
        {
            auto func = as<IRFunc>(globalInst);
            if (!func)
                continue;
            auto firstBlock = func->getFirstBlock();
            if (!firstBlock)
                continue;

            builder.setInsertBefore(func);
            auto type = func->getDataType();
            auto oldFuncType = as<IRFuncType>(type);
            auto resultType = oldFuncType->getResultType();
            List<IRType*> newOperands;
            for (auto block : func->getBlocks())
            {
                for (auto inst : block->getChildren())
                {
                    if (auto retInst = as<IRReturn>(inst))
                    {
                        resultType = retInst->getVal()->getFullType();
                        break;
                    }
                }
            }
            for (auto param : firstBlock->getParams())
            {
                newOperands.add(param->getDataType());
            }
            bool changed = resultType != oldFuncType->getResultType();
            if (!changed)
            {
                for (UInt i = 0; i < oldFuncType->getParamCount(); i++)
                {
                    if (oldFuncType->getParamType(i) != newOperands[i])
                    {
                        changed = true;
                        break;
                    }
                }
            }
            if (changed)
            {
                builder.setInsertBefore(func);
                auto newFuncType = builder.getFuncType(newOperands, resultType);
                func->setFullType(newFuncType);
            }
        }
    }
};

SpvSnippet* SPIRVEmitSharedContext::getParsedSpvSnippet(IRTargetIntrinsicDecoration* intrinsic)
{
    RefPtr<SpvSnippet> snippet;
    if (m_parsedSpvSnippets.tryGetValue(intrinsic, snippet))
    {
        return snippet.Ptr();
    }
    snippet =
        SpvSnippet::parse(*m_grammarInfo, intrinsic->getDefinition(), intrinsic->sourceLoc, m_sink);
    m_parsedSpvSnippets[intrinsic] = snippet;
    return snippet;
}

void legalizeSPIRV(
    SPIRVEmitSharedContext* sharedContext,
    IRModule* module,
    CodeGenContext* codeGenContext)
{
    SPIRVLegalizationContext context(
        sharedContext,
        module,
        codeGenContext,
        codeGenContext->getSink());
    context.processModule();
}

void simplifyIRForSpirvLegalization(TargetProgram* target, DiagnosticSink* sink, IRModule* module)
{
    bool changed = true;
    const int kMaxIterations = 8;
    const int kMaxFuncIterations = 16;
    int iterationCounter = 0;

    while (changed && iterationCounter < kMaxIterations)
    {
        if (sink && sink->getErrorCount())
            break;

        changed = false;

        changed |= applySparseConditionalConstantPropagationForGlobalScope(module, target, sink);
        changed |= peepholeOptimizeGlobalScope(target, module);

        for (auto inst : module->getGlobalInsts())
        {
            auto func = as<IRGlobalValueWithCode>(inst);
            if (!func)
                continue;
            bool funcChanged = true;
            int funcIterationCount = 0;
            while (funcChanged && funcIterationCount < kMaxFuncIterations)
            {
                funcChanged = false;
                funcChanged |= applySparseConditionalConstantPropagation(func, target, sink);
                funcChanged |= peepholeOptimize(target, func);
                funcChanged |= removeRedundancyInFunc(func, false);
                CFGSimplificationOptions options;
                options.removeTrivialSingleIterationLoops = true;
                options.removeSideEffectFreeLoops = false;
                funcChanged |= simplifyCFG(func, options);
                eliminateDeadCode(func);
            }
        }
    }
}

static bool isRasterOrderedResource(IRInst* inst)
{
    if (auto memoryQualifierDecoration = inst->findDecoration<IRMemoryQualifierSetDecoration>())
    {
        if (memoryQualifierDecoration->getMemoryQualifierBit() &
            MemoryQualifierSetModifier::Flags::kRasterizerOrdered)
            return true;
    }
    auto type = inst->getDataType();
    for (;;)
    {
        if (auto ptrType = as<IRPtrTypeBase>(type))
        {
            type = ptrType->getValueType();
            continue;
        }
        if (auto arrayType = as<IRArrayTypeBase>(type))
        {
            type = arrayType->getElementType();
            continue;
        }
        break;
    }
    if (auto textureType = as<IRTextureTypeBase>(type))
    {
        if (textureType->getAccess() == SLANG_RESOURCE_ACCESS_RASTER_ORDERED)
            return true;
    }
    return false;
}

static bool hasExplicitInterlockInst(IRFunc* func)
{
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            if (inst->getOp() == kIROp_BeginFragmentShaderInterlock)
                return true;
        }
    }
    return false;
}

void insertFragmentShaderInterlock(SPIRVEmitSharedContext* context, IRModule* module)
{
    HashSet<IRFunc*> fragmentShaders;
    for (auto& [inst, entryPoints] : context->m_referencingEntryPoints)
    {
        if (isRasterOrderedResource(inst))
        {
            for (auto entryPoint : entryPoints)
            {
                auto entryPointDecor = entryPoint->findDecoration<IREntryPointDecoration>();
                if (!entryPointDecor)
                    continue;

                if (entryPointDecor->getProfile().getStage() == Stage::Fragment)
                {
                    fragmentShaders.add(entryPoint);
                }
            }
        }
    }

    IRBuilder builder(module);
    for (auto entryPoint : fragmentShaders)
    {
        if (hasExplicitInterlockInst(entryPoint))
            continue;
        auto firstBlock = entryPoint->getFirstBlock();
        if (!firstBlock)
            continue;
        builder.setInsertBefore(firstBlock->getFirstOrdinaryInst());
        builder.emitBeginFragmentShaderInterlock();
        for (auto block : entryPoint->getBlocks())
        {
            if (auto inst = block->getTerminator())
            {
                if (inst->getOp() == kIROp_Return ||
                    !context->isSpirv16OrLater() && inst->getOp() == kIROp_Discard)
                {
                    builder.setInsertBefore(inst);
                    builder.emitEndFragmentShaderInterlock();
                }
            }
        }
    }
}

// For SPIRV versions that emit discard as OpKill (a terminator), we need to
// handle unreachable code after discard. Since OpKill terminates execution,
// any code after it is unreachable. We replace the block's terminator with
// unreachable and remove intermediate instructions.
//
// This applies when shouldEmitDiscardAsDemote() returns false, meaning:
// - SPIRV version is < 1.6 AND
// - The SPV_EXT_demote_to_helper_invocation extension is not being used
//
// In these cases, discard becomes OpKill which is a terminator instruction.
// For SPIRV 1.6+ or with the demote extension, discard becomes
// OpDemoteToHelperInvocation which is NOT a terminator, so code can continue.
static void removeUnreachableCodeAfterDiscardForOpKill(
    SPIRVEmitSharedContext* context,
    IRModule* module)
{
    // If discard will be emitted as OpDemoteToHelperInvocation (not a terminator),
    // we don't need to remove code after it
    if (context->shouldEmitDiscardAsDemote())
        return;

    IRBuilder builder(module);

    for (auto globalInst : module->getGlobalInsts())
    {
        if (auto func = as<IRGlobalValueWithCode>(globalInst))
        {
            for (auto block : func->getBlocks())
            {
                // Find if there's a discard in this block
                IRInst* discardInst = nullptr;
                for (auto inst : block->getOrdinaryInsts())
                {
                    if (inst->getOp() == kIROp_Discard)
                    {
                        discardInst = inst;
                        break;
                    }
                }

                if (!discardInst)
                    continue;

                // Remove the original terminator even when it immediately follows discard.
                // A branch after OpKill is never emitted, so retaining it in the IR would give
                // successor phi nodes an incoming value from a block that cannot reach them.
                List<IRInst*> toRemove;
                bool foundDiscard = false;
                for (auto inst : block->getOrdinaryInsts())
                {
                    if (foundDiscard)
                    {
                        toRemove.add(inst);
                    }
                    else if (inst == discardInst)
                    {
                        foundDiscard = true;
                    }
                }

                // Remove the collected instructions
                for (auto inst : toRemove)
                {
                    inst->removeAndDeallocate();
                }

                // Add unreachable terminator after discard
                builder.setInsertAfter(discardInst);
                builder.emitUnreachable();
            }
        }
    }
}

// Widen a sub-32-bit access-chain index/offset to a 32-bit integer of the same signedness.
// An OpAccessChain / OpPtrAccessChain index is interpreted as signed, so a narrow *unsigned* index
// (e.g. a uint16_t of 40000) reads as negative and addresses out of bounds. Widening to 32 bits
// preserves the value -- emitIntCast then picks OpUConvert (unsigned) or OpSConvert (signed) --
// while indices already 32 bits or wider are left alone, so the 64-bit indexing path (#11967) is
// unaffected. Open: a 32-bit unsigned index with bit 31 set has the same hazard and needs 64-bit
// widening (a wide-index-capability follow-up); it is unreachable for logical-pointer arrays.
static void widenNarrowAccessChainIndex(
    IRInst* accessChainInst,
    UInt indexOperand,
    TargetRequest* targetReq)
{
    IRInst* index = accessChainInst->getOperand(indexOperand);
    IRType* indexType = index->getDataType();
    // These ops carry an integer index/offset by construction; the non-integral guard is defensive
    // and simply leaves an unexpected operand unchanged rather than asserting during codegen.
    if (!indexType || !isIntegralType(indexType))
        return;
    const IntInfo info = getIntTypeInfo(targetReq, indexType);
    if (info.width >= 32)
        return;
    IRBuilder builder(accessChainInst);
    builder.setInsertBefore(accessChainInst);
    IRType* widenedType = info.isSigned ? static_cast<IRType*>(builder.getIntType())
                                        : static_cast<IRType*>(builder.getUIntType());
    auto widened = builder.emitCast(widenedType, index);
    // propagateNonUniformDecorations runs before this sweep and marks a bindless index operand
    // with IRSPIRVNonUniformResourceDecoration; it does not look through the cast we insert here,
    // so we carry that marker onto the widened value to preserve the non-uniform invariant (the
    // resulting descriptor pointer's NonUniform requirement, VUID-RuntimeSpirv-None-10148,
    // depends on it).
    if (index->findDecoration<IRSPIRVNonUniformResourceDecoration>())
        builder.addSPIRVNonUniformResourceDecoration(widened);
    builder.replaceOperand(accessChainInst->getOperands() + indexOperand, widened);
}

// Enforce the invariant that no OpAccessChain / OpPtrAccessChain is emitted with a sub-32-bit index
// (see widenNarrowAccessChainIndex). All four access-chain-forming ops carry the index/offset as
// operand 1 ({base, index} / {base, offset}). This op list tracks the emitters that forward that
// operand into an access chain -- emitGetElementPtr, emitStructuredBufferGetElementPtr,
// emitMeshOutputRef, and emitGetOffsetPtr in slang-emit-spirv.cpp -- and must stay in sync with
// them.
static void widenNarrowAccessChainIndices(IRModule* module, TargetRequest* targetReq)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        auto code = as<IRGlobalValueWithCode>(globalInst);
        if (!code)
            continue;
        for (auto block : code->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                switch (inst->getOp())
                {
                case kIROp_GetElementPtr:
                case kIROp_RWStructuredBufferGetElementPtr:
                case kIROp_MeshOutputRef:
                case kIROp_GetOffsetPtr:
                    widenNarrowAccessChainIndex(inst, 1, targetReq);
                    break;
                default:
                    break;
                }
            }
        }
    }
}

/// Returns true if SPIR-V can express `debugDeclare` as an OpDebugDeclare, whose variable operand
/// must be an OpVariable or an OpFunctionParameter that holds the whole debug variable. An
/// OpDebugDeclare cannot name a part of that storage: its Indexes operand selects a part of the
/// debug variable, not a part of the storage. Consider `bump(s.b)` with
/// `void bump(inout float4 q)` inlined: the declaration of `q` names the `b` field of `s`, so it
/// is not expressible, and neither is one that names a storage-buffer element.
static bool isDebugDeclareExpressibleInSPIRV(IRDebugDeclare* debugDeclare)
{
    auto address = debugDeclare->getAddress();
    if (auto param = as<IRParam>(address))
    {
        auto func = getParentFunc(debugDeclare);
        return func && param->getParent() == func->getFirstBlock() &&
               as<IRPtrTypeBase>(param->getDataType());
    }
    return as<IRVar>(address) != nullptr;
}

/// Return true if `globalParam` was legalized into a `PushConstant` variable, which is how the
/// SPIR-V emitter decides its storage class.
static bool isPushConstantGlobalForSPIRV(IRInst* globalParam)
{
    auto ptrType = as<IRPtrTypeBase>(globalParam->getDataType());
    return ptrType && ptrType->getAddressSpace() == AddressSpace::PushConstant;
}

void legalizeIRForSPIRV(
    SPIRVEmitSharedContext* context,
    IRModule* module,
    const List<IRFunc*>& entryPoints,
    CodeGenContext* codeGenContext)
{
    SLANG_UNUSED(entryPoints);
    legalizeSPIRV(context, module, codeGenContext);
    simplifyIRForSpirvLegalization(context->m_targetProgram, codeGenContext->getSink(), module);

    // Widen any sub-32-bit access-chain index to 32 bits now that every producer -- including the
    // simplifier's redundancy removal, which can rematerialize a GetElementPtr from a narrow index
    // -- has run, so no OpAccessChain / OpPtrAccessChain is emitted with a signedness-ambiguous
    // sub-32-bit index.
    widenNarrowAccessChainIndices(module, context->m_targetProgram->getTargetReq());

    // Remove unreachable code after discard for SPIRV versions that emit OpKill.
    // This is necessary because OpKill is a terminator and cannot have instructions
    // after it in the same block. This only applies when targeting SPIRV < 1.6
    // without the SPV_EXT_demote_to_helper_invocation extension.
    removeUnreachableCodeAfterDiscardForOpKill(context, module);

    // The emitter translates each remaining `DebugDeclare` into an OpDebugDeclare and gives a
    // declared variable no backing variable. No later step removes a local variable or a
    // parameter, so a declaration that is expressible here is expressible at emission.
    resolveDebugDeclares(module, isDebugDeclareExpressibleInSPIRV);

    // Run DCE to clean up any values that became unused after removing unreachable code
    eliminateDeadCode(module);

    // An undefined opaque handle that is still present would be emitted as an `OpUndef` that
    // Vulkan forbids (VUID-StandaloneSpirv-OpUndef-12464), so we report it instead.
    diagnoseUndefinedOpaqueHandles(module, codeGenContext->getSink());

    // `OpSpecConstant` takes its default value as a literal, so we report a default value that
    // the simplification above did not fold to one.
    checkSpecializationConstantDefaultValues(module, codeGenContext->getSink());

    buildEntryPointReferenceGraph(context->m_referencingEntryPoints, module);

    // `m_referencingEntryPoints` records which globals each entry point's call tree uses, which is
    // the static use that Vulkan limits to one push-constant block per entry point. We count blocks
    // here, after the last dead-code elimination that can remove a block's only use.
    checkForMultiplePushConstantBlocksPerEntryPoint(
        module,
        context->m_referencingEntryPoints,
        isPushConstantGlobalForSPIRV,
        codeGenContext->getSink());

    insertFragmentShaderInterlock(context, module);
}

} // namespace Slang
