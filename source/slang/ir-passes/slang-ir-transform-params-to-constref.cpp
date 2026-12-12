#include "slang-ir-transform-params-to-constref.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-target.h"

namespace Slang
{

struct TransformParamsToConstRefContext
{
    IRModule* module;
    DiagnosticSink* sink;
    IRBuilder builder;
    bool changed = false;

    // Whether callees may borrow an entry point's uniform parameters in place; see
    // `retypeEntryPointUniformParams`.
    bool shouldForwardAddressesOfEntryPointUniformParams = false;

    TransformParamsToConstRefContext(
        IRModule* module,
        DiagnosticSink* sink,
        bool shouldForwardAddressesOfEntryPointUniformParams)
        : module(module)
        , sink(sink)
        , builder(module)
        , shouldForwardAddressesOfEntryPointUniformParams(
              shouldForwardAddressesOfEntryPointUniformParams)
    {
    }

    virtual ~TransformParamsToConstRefContext() = default;

    // The address space given to the `borrow in` parameters this pass creates.
    virtual AddressSpace getParamAddressSpace() { return AddressSpace::Generic; }

    // Whether `addr`, the address a `borrow in` parameter's value was loaded from,
    // may be passed on directly to another `borrow in` parameter, in place of
    // a temporary copy.
    virtual bool canForwardAddressToCall(IRInst* addr)
    {
        SLANG_UNUSED(addr);
        return true;
    }

    // Check if a type should be transformed (struct, array, or other composite types)
    virtual bool shouldTransformParam(IRParam* param)
    {
        auto type = param->getDataType();
        if (!type)
            return false;

        switch (type->getOp())
        {
        case kIROp_StructType:
        case kIROp_ArrayType:
        case kIROp_UnsizedArrayType:
        case kIROp_TupleType:
            // valid type, continue to check
            break;
        default:
            return false;
        }

        return true;
    }

    void rewriteValueUsesToAddrUses(IRInst* newAddrInst)
    {
        // The overall strategy here is as follows:
        //
        // - First, insert IRLoad() in front of all uses of newAddrInst. This
        //   is a value parameter turned into pointer to value. Add all IRLoad()
        //   instructions in the working set
        // - Then, for every inserted IRLoad() instruction, search for
        //   IRFieldExtract(IRLoad(ptr), ...) and IRGetElement(IRLoad(ptr), ...) patterns,
        //   and transform these to IRLoad(IRFieldAddress(ptr, ...)) and
        //   IRLoad(IRGetElementPtr(ptr, ...)), and insert the new IRLoad()
        //   instructions in the working set
        //   - Remove also stores to write-once temporary variables that are
        //     immediately passed into a constref location in a call (see below)
        //   - If all uses of the inserted IRLoad() were translated, remove the
        //     IRLoad() to keep this pass clean

        List<IRLoad*> workList;

        traverseUses(
            newAddrInst,
            [&](IRUse* use)
            {
                auto user = use->getUser();
                builder.setInsertBefore(user);
                IRLoad* loadInst = as<IRLoad>(builder.emitLoad(newAddrInst));
                use->set(loadInst);

                workList.add(loadInst);
            });

        for (Index i = 0; i < workList.getCount(); i++)
        {
            IRLoad* loadInst = workList[i];
            bool allUsesTranslated = true;

            traverseUses(
                loadInst,
                [&](IRUse* use)
                {
                    IRInst* userInst = use->getUser();
                    bool useTranslated = false;

                    switch (userInst->getOp())
                    {
                    case kIROp_FieldExtract:
                        {
                            if (isUseBaseAddrOperand(use, userInst))
                            {
                                // Transform IRFieldExtract(IRLoad(ptr), x)
                                //           ==>
                                //           IRLoad(IRFieldAddr(ptr), x)

                                auto fieldExtract = as<IRFieldExtract>(userInst);
                                builder.setInsertBefore(fieldExtract);
                                auto fieldAddr = builder.emitFieldAddress(
                                    builder.getPtrType(userInst->getDataType()),
                                    loadInst->getPtr(),
                                    fieldExtract->getField());
                                auto loadFieldAddr = as<IRLoad>(builder.emitLoad(fieldAddr));
                                fieldExtract->replaceUsesWith(loadFieldAddr);
                                fieldExtract->removeAndDeallocate();

                                workList.add(loadFieldAddr);
                                useTranslated = true;
                            }
                            break;
                        }

                    case kIROp_GetElement:
                        {
                            if (isUseBaseAddrOperand(use, userInst))
                            {
                                // Transform IRGetElement(IRLoad(ptr), x)
                                //           ==>
                                //           IRLoad(IRGetElementPtr(ptr), x)

                                auto getElement = as<IRGetElement>(userInst);
                                builder.setInsertBefore(getElement);
                                auto getElementPtr = builder.emitElementAddress(
                                    builder.getPtrType(userInst->getDataType()),
                                    loadInst->getPtr(),
                                    getElement->getIndex());
                                auto loadElementPtr = as<IRLoad>(builder.emitLoad(getElementPtr));
                                getElement->replaceUsesWith(loadElementPtr);
                                getElement->removeAndDeallocate();

                                workList.add(loadElementPtr);
                                useTranslated = true;
                            }
                            break;
                        }

                    case kIROp_Store:
                        {
                            // If the current value is being stored into a write-once temp var that
                            // is immediately passed into a constref location in a call, we can get
                            // rid of the temp var and replace it with `inst` directly.
                            // (such temp var can be introduced during `updateCallSites` when we
                            // were processing the callee.)

                            // Transform IRStore(storeDest, load(ptr)) where storeDest has attribute
                            //                                     TempCallArgImmutableVarDecoration
                            //           IRInst(storeDest)
                            //           ==>
                            //           IRInst(ptr)

                            auto storeInst = as<IRStore>(userInst);
                            auto storeDest = storeInst->getPtr();

                            if (storeInst->getValUse() == use &&
                                storeDest->findDecorationImpl(
                                    kIROp_TempCallArgImmutableVarDecoration) &&
                                canForwardAddressToCall(loadInst->getPtr()))
                            {
                                storeDest->replaceUsesWith(loadInst->getPtr());
                                userInst->removeAndDeallocate();
                                storeDest->removeAndDeallocate();
                                useTranslated = true;
                            }
                            break;
                        }
                    }

                    allUsesTranslated = allUsesTranslated && useTranslated;
                });

            if (allUsesTranslated)
                loadInst->removeAndDeallocate();
        }
    }

    void rewriteParamUseSitesToSupportConstRefUsage(HashSet<IRParam*>& updatedParams)
    {
        // Traverse the uses of our updated params to rewrite them.
        // Assume a `in` parameter has been converted to a `constref` parameter.
        for (auto param : updatedParams)
        {
            rewriteValueUsesToAddrUses(param);
        }
    }

    // Check if `load` is an `IRLoad(addr)` where `addr` is a immutable location.
    virtual IRInst* isLoadFromImmutableAddress(IRInst* load)
    {
        if (load->getOp() != kIROp_Load)
            return nullptr;
        auto addr = load->getOperand(0);
        auto root = getRootAddr(addr);
        if (!root)
            return nullptr;
        if (!root->getDataType())
            return nullptr;
        switch (root->getDataType()->getOp())
        {
        case kIROp_ConstantBufferType:
        case kIROp_BorrowInParamType:
        case kIROp_ByValueBorrowInParamType:
        case kIROp_ParameterBlockType:
            return addr;
        default:
            // Note that we should in general not assume a read-only StructuredBuffer or
            // a pointer with read-only access as an immutable location due to potential aliasing.
            // We could introduce a compiler flag to turn on optimizations on these buffer types
            // assuming there is no aliasing.
            break;
        }
        return nullptr;
    }

    // Update call sites to pass an address instead of value for each updated-param
    void updateCallSites(IRFunc* func, HashSet<IRParam*>& updatedParams)
    {
        // Find all calls which use `func`.
        List<IRCall*> callsToUpdate;
        traverseUsers<IRCall>(func, [&](IRCall* call) { callsToUpdate.add(call); });

        // Update each call site
        for (auto call : callsToUpdate)
        {
            builder.setInsertBefore(call);
            List<IRInst*> newArgs;

            // Transform arguments to match the updated-parameter
            UInt i = 0;
            for (IRParam* param = func->getFirstParam(); param; param = param->getNextParam(), i++)
            {
                auto arg = call->getArg(i);
                if (!updatedParams.contains(param))
                {
                    newArgs.add(arg);
                    continue;
                }
                if (auto addr = isLoadFromImmutableAddress(arg))
                {
                    // If existing argument is a load from an immutable buffer address,
                    // we can pass in the address as is, without making a temporary copy.
                    newArgs.add(addr);
                }
                else
                {
                    newArgs.add(materializeArgAsTempVar(arg));
                }
            }

            // Create new call with updated arguments
            auto newCall = builder.emitCallInst(call->getFullType(), func, newArgs);
            call->replaceUsesWith(newCall);
            call->removeAndDeallocate();
        }
    }

    // Return a variable holding `arg`, to pass to a `borrow in` parameter.
    // `builder` is positioned before the call.
    virtual IRInst* materializeArgAsTempVar(IRInst* arg)
    {
        auto tempVar = builder.emitVar(arg->getFullType());
        builder.addDecoration(tempVar, kIROp_TempCallArgImmutableVarDecoration);
        builder.emitStore(tempVar, arg);
        return tempVar;
    }

    // Check if function should be excluded from transformation
    virtual bool shouldProcessFunction(IRFunc* func)
    {
        // Skip functions without definitions
        if (!func->isDefinition())
            return false;

        // Skip if we find any of these decorations
        for (auto decoration : func->getDecorations())
        {
            // Skip functions with target intrinsic decorations.
            // These functions cannot be properly legalized after
            // transformation.
            if (as<IRTargetIntrinsicDecoration>(decoration))
                return false;

            // Skip entry-point and pseudo-entry-point functions
            // since we cannot legalize the input parameters.
            if (as<IREntryPointDecoration>(decoration) || as<IRCudaKernelDecoration>(decoration) ||
                as<IRAutoPyBindCudaDecoration>(decoration))
                return false;

            // Skip functions with CudaDeviceExport decoration.
            // These functions have externally visible signatures that should not be changed.
            if (decoration->getOp() == kIROp_CudaDeviceExportDecoration)
                return false;

            // Skip `[DllExport]` wrappers. Their signature is the native ABI that a `[DllImport]`
            // of the same function calls through a function pointer, which passes a struct
            // argument by value, so the wrapper must keep taking it by value.
            if (as<IRDllExportDecoration>(decoration))
                return false;
        }

        // Skip functions with `kIROp_GenericAsm` since
        // these instructions inject target specific code
        // using parameters in an unpredictable way, relying
        // on assumptions that parameters do not change type.
        for (auto block : func->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                if (!as<IRGenericAsm>(inst))
                    continue;
                return false;
            }
        }

        return true;
    }

    // Process a single function
    void processFunc(IRFunc* func)
    {
        HashSet<IRParam*> updatedParams;

        // If the function is used in any way that is not understood by the
        // compiler, do not modify it.
        // For example, if the function is used as callback, we must preserve
        // its signature.
        for (auto use = func->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (as<IRDecoration>(user))
                continue;
            // Specialization dictionary entries are transient bookkeeping for later
            // specialization/finalization and should not block borrow-in rewriting
            // of entry-point parameters.
            if (as<IRCompilerDictionaryValue>(user) || as<IRCompilerDictionaryEntry>(user))
                continue;
            if (auto call = as<IRCall>(user))
            {
                if (call->getCalleeUse() == use)
                    continue;
            }
            // If we reach here, we encountered a non-call use of the func,
            // we will stop processing.
            return;
        }

        // First pass: Transform parameter types
        for (auto param = func->getFirstParam(); param; param = param->getNextParam())
        {
            if (shouldTransformParam(param))
            {
                // Our goal here is to transform `in T` parameters to `borrow in T`.
                // We are selective about what we will transform for a few reasons:
                // 1. no reason to transform simple primitives like `int`.
                // 2. not every type makes sense as constref. For example, `ParameterBlock`.
                // 3. `borrow in` is not 100% stable, so we need to be selective on what we let
                //    transform into `borrow in`.
                //
                // This allows us to pass the address of variables directly into a function,
                // giving us the choice to remove copies into a parameter.
                auto paramType = param->getDataType();
                auto constRefType = builder.getBorrowInParamType(paramType, getParamAddressSpace());
                param->setFullType(constRefType);

                changed = true;
                updatedParams.add(param);
            }
        }

        if (updatedParams.getCount() == 0)
        {
            return;
        }

        fixUpFuncType(func);

        // Second pass: Update function body according to the new `constref` parameters
        rewriteParamUseSitesToSupportConstRefUsage(updatedParams);

        // Third pass: Update call sites
        updateCallSites(func, updatedParams);
    }

    void addFuncsToCallListInTopologicalOrder(
        IRFunc* root,
        List<IRFunc*>& functionsToProcess,
        HashSet<IRFunc*>& visitedCandidates)
    {
        // We added 'root' already, leave
        if (visitedCandidates.contains(root))
            return;

        visitedCandidates.add(root);

        for (auto block : root->getBlocks())
        {
            for (auto blockInst : block->getChildren())
            {
                auto call = as<IRCall>(blockInst);
                if (!call)
                    continue;

                auto callee = as<IRFunc>(call->getCallee());
                if (!callee)
                    continue;

                addFuncsToCallListInTopologicalOrder(callee, functionsToProcess, visitedCandidates);
            }
        }

        if (!shouldProcessFunction(root))
            return;
        functionsToProcess.add(root);
    }

    // Retype each uniform entry-point parameter of a type that this pass passes by borrow, so that
    // a callee taking the parameter as `borrow in` can receive its address instead of a copy.
    //
    // Consider this example:
    //
    //     [noinline] float readsum(Big b, uint i);           // `b` becomes `borrow in`
    //     [CudaDeviceExport] float exported(Big b, uint i);  // keeps its by-value signature
    //     void computeMain(uniform Big big, ...) { readsum(big, i) + exported(big, i) + big.v[0]; }
    //
    // We retype `big` to `ByValueBorrowInParam<Big, LaunchParameter>` and rewrite each of its uses
    // into a read through it. When `updateCallSites` later rebuilds the `readsum` call, the
    // argument is a load from an immutable address, so `readsum` receives `big` itself, while
    // `exported` keeps receiving the loaded value. The emitted kernel still declares `Big_0 big_0`
    // and calls `readsum_0(&big_0, i)` and `exported(big_0, i)`.
    void retypeEntryPointUniformParams()
    {
        for (auto inst : module->getModuleInst()->getChildren())
        {
            auto func = as<IRFunc>(inst);
            if (!func || !func->findDecoration<IREntryPointDecoration>())
                continue;
            bool retyped = false;
            for (auto param = func->getFirstParam(); param; param = param->getNextParam())
            {
                // A callee parameter of a type that `shouldTransformParam` rejects, such as a
                // vector or matrix, stays by value, so such a uniform has no borrow to forward
                // into.
                if (!shouldTransformParam(param))
                    continue;

                // `legalizeEntryPointVaryingParamsForCUDA` runs before this pass and removes every
                // varying entry-point parameter, and `collectOptiXEntryPointUniformParams` moves
                // the uniforms of ray-tracing stages into the shader record, so each remaining
                // parameter is a uniform with a layout.
                auto varLayout = findVarLayout(param);
                SLANG_ASSERT(varLayout && !isVaryingParameter(varLayout));

                param->setFullType(builder.getByValueBorrowInParamType(
                    param->getDataType(),
                    AddressSpace::LaunchParameter));
                rewriteValueUsesToAddrUses(param);
                retyped = true;
            }
            if (retyped)
            {
                fixUpFuncType(func);
                changed = true;
            }
        }
    }

    SlangResult processModule()
    {
        // The retype runs before any callee is processed so that `updateCallSites` sees the
        // entry-point arguments as loads from an immutable address.
        if (shouldForwardAddressesOfEntryPointUniformParams)
            retypeEntryPointUniformParams();

        // Collect all functions that need processing.
        // Process all callee's before callers; otherwise we introduce bugs

        HashSet<IRFunc*> visitedCandidates;
        List<IRFunc*> functionsToProcess;
        for (auto inst = module->getModuleInst()->getFirstChild(); inst; inst = inst->getNextInst())
        {
            auto func = as<IRFunc>(inst);
            if (!func)
                continue;
            addFuncsToCallListInTopologicalOrder(func, functionsToProcess, visitedCandidates);
        }

        // Process each function
        for (auto func : functionsToProcess)
        {
            processFunc(func);
        }

        return SLANG_OK;
    }
};

SlangResult transformByValueParamsToBorrows(
    IRModule* module,
    TargetRequest* targetReq,
    DiagnosticSink* sink)
{
    // On the CUDA family an entry point's uniform parameters are by-value kernel parameters. Other
    // targets reach entry-point uniforms through a parameter block or context pointer instead.
    TransformParamsToConstRefContext context(module, sink, isCUDATarget(targetReq));
    return context.processModule();
}

struct EntryPointInParamToBorrowContext : public TransformParamsToConstRefContext
{
    EntryPointInParamToBorrowContext(IRModule* module, DiagnosticSink* sink)
        : TransformParamsToConstRefContext(
              module,
              sink,
              /* shouldForwardAddressesOfEntryPointUniformParams */ false)
    {
    }
    virtual bool shouldProcessFunction(IRFunc* func) override
    {
        if (!func->isDefinition())
            return false;
        if (func->findDecoration<IREntryPointDecoration>() != nullptr)
            return true;
        return false;
    }
    virtual bool shouldTransformParam(IRParam* param) override
    {
        auto type = param->getDataType();
        if (as<IRPointerLikeType>(type))
            return false;
        if (as<IRPtrTypeBase>(type))
            return false;
        if (as<IRMeshOutputType>(type))
            return false;
        if (as<IRHLSLPatchType>(type))
            return false;

        // Skip uniform parameters.
        // We expect all entry-point parameters to have layout information,
        // but we will be defensive and skip parameters without the required
        // information when we are in a release build.
        //
        auto layoutDecoration = param->findDecoration<IRLayoutDecoration>();
        SLANG_ASSERT(layoutDecoration);
        if (!layoutDecoration)
            return false;
        auto paramLayout = as<IRVarLayout>(layoutDecoration->getLayout());
        SLANG_ASSERT(paramLayout);
        if (!paramLayout)
            return false;
        if (!isVaryingParameter(paramLayout))
            return false;

        // If we reach here, we are dealing with a varying in parameter.
        // We need to rewrite it to be a `borrow in` parameter.
        return true;
    }
};

SlangResult translateEntryPointInParamToBorrow(IRModule* module, DiagnosticSink* sink)
{
    EntryPointInParamToBorrowContext context(module, sink);
    return context.processModule();
}

// WGSL passes a struct or array parameter by value, and Tint lowers each call to a copy of
// the whole aggregate. For large aggregates passed through many small functions (a material
// description handed to every BSDF lobe, say) this is measurably slow on some drivers, so we
// pass read-only aggregates above a size threshold as `ptr<function, T>` instead.
//
// WGSL only accepts a pointer argument whose root is a function-scope variable or a
// pointer parameter, in the `function` address space, and (without the
// `unrestricted_pointer_parameters` language feature) only to the whole variable. So
// unlike the other targets, we never pass the address of a uniform buffer or a
// sub-object: those arguments get a function-scope temporary.
//
struct WGSLLargeParamsToConstRefContext : public TransformParamsToConstRefContext
{
    TargetRequest* targetRequest;
    IRIntegerValue minSizeInBytes;

    WGSLLargeParamsToConstRefContext(
        IRModule* module,
        TargetRequest* targetRequest,
        IRIntegerValue minSizeInBytes,
        DiagnosticSink* sink)
        : TransformParamsToConstRefContext(module, sink)
        , targetRequest(targetRequest)
        , minSizeInBytes(minSizeInBytes)
    {
    }

    virtual AddressSpace getParamAddressSpace() override { return AddressSpace::Function; }

    virtual bool shouldTransformParam(IRParam* param) override
    {
        if (!TransformParamsToConstRefContext::shouldTransformParam(param))
            return false;

        // An unsized array cannot live in the `function` address space.
        auto type = param->getDataType();
        if (as<IRUnsizedArrayType>(type))
            return false;

        // Small aggregates are cheaper by value than through a pointer and a temporary.
        // A type with no natural layout (one that holds a resource, say) is left alone.
        IRSizeAndAlignment sizeAndAlignment;
        if (SLANG_FAILED(getNaturalSizeAndAlignment(targetRequest, type, &sizeAndAlignment)))
            return false;
        if (sizeAndAlignment.size == IRSizeAndAlignment::kIndeterminateSize)
            return false;
        return sizeAndAlignment.size > minSizeInBytes;
    }

    virtual IRInst* isLoadFromImmutableAddress(IRInst* load) override
    {
        // A pointer into a uniform buffer cannot be passed as `ptr<function, T>`.
        SLANG_UNUSED(load);
        return nullptr;
    }

    virtual bool canForwardAddressToCall(IRInst* addr) override
    {
        // Our own `borrow in` parameter can be passed on as is; the address of one
        // of its fields or elements would be a pointer to a sub-object.
        return as<IRParam>(addr) != nullptr;
    }

    virtual IRInst* materializeArgAsTempVar(IRInst* arg) override
    {
        // `arg` is an SSA value and a `borrow in` callee cannot write through its
        // parameter, so every call that passes `arg` can share one copy of it, made
        // where `arg` is defined. Without this, a value passed to N calls is copied N
        // times, which is the cost this pass exists to remove.
        auto block = as<IRBlock>(arg->getParent());
        if (!block)
            return TransformParamsToConstRefContext::materializeArgAsTempVar(arg);

        // Reuse the copy made for an earlier call.
        for (auto use = arg->firstUse; use; use = use->nextUse)
        {
            auto store = as<IRStore>(use->getUser());
            if (!store || store->getValUse() != use)
                continue;
            auto dest = store->getPtr();
            if (dest->getParent() == block &&
                dest->findDecorationImpl(kIROp_TempCallArgImmutableVarDecoration))
                return dest;
        }

        IRBuilder tempBuilder(module);
        if (as<IRParam>(arg))
            tempBuilder.setInsertBefore(block->getFirstOrdinaryInst());
        else
            tempBuilder.setInsertAfter(arg);
        auto tempVar = tempBuilder.emitVar(arg->getFullType());
        tempBuilder.addDecoration(tempVar, kIROp_TempCallArgImmutableVarDecoration);
        tempBuilder.emitStore(tempVar, arg);
        return tempVar;
    }
};

SlangResult transformLargeParamsToConstRefForWGSL(
    IRModule* module,
    TargetRequest* targetRequest,
    IRIntegerValue minSizeInBytes,
    DiagnosticSink* sink)
{
    WGSLLargeParamsToConstRefContext context(module, targetRequest, minSizeInBytes, sink);
    return context.processModule();
}

} // namespace Slang
