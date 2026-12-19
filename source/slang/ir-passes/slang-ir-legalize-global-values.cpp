#include "slang-ir-legalize-global-values.h"

#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/slang-compiler.h"

namespace Slang
{

// Return true if `user` is in code that runs: a function body, or the initializer of a global
// variable, which runs when the variable is initialized (for kernel targets,
// `moveGlobalVarInitializationToEntryPoints` later moves it into each entry point).
static bool isUserInExecutableCode(IRInst* user)
{
    for (auto parent = user->getParent(); parent; parent = parent->getParent())
    {
        if (as<IRFunc>(parent) || as<IRGlobalVar>(parent))
            return true;
    }
    return false;
}

void GlobalInstInliningContextGeneric::inlineGlobalValuesAndRemoveIfUnused(IRModule* module)
{
    List<IRUse*> globalInstUsesToInline;

    for (auto globalInst : module->getGlobalInsts())
    {
        if (isInlinableGlobalInst(globalInst))
        {
            for (auto use = globalInst->firstUse; use; use = use->nextUse)
            {
                if (isUserInExecutableCode(use->getUser()))
                    globalInstUsesToInline.add(use);
            }
        }
    }

    HashSet<IRInst*> globalInstsToConsiderDeleting;
    for (auto use : globalInstUsesToInline)
    {
        auto user = use->getUser();
        IRBuilder builder(user);
        builder.setInsertBefore(getOutsideASM(user));
        IRCloneEnv cloneEnv;
        auto val = maybeInlineGlobalValue(builder, use->getUser(), use->get(), cloneEnv);
        if (val != use->get())
        {
            // A global that is illegal for the target, such as a call, is removed below once
            // every use has its own copy, together with the operands inlined with it.
            globalInstsToConsiderDeleting.add(use->usedValue);

            builder.replaceOperand(use, val);
        }
    }

    // Inlining clones a global value together with the operands it needs, so once its uses are
    // replaced, operands that were inlined with it may be left without uses as well. Dead code
    // elimination would keep such an operand when it is a call whose callee might have side
    // effects, and the target would then evaluate it a second time, or reject it, as a global
    // initializer. Each use already has its own copy, so we remove the original. Children of an
    // inlined global are recorded as inlined too, but they go away with their parent, so only
    // module-scope operands are queued. An operand can be queued more than once, so we skip one
    // that is no longer in the module.
    List<IRInst*> workList;
    for (auto globalInst : globalInstsToConsiderDeleting)
        workList.add(globalInst);
    while (workList.getCount())
    {
        auto globalInst = workList.getLast();
        workList.removeLast();
        if (!globalInst->getParent() || globalInst->hasUses())
            continue;
        for (UInt i = 0; i < globalInst->getOperandCount(); i++)
        {
            auto operand = globalInst->getOperand(i);
            if (as<IRModuleInst>(operand->getParent()) && shouldInlineInst(operand))
                workList.add(operand);
        }
        globalInst->removeAndDeallocate();
    }
}

bool GlobalInstInliningContextGeneric::isLegalGlobalInst(IRInst* inst)
{
    if (as<IRConstant>(inst))
        return true;
    // A spec-const-rate value is a legal global on every target: SPIR-V emits it as
    // `OpSpecConstantOp`, which must be outside function bodies, and the C-like emitters fold it
    // into each use (WGSL writes `i32(64) + N_0` over the `override` declaration `N_0`).
    // Inlining one would also not terminate. `IRBuilder::_createInst` hoists and deduplicates
    // an instruction whose operands satisfy `shouldHaveSpecConstRate`, so a clone with the same
    // operands is the original (see the assertion in `inlineInst`).
    if (isSpecConstRateType(inst->getFullType()))
        return true;
    if (isLegalGlobalInstForTarget(inst))
        return true;
    return false;
}

bool GlobalInstInliningContextGeneric::isInlinableGlobalInst(IRInst* inst)
{
    switch (inst->getOp())
    {
    case kIROp_Add:
    case kIROp_Sub:
    case kIROp_Mul:
    case kIROp_FRem:
    case kIROp_IRem:
    case kIROp_Lsh:
    case kIROp_Rsh:
    case kIROp_And:
    case kIROp_Or:
    case kIROp_Not:
    case kIROp_Neg:
    case kIROp_Div:
    case kIROp_FieldExtract:
    case kIROp_FieldAddress:
    case kIROp_GetElement:
    case kIROp_GetElementPtr:
    case kIROp_GetOffsetPtr:
    case kIROp_UpdateElement:
    case kIROp_MakeTuple:
    case kIROp_MakeValuePack:
    case kIROp_GetTupleElement:
    case kIROp_MakeStruct:
    case kIROp_MakeArray:
    case kIROp_MakeArrayFromElement:
    case kIROp_MakeVector:
    case kIROp_MakeMatrix:
    case kIROp_MakeMatrixFromScalar:
    case kIROp_MakeVectorFromScalar:
    case kIROp_Swizzle:
    case kIROp_SwizzleSet:
    case kIROp_MatrixReshape:
    case kIROp_MakeString:
    case kIROp_MakeResultError:
    case kIROp_MakeResultValue:
    case kIROp_GetResultError:
    case kIROp_GetResultValue:
    case kIROp_CastFloatToInt:
    case kIROp_CastIntToFloat:
    case kIROp_CastIntToPtr:
    case kIROp_PtrCast:
    case kIROp_CastPtrToBool:
    case kIROp_CastPtrToInt:
    case kIROp_BitAnd:
    case kIROp_BitNot:
    case kIROp_BitOr:
    case kIROp_BitXor:
    case kIROp_BitCast:
    case kIROp_IntCast:
    case kIROp_FloatCast:
    // A `DescriptorHandle`'s representation is `uint64` or `uint2` depending on the descriptor kind
    // and target, so an initializer may supply the other width. Reconciling the two is only
    // possible inside a block (by folding, or a `BitCast`), so these casts — and a `Select` that a
    // `?:` initializer can put between them — have to be inlinable for the chain around them to
    // sink into the function that uses the handle.
    case kIROp_CastUInt2ToDescriptorHandle:
    case kIROp_CastUInt64ToDescriptorHandle:
    case kIROp_CastDescriptorHandleToUInt2:
    case kIROp_CastDescriptorHandleToUInt64:
    case kIROp_Select:
    case kIROp_Greater:
    case kIROp_Less:
    case kIROp_Geq:
    case kIROp_Leq:
    case kIROp_Neq:
    case kIROp_Eql:
    case kIROp_Call:
    case kIROp_Load:
        return true;
    default:
        if (isInlinableGlobalInstForTarget(inst))
            return true;
        return false;
    }
}

bool GlobalInstInliningContextGeneric::shouldInlineInstImpl(IRInst* inst)
{
    // If 'inst' has an ancestor that is currently being inlined, then we
    // better inline it since we'll be removing the ancestor.
    bool ancestorShouldBeInlined = false;
    for (IRInst* ancestor = inst->parent; ancestor != nullptr; ancestor = ancestor->parent)
        if (m_mapGlobalInstToShouldInline.tryGetValue(inst, ancestorShouldBeInlined) &&
            ancestorShouldBeInlined)
            return true;

    if (!isInlinableGlobalInst(inst))
        return false;
    if (isLegalGlobalInst(inst))
    {
        for (UInt i = 0; i < inst->getOperandCount(); i++)
            if (shouldInlineInst(inst->getOperand(i)))
                return true;
        return false;
    }
    return true;
}

bool GlobalInstInliningContextGeneric::shouldInlineInst(IRInst* inst)
{
    bool result = false;
    if (m_mapGlobalInstToShouldInline.tryGetValue(inst, result))
        return result;
    result = shouldInlineInstImpl(inst);
    m_mapGlobalInstToShouldInline[inst] = result;
    return result;
}

IRInst* GlobalInstInliningContextGeneric::inlineInst(
    IRBuilder& builder,
    IRCloneEnv& cloneEnv,
    IRInst* inst)
{
    // We rely on this dictionary in order to force inlining of any nodes with that should be
    // inlined
    SLANG_ASSERT(m_mapGlobalInstToShouldInline[inst]);

    IRInst* result;
    if (cloneEnv.mapOldValToNew.tryGetValue(inst, result))
        return result;

    for (UInt i = 0; i < inst->getOperandCount(); i++)
    {
        auto operand = inst->getOperand(i);
        IRBuilder operandBuilder(builder);
        operandBuilder.setInsertBefore(getOutsideASM(builder.getInsertLoc().getInst()));
        maybeInlineGlobalValue(operandBuilder, inst, operand, cloneEnv);
    }
    result = cloneInstAndOperands(&cloneEnv, &builder, inst);
    // `cloneInstAndOperands` returns `inst` itself when `IRBuilder` deduplicates a clone whose
    // operands did not change, and copying `inst`'s decorations into itself below would then
    // never terminate. Every deduplicated instruction that inlining can select is either a legal
    // global, cloned only when one of its operands is inlined, or lowered before this pass, so a
    // self-clone here means a legality rule is missing.
    SLANG_RELEASE_ASSERT(result != inst);
    cloneEnv.mapOldValToNew[inst] = result;
    IRBuilder subBuilder(builder);
    subBuilder.setInsertInto(result);
    for (auto child : inst->getDecorations())
    {
        cloneInst(&cloneEnv, &subBuilder, child);
    }
    for (auto child : inst->getChildren())
    {
        m_mapGlobalInstToShouldInline[child] = true;
        inlineInst(subBuilder, cloneEnv, child);
    }
    return result;
}

IRInst* GlobalInstInliningContextGeneric::maybeInlineGlobalValue(
    IRBuilder& builder,
    IRInst* user,
    IRInst* inst,
    IRCloneEnv& cloneEnv)
{
    if (!shouldInlineInst(inst))
    {
        switch (inst->getOp())
        {
        case kIROp_Func:
        case kIROp_Specialize:
        case kIROp_Generic:
        case kIROp_LookupWitnessMethod:
            return inst;
        }
        if (as<IRType>(inst))
            return inst;
        if (!wrapReferences)
            return inst;

        // If we encounter a global value that shouldn't be inlined, e.g. a const literal,
        // we should insert a GlobalValueRef() inst to wrap around it, so all the dependent
        // uses can be pinned to the function body.
        auto result = inst;
        bool shouldWrapGlobalRef = true;
        if (!isLegalGlobalInst(user) && !getIROpInfo(user->getOp()).isHoistable())
            shouldWrapGlobalRef = false;
        else if (shouldBeInlinedForTarget(user))
            shouldWrapGlobalRef = false;
        if (shouldWrapGlobalRef)
            result = builder.emitGlobalValueRef(inst);
        cloneEnv.mapOldValToNew[inst] = result;
        return result;
    }

    // If the global value is inlinable, we make all its operands avaialble locally, and
    // then copy it to the local scope.
    return inlineInst(builder, cloneEnv, inst);
}

struct GlobalInstLegalizationInliningContext : public GlobalInstInliningContextGeneric
{
    // True if the target can emit the initializer of a global constant of a type that
    // contains `half`. CUDA cannot: it emits a `half` literal as a `__half(...)`
    // constructor call, which NVRTC rejects as the dynamic initializer of a `__device__`
    // variable.
    bool targetCanEmitGlobalInitializerForHalf;

    // True if the target can emit a global initializer that computes a vector or matrix
    // value with an operator, such as `int2(10, 7) / int2(4, 2)`. CUDA cannot: its prelude
    // implements the vector and matrix operators as `inline __device__` functions that are
    // not `constexpr`, so NVRTC rejects them in the initializer of a `__device__` variable.
    bool targetCanEmitGlobalInitializerForVectorOps;

    explicit GlobalInstLegalizationInliningContext(CodeGenTarget target)
        : targetCanEmitGlobalInitializerForHalf(target != CodeGenTarget::CUDASource)
        , targetCanEmitGlobalInitializerForVectorOps(target != CodeGenTarget::CUDASource)
    {
    }

    // Return true if a value of `type` can stay a global constant. A simple type is a
    // scalar, a vector, a matrix, an array of a simple type, or a struct whose fields
    // are all simple types.
    //
    // A struct with a resource, pointer, or other opaque field is not simple. A type
    // that contains `half` is not simple when `targetCanEmitGlobalInitializerForHalf` is
    // false: CUDA emits a `half` literal as a `__half(...)` constructor call, which is a
    // dynamic initializer that NVRTC rejects. Returning false is always safe: the value
    // is then inlined into the functions that use it.
    bool isSimpleConstantType(IRType* type)
    {
        if (!type)
            return true;
        if (as<IRBasicType>(type))
            return targetCanEmitGlobalInitializerForHalf || type->getOp() != kIROp_HalfType;
        if (auto vectorType = as<IRVectorType>(type))
            return isSimpleConstantType(vectorType->getElementType());
        if (auto matrixType = as<IRMatrixType>(type))
            return isSimpleConstantType(matrixType->getElementType());
        if (auto arrayType = as<IRArrayTypeBase>(type))
            return isSimpleConstantType(arrayType->getElementType());
        if (auto structType = as<IRStructType>(type))
        {
            for (auto field : structType->getFields())
            {
                if (!isSimpleConstantType(field->getFieldType()))
                    return false;
            }
            return true;
        }
        return false;
    }
    bool isLegalGlobalInstForTarget(IRInst* inst) override
    {
        // A call is never a compile-time constant, even if its result type is simple.
        // `legalizeConstantConstructorCallsForGlobalScope` folds some constructor
        // calls. A call that it does not fold (for example a user-defined constructor)
        // must be inlined. If it stayed global, CUDA would get a dynamic initializer,
        // which NVRTC rejects.
        if (as<IRCall>(inst))
            return false;
        if (!isSimpleConstantType(inst->getDataType()))
            return false;
        if (!targetCanEmitGlobalInitializerForVectorOps && isVectorOrMatrixOperation(inst))
            return false;
        return true;
    }

    // Return true if `inst` computes a vector or matrix value with anything other than
    // a constructor.
    //
    // Consider this example:
    //
    //     static const int2 arr[2] = { int2(10, 7) / int2(4, 2), int2(1, 1) };
    //
    // The module has `div(makeVector(10, 7), makeVector(4, 2))`. No IR pass folds a vector
    // operation, so the `div` reaches the emitter. For CUDA it becomes a call to the
    // prelude's `operator/`, which is a dynamic initializer. A `makeVector` or
    // `makeMatrix` of legal operands stays legal, so a constant table still stays global.
    // Because `shouldInlineInstImpl` inlines every user of an instruction that is not
    // legal, the `makeArray` above is also inlined, and each function that uses `arr`
    // builds it at run time.
    static bool isVectorOrMatrixOperation(IRInst* inst)
    {
        auto type = inst->getDataType();
        if (!as<IRVectorType>(type) && !as<IRMatrixType>(type))
            return false;
        switch (inst->getOp())
        {
        case kIROp_MakeVector:
        case kIROp_MakeMatrix:
            return false;
        default:
            return true;
        }
    }

    bool isInlinableGlobalInstForTarget(IRInst* /* inst */) override { return false; }

    bool shouldBeInlinedForTarget(IRInst* /* user */) override { return false; }

    IRInst* getOutsideASM(IRInst* beforeInst) override { return beforeInst; }
};

// Return a `makeStruct` that is equal to `call`, or nullptr if `call` is not a call to
// a member-wise synthesized constructor. The caller replaces the call.
//
// A member-wise constructor makes a temporary, stores each argument into its field,
// and returns the temporary. This is the same as `makeStruct` of the arguments. The
// function checks the constructor body, because the `synthesizedConstructor`
// decoration is not enough: the constructor of a derived struct also calls the base
// constructor, for example. Any other shape returns nullptr.
//
// Consider this example:
//
//     struct Record { uint a; uint b; }
//     static const Record records[2] = { {1, 2}, {3, 4} };
//
// The checker lowers each `{1, 2}` to a constructor call, so the module has:
//
//     %records = globalConstant(makeArray(call Record.$init(1,2),
//                                         call Record.$init(3,4)))
//
// A call is not a legal global constant, so the table would be inlined into every
// function that uses it. After this function folds the calls, the table is
// `makeArray(makeStruct(1,2), makeStruct(3,4))` and can stay global. Inside a
// function body the call stays a call, because a local struct is built at run time.
static IRInst* tryBuildMakeStructFromSynthesizedConstructorCall(
    GlobalInstLegalizationInliningContext& context,
    IRCall* call)
{
    auto callee = as<IRFunc>(getResolvedInstForDecorations(call->getCallee()));
    if (!callee)
        return nullptr;
    auto ctorDecor = callee->findDecoration<IRConstructorDecoration>();
    if (!ctorDecor || !ctorDecor->getSynthesizedStatus())
        return nullptr;

    auto structType = as<IRStructType>(call->getDataType());
    if (!structType)
        return nullptr;

    // Fold only a struct that is a simple constant. Other structs are inlined.
    if (!context.isSimpleConstantType(structType))
        return nullptr;

    // A member-wise constructor has one block.
    auto block = callee->getFirstBlock();
    if (!block || block->getNextBlock())
        return nullptr;

    // Map each parameter to the corresponding call argument.
    Dictionary<IRInst*, IRInst*> paramToArg;
    UInt paramCount = 0;
    for (auto param : block->getParams())
    {
        if (paramCount >= call->getArgCount())
            return nullptr;
        paramToArg[param] = call->getArg(paramCount);
        paramCount++;
    }
    if (paramCount != call->getArgCount())
        return nullptr;

    // Record the value stored into each field. Return nullptr on any other shape.
    IRVar* localVar = nullptr;
    IRInst* loadedResult = nullptr;
    Dictionary<IRInst*, IRInst*> fieldKeyToValue;
    HashSet<IRInst*> consumedParams;
    for (auto inst = block->getFirstOrdinaryInst(); inst; inst = inst->getNextInst())
    {
        // Debug instructions and address calculations rooted at a debug variable do not
        // contribute to the constructed value. Folding replaces only the call, so we skip
        // them and the callee keeps its debug records. `getRootAddr` leaves non-address
        // instructions unchanged, so one check covers both. For example, a DebugValue for
        // `this.a` takes a FieldAddress rooted at the `this` DebugVar. A real store or load
        // through such an address is not skipped, and the checks below reject it.
        if (isDebugInfoInst(getRootAddr(inst)))
            continue;

        switch (inst->getOp())
        {
        case kIROp_Var:
            if (localVar) // Only one temporary is allowed.
                return nullptr;
            localVar = as<IRVar>(inst);
            if (localVar->getDataType()->getValueType() != structType)
                return nullptr;
            break;
        case kIROp_FieldAddress:
            if (as<IRFieldAddress>(inst)->getBase() != localVar)
                return nullptr;
            break;
        case kIROp_Store:
            {
                // A store after the load is not in the returned value.
                if (loadedResult)
                    return nullptr;
                auto store = as<IRStore>(inst);
                auto fieldAddr = as<IRFieldAddress>(store->getPtr());
                if (!fieldAddr || fieldAddr->getBase() != localVar)
                    return nullptr;
                IRInst* arg = nullptr;
                if (!paramToArg.tryGetValue(store->getVal(), arg))
                    return nullptr; // The stored value is not a parameter.
                if (consumedParams.contains(store->getVal()))
                    return nullptr; // Each parameter must set one field.
                consumedParams.add(store->getVal());
                if (fieldKeyToValue.containsKey(fieldAddr->getField()))
                    return nullptr; // Each field must be set once.
                fieldKeyToValue[fieldAddr->getField()] = arg;
                break;
            }
        case kIROp_Load:
            if (as<IRLoad>(inst)->getPtr() != localVar)
                return nullptr;
            loadedResult = inst;
            break;
        case kIROp_Return:
            if (as<IRReturn>(inst)->getVal() != loadedResult)
                return nullptr;
            break;
        default:
            return nullptr; // Any other instruction.
        }
    }

    // Collect the operands in field order. Every field must be set.
    List<IRInst*> args;
    UInt fieldCount = 0;
    for (auto field : structType->getFields())
    {
        IRInst* value = nullptr;
        if (!fieldKeyToValue.tryGetValue(field->getKey(), value))
            return nullptr; // The field is never set.
        args.add(value);
        fieldCount++;
    }

    // Each field must match one parameter and one argument. This also makes sure
    // that no argument is dropped.
    if (fieldCount != paramCount)
        return nullptr;
    SLANG_ASSERT((UInt)args.getCount() == fieldCount && fieldCount == call->getArgCount());

    IRBuilder builder(call->getModule());
    builder.setInsertBefore(call);
    return builder.emitMakeStruct(structType, args);
}

// Fold module-scope calls to member-wise synthesized constructors into `makeStruct`.
// `inlineGlobalConstantsForLegalization` runs this first, so that a `static const`
// struct table can stay a global constant.
//
// Calls inside function bodies are not changed, because a local struct is built at
// run time. Only a module-scope value must be a compile-time constant. See
// `tryBuildMakeStructFromSynthesizedConstructorCall` for an example.
static void legalizeConstantConstructorCallsForGlobalScope(
    GlobalInstLegalizationInliningContext& context,
    IRModule* module)
{
    // The calls in a `static const` initializer are direct children of the module.
    // Collect them first, because the loop below changes the list of global insts.
    List<IRCall*> globalCalls;
    for (auto inst : module->getGlobalInsts())
    {
        if (auto call = as<IRCall>(inst))
            globalCalls.add(call);
    }
    for (auto call : globalCalls)
    {
        if (auto makeStruct = tryBuildMakeStructFromSynthesizedConstructorCall(context, call))
        {
            call->replaceUsesWith(makeStruct);
            call->removeAndDeallocate();
        }
    }
}

void inlineGlobalConstantsForLegalization(IRModule* module, CodeGenTarget target)
{
    GlobalInstLegalizationInliningContext context(target);

    legalizeConstantConstructorCallsForGlobalScope(context, module);

    context.wrapReferences = false;
    context.inlineGlobalValuesAndRemoveIfUnused(module);
}

} // namespace Slang
