#include "slang-ir-simplify-for-emit.h"

#include "slang-ir-explicit-ownership.h"
#include "slang-ir-inst-pass-base.h"
#include "slang/ir/slang-ir-util.h"

namespace Slang
{

bool isCPUTarget(TargetRequest* targetReq);
bool isCUDATarget(TargetRequest* targetReq);

struct SimplifyForEmitContext : public InstPassBase
{
    SimplifyForEmitContext(IRModule* inModule, TargetRequest* inTargetReq)
        : InstPassBase(inModule)
        , targetReq(inTargetReq)
        , followUpWorkList(inModule)
        , followUpWorkListSet(inModule)
    {
    }

    TargetRequest* targetReq;
    InstWorkList followUpWorkList;
    InstHashSet followUpWorkListSet;
    ExplicitOwnershipContext ownershipContext;

    void addToFollowUpWorkList(IRInst* inst)
    {
        if (followUpWorkListSet.add(inst))
            followUpWorkList.add(inst);
    }

    void processMakeStruct(IRInst* makeStruct)
    {
        auto structType = as<IRStructType>(makeStruct->getDataType());
        if (!structType)
            return;
        for (auto use = makeStruct->firstUse; use;)
        {
            auto nextUse = use->nextUse;
            auto user = use->getUser();
            if (auto store = as<IRStore>(user))
            {
                IRBuilder builder(module);
                builder.setInsertBefore(user);
                UInt i = 0;
                for (auto field : structType->getFields())
                {
                    auto fieldAddr = builder.emitFieldAddress(
                        builder.getPtrType(field->getFieldType()),
                        store->getPtr(),
                        field->getKey());
                    builder.emitStore(fieldAddr, makeStruct->getOperand(i));
                    addToFollowUpWorkList(makeStruct->getOperand(i));
                    i++;
                }
                store->removeAndDeallocate();
            }
            use = nextUse;
        }
        if (!makeStruct->hasUses())
            makeStruct->removeAndDeallocate();
    }

    void processMakeArray(IRInst* makeArray)
    {
        auto arrayType = as<IRArrayType>(makeArray->getDataType());
        if (!arrayType)
            return;

        for (auto use = makeArray->firstUse; use;)
        {
            auto nextUse = use->nextUse;
            auto user = use->getUser();
            if (auto store = as<IRStore>(user))
            {
                IRBuilder builder(module);
                builder.setInsertBefore(user);
                for (UInt i = 0; i < makeArray->getOperandCount(); i++)
                {
                    auto elementAddr = builder.emitElementAddress(
                        store->getPtr(),
                        builder.getIntValue(builder.getIntType(), (IRIntegerValue)i));
                    builder.emitStore(elementAddr, makeArray->getOperand(i));
                    addToFollowUpWorkList(makeArray->getOperand(i));
                }
                store->removeAndDeallocate();
            }
            use = nextUse;
        }
        if (!makeArray->hasUses())
            makeArray->removeAndDeallocate();
    }

    void processMakeArrayFromElement(IRInst* makeArray)
    {
        auto arrayType = as<IRArrayType>(makeArray->getDataType());
        if (!arrayType)
            return;
        auto arraySize = as<IRIntLit>(arrayType->getElementCount());
        if (!arraySize)
            return;

        for (auto use = makeArray->firstUse; use;)
        {
            auto nextUse = use->nextUse;
            auto user = use->getUser();
            if (auto store = as<IRStore>(user))
            {
                IRBuilder builder(module);
                builder.setInsertBefore(user);
                for (IRIntegerValue i = 0; i < arraySize->getValue(); i++)
                {
                    auto elementAddr = builder.emitElementAddress(
                        store->getPtr(),
                        builder.getIntValue(builder.getIntType(), i));
                    builder.emitStore(elementAddr, makeArray->getOperand(0));
                    addToFollowUpWorkList(makeArray->getOperand(0));
                }
                store->removeAndDeallocate();
            }
            use = nextUse;
        }
        if (!makeArray->hasUses())
            makeArray->removeAndDeallocate();
    }

    void processLoadUse(IRGlobalValueWithCode* func, IRLoad* load, IRUse* use)
    {
        auto user = use->getUser();
        if (user->getParent() != load->getParent())
            return;
        for (auto inst = load->getNextInst(); inst; inst = inst->getNextInst())
        {
            if (inst == user)
                break;
            if (canInstHaveSideEffectAtAddress(func, inst, load->getPtr()))
                return;
        }

        // If we reach here, it is OK to defer the load at use site.
        IRBuilder builder(module);
        builder.setInsertBefore(user);
        auto newLoad = builder.emitLoad(load->getFullType(), load->getPtr());
        builder.replaceOperand(use, newLoad);
    }

    void processLoad(IRLoad* inst)
    {
        auto func = getParentFunc(inst);
        if (!func)
            return;

        for (auto use = inst->firstUse; use;)
        {
            auto nextUse = use->nextUse;
            processLoadUse(func, inst, use);
            use = nextUse;
        }

        if (!inst->hasUses())
            inst->removeAndDeallocate();
    }

    void processElementExtract(IRInst* inst)
    {
        // An aggregate that holds counted references is released after the last use that
        // `insertExplicitOwnership` saw. A duplicate placed at a later user of the element
        // would read the aggregate after that release, so such an element stays where it is.
        if (holdsCountedReferences(ownershipContext, inst->getOperand(0)->getDataType()))
            return;

        // Create a duplicate for each use site.
        // This is safe because the result value of this inst should never
        // change regardless of where the inst is defined.
        // By creating the duplicates right before use sites, we will enable
        // the emit logic to always fold these insts.
        for (auto use = inst->firstUse; use;)
        {
            auto nextUse = use->nextUse;

            auto user = use->getUser();
            if (user->getPrevInst() == inst)
            {
                use = nextUse;
                continue;
            }

            IRBuilder builder(module);
            builder.setInsertBefore(user);
            List<IRInst*> args;
            for (UInt i = 0; i < inst->getOperandCount(); i++)
                args.add(inst->getOperand(i));
            auto newInst = builder.emitIntrinsicInst(
                inst->getFullType(),
                inst->getOp(),
                inst->getOperandCount(),
                args.getBuffer());
            use->set(newInst);

            use = nextUse;
        }
        if (!inst->hasUses())
            inst->removeAndDeallocate();
    }

    void processVar(IRInst* var)
    {
        // Defer var to its first use, if the use is in the same basic block as the var.
        HashSet<IRInst*> userInSameBlock;
        for (auto use = var->firstUse; use; use = use->nextUse)
            if (use->getUser()->getParent() == var->getParent())
            {
                userInSameBlock.add(use->getUser());
            }
        IRInst* firstUser = nullptr;
        for (auto inst = var->getNextInst(); inst; inst = inst->getNextInst())
        {
            if (userInSameBlock.contains(inst))
            {
                firstUser = inst;
                break;
            }
        }
        if (!firstUser)
            return;
        var->insertBefore(firstUser);
    }

    void processInst(IRInst* inst)
    {
        // We inspect each inst and see if the following simplifications
        // can be applied:
        // 1. If we see `store(addr, MakeArray/Struct)`, we should turn them
        //    into direct stores into each element/field and remove the need
        //    to create a temporary for the `MakeArray/Struct` inst.
        // 2. If we see `load(addr)`, we duplicate the load right at each
        //    use site if it can be determined safe to do so. This allows
        //    emit logic to skip producing a temp var for the loaded result.
        switch (inst->getOp())
        {
        case kIROp_MakeStruct:
            processMakeStruct(inst);
            break;
        case kIROp_MakeArray:
            processMakeArray(inst);
            break;
        case kIROp_MakeArrayFromElement:
            processMakeArrayFromElement(inst);
            break;
        case kIROp_Load:
            processLoad(as<IRLoad>(inst));
            break;
        case kIROp_GetElement:
        case kIROp_FieldExtract:
            processElementExtract(inst);
            break;
        case kIROp_Var:
            processVar(inst);
            break;
        }
    }

    void eliminateCompositeConstruct(IRGlobalValueWithCode* func)
    {
        followUpWorkList.clear();
        followUpWorkListSet.clear();

        for (auto block : func->getBlocks())
        {
            for (auto inst = block->getFirstInst(); inst; inst = inst->getNextInst())
            {
                switch (inst->getOp())
                {
                case kIROp_MakeStruct:
                case kIROp_MakeArray:
                case kIROp_MakeArrayFromElement:
                    addToFollowUpWorkList(inst);
                    break;
                }
            }
        }
        for (Index i = 0; i < followUpWorkList.getCount(); i++)
            processInst(followUpWorkList[i]);
    }

    void deferAndDuplicateLoad(IRGlobalValueWithCode* func)
    {
        followUpWorkList.clear();
        followUpWorkListSet.clear();

        for (auto block : func->getBlocks())
        {
            for (auto inst = block->getFirstInst(); inst; inst = inst->getNextInst())
            {
                switch (inst->getOp())
                {
                case kIROp_Load:
                    addToFollowUpWorkList(inst);
                    break;
                }
            }
        }
        for (Index i = 0; i < followUpWorkList.getCount(); i++)
            processInst(followUpWorkList[i]);
    }

    void deferVarDecl(IRGlobalValueWithCode* func)
    {
        followUpWorkList.clear();
        followUpWorkListSet.clear();

        for (auto block : func->getBlocks())
        {
            for (auto inst = block->getFirstInst(); inst; inst = inst->getNextInst())
            {
                switch (inst->getOp())
                {
                case kIROp_Var:
                    addToFollowUpWorkList(inst);
                    break;
                }
            }
        }
        for (Index i = 0; i < followUpWorkList.getCount(); i++)
            processInst(followUpWorkList[i]);
    }

    void deferAndDuplicateElementExtract(IRGlobalValueWithCode* func)
    {
        followUpWorkList.clear();
        followUpWorkListSet.clear();

        for (auto block = func->getLastBlock(); block; block = block->getPrevBlock())
        {
            for (auto inst = block->getLastChild(); inst; inst = inst->getPrevInst())
            {
                switch (inst->getOp())
                {
                case kIROp_GetElement:
                case kIROp_FieldExtract:
                    addToFollowUpWorkList(inst);
                    break;
                }
            }
        }
        for (Index i = 0; i < followUpWorkList.getCount(); i++)
            processInst(followUpWorkList[i]);
    }

    // Make the two operands of a binary operator the same shape, because the CUDA and C++ preludes
    // do not define the operators that mix a scalar with a vector or a matrix.
    //
    // The core module declares overloads such as `vector<T,N> operator*(vector<T,N>, T)` as a plain
    // `mul` instruction with one scalar operand and one vector operand. HLSL, GLSL, Metal, WGSL and
    // SPIR-V accept that shape, but the preludes only define `Vector<T,N> * Vector<T,N>`. For this
    // example, we splat the scalar with `MakeVectorFromScalar`, so the emitter writes
    // `float3(1, 2, 3) * float3(2)`:
    //
    //     float3 v = float3(1.0, 2.0, 3.0) * 2.0;
    //
    // We process any instruction, so that the same rewrite applies to instructions in a function
    // body and to instructions at module scope.
    void unifyBinaryExprOperands(IRBuilder& builder, IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_Add:
        case kIROp_Sub:
        case kIROp_Mul:
        case kIROp_Div:
        case kIROp_IRem:
        case kIROp_FRem:
        case kIROp_And:
        case kIROp_Or:
        case kIROp_BitAnd:
        case kIROp_BitOr:
        case kIROp_BitXor:
        case kIROp_Leq:
        case kIROp_Less:
        case kIROp_Geq:
        case kIROp_Greater:
        case kIROp_Eql:
        case kIROp_Neq:
            builder.setInsertBefore(inst);
            SLANG_ASSERT(inst->getOperandCount() == 2);
            if (as<IRVectorType>(inst->getDataType()))
            {
                for (UInt a = 0; a < 2; a++)
                {
                    if (as<IRBasicType>(inst->getOperand(a)->getDataType()))
                    {
                        auto v = builder.emitMakeVectorFromScalar(
                            inst->getOperand(1 - a)->getDataType(),
                            inst->getOperand(a));
                        inst->setOperand(a, v);
                    }
                }
            }
            else if (as<IRMatrixType>(inst->getDataType()))
            {
                for (UInt a = 0; a < 2; a++)
                {
                    if (as<IRBasicType>(inst->getOperand(a)->getDataType()))
                    {
                        auto v = builder.emitMakeMatrixFromScalar(
                            inst->getOperand(1 - a)->getDataType(),
                            inst->getOperand(a));
                        inst->setOperand(a, v);
                    }
                }
            }

            break;
        case kIROp_Lsh:
        case kIROp_Rsh:
            // A shift's operands may have different integer types, and its result has the
            // type of the left operand. Consider this example:
            //
            //     int s = -8;
            //     int3 r = s >> uint3(1, 2, 3);
            //
            // The other binary operators splat `s` to the type of the other operand,
            // `uint3`, but that would turn this arithmetic shift into a logical one. We
            // splat each scalar operand to a vector of its own type instead, and rely on
            // the CUDA and C++ preludes for the mixed-type vector shift operators.
            SLANG_ASSERT(inst->getOperandCount() == 2);
            if (auto resultVectorType = as<IRVectorType>(inst->getDataType()))
            {
                builder.setInsertBefore(inst);
                for (UInt a = 0; a < 2; a++)
                {
                    auto operandType = inst->getOperand(a)->getDataType();
                    if (as<IRBasicType>(operandType))
                    {
                        auto splatType =
                            builder.getVectorType(operandType, resultVectorType->getElementCount());
                        inst->setOperand(
                            a,
                            builder.emitMakeVectorFromScalar(splatType, inst->getOperand(a)));
                    }
                }
            }
            break;
        }
    }

    void unifyBinaryExprOperands(IRGlobalValueWithCode* func)
    {
        IRBuilder builder(func->getModule());

        for (auto block : func->getBlocks())
        {
            for (auto inst = block->getFirstInst(); inst; inst = inst->getNextInst())
                unifyBinaryExprOperands(builder, inst);
        }
    }

    // Apply `unifyBinaryExprOperands` to the instructions at module scope.
    //
    // The initializer of a global `static const` is a tree of module-scope instructions with no
    // function around it. Consider this example:
    //
    //     static const float3 kV = float3(1.0, 2.0, 3.0) * 2.0;
    //
    // The module has `%kV = mul(makeVector(1, 2, 3), 2.0)`, and `replaceGlobalConstants` has
    // already replaced every use of the constant by this value, so the emitter writes the
    // expression at each use. The function-based overload never sees it, and the output would have
    // `Vector<float, 3>(1, 2, 3) * 2.0f`, which the C++ and CUDA preludes do not define.
    void unifyBinaryExprOperandsAtModuleScope()
    {
        IRBuilder builder(module);

        for (auto inst : module->getGlobalInsts())
            unifyBinaryExprOperands(builder, inst);
    }

    // Turn single element vector values into scalars before using it to call an intrinsic func.
    void lowerTrivialVector(IRGlobalValueWithCode* func)
    {
        IRBuilder builder(func->getModule());
        List<IRInst*> instsToProcess;
        for (auto block : func->getBlocks())
        {
            for (auto inst = block->getFirstInst(); inst; inst = inst->getNextInst())
            {
                switch (inst->getOp())
                {
                case kIROp_Call:
                    {
                        // If we are calling an intrinsic with any vector<T,1> argument, replace it
                        // with T.
                        auto callInst = as<IRCall>(inst);
                        if (getResolvedInstForDecorations(callInst->getCallee())
                                ->findDecoration<IRTargetIntrinsicDecoration>())
                        {
                            for (UInt a = 0; a < callInst->getArgCount(); a++)
                            {
                                auto arg = callInst->getArg(a);
                                if (auto argVectorType = as<IRVectorType>(arg->getDataType()))
                                {
                                    if (cast<IRIntLit>(argVectorType->getElementCount())
                                            ->getValue() == 1)
                                    {
                                        builder.setInsertBefore(callInst);
                                        UInt idx = 0;
                                        auto newArg = builder.emitSwizzle(
                                            argVectorType->getElementType(),
                                            arg,
                                            1,
                                            &idx);
                                        callInst->setOperand(a + 1, newArg);
                                    }
                                }
                            }
                        }
                    }
                    break;
                }
            }
        }
    }


    void processFunc(IRGlobalValueWithCode* func)
    {
        if (isCPUTarget(targetReq) || isCUDATarget(targetReq))
        {
            unifyBinaryExprOperands(func);
            lowerTrivialVector(func);
        }
        eliminateCompositeConstruct(func);
        deferAndDuplicateElementExtract(func);
        deferAndDuplicateLoad(func);
        deferVarDecl(func);
    }

    void processModule()
    {
        if (isCPUTarget(targetReq) || isCUDATarget(targetReq))
            unifyBinaryExprOperandsAtModuleScope();
        processInstsOfType<IRFunc>(kIROp_Func, [this](IRFunc* f) { processFunc(f); });
    }
};

void simplifyForEmit(IRModule* module, TargetRequest* targetRequest)
{
    SimplifyForEmitContext context(module, targetRequest);
    context.processModule();
}

} // namespace Slang
