// slang-ir-inline.cpp
#include "slang-ir-inline.h"

#include "core/slang-performance-profiler.h"
#include "slang-ir-specialize-address-space.h"
#include "slang-ir-ssa-simplification.h"
#include "slang/ir/slang-ir-util.h"

// This file provides general facilities for inlining function calls.

//
// A  *call site* is an individual `call` instruction (`IRCall`), and the *callee*
// for a given call site is whatever is being called. When the callee is a `func`
// (`IRFunc`) or a specialization of a `generic` that yields a `func`, *and* the
// function has a body, then inlinling is possible.
//
// Different inlining passes may apply different heuristics or rules to decide
// which call sites should be inlined (if possible). The rules may be based
// on user-supplied hints, or on optimization criteria like performance and
// code size.

#include "slang/ir/slang-ir-clone.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
/// Base type for inlining passes, providing shared/common functionality
struct InliningPassBase
{
    /// The module that we are optimizing/transforming
    IRModule* m_module = nullptr;

    HashSet<IRInst*>* m_modifiedFuncs = nullptr;

    /// Initialize an inlining pass to operate on the given `module`
    InliningPassBase(IRModule* module)
        : m_module(module)
    {
    }

    /// Consider all the call sites in the module for inlining
    bool considerAllCallSites() { return considerAllCallSitesRec(m_module->getModuleInst()); }

    bool considerCallSiteInFunc(IRFunc* func)
    {
        bool result = false;

        // Repeat until we run out of callees to inline.
        for (;;)
        {
            bool changed = false;

            // Collect all the call sites in the function.
            List<IRCall*> callsites;
            for (auto block : func->getBlocks())
            {
                for (auto inst : block->getChildren())
                {
                    if (auto call = as<IRCall>(inst))
                    {
                        callsites.add(call);
                    }
                }
            }

            // Consider each call site.
            for (auto call : callsites)
            {
                changed |= considerCallSite(call);
            }
            result |= changed;
            if (!changed)
                break;
        }
        return result;
    }

    /// Consider all call sites at or under `inst` for inlining
    bool considerAllCallSitesRec(IRInst* inst)
    {
        bool changed = false;

        if (auto func = as<IRFunc>(inst))
        {
            changed = considerCallSiteInFunc(func);
        }
        else if (auto call = as<IRCall>(inst))
        {
            considerCallSite(call);
        }

        // Recursively consider the children of inst.
        for (auto child : inst->getModifiableChildren())
        {
            changed |= considerAllCallSitesRec(child);
        }
        return changed;
    }

    // In order to inline a call site, we need certain information
    // to be present/available. Most notable is that the callee must
    // be known, and it must be in the form of an `IRFunc`.
    //
    // Since checking whether we *can* inline a call site involves
    // finding all of this information, we will use that opportunity
    // to package it all up in a `struct` that can be re-used when
    // we actually get around to inlining a call site.

    /// Information about a call site to be inlined
    struct CallSiteInfo
    {
        /// The call instruction.
        IRCall* call = nullptr;

        /// The function being called.
        ///
        /// For an inlinable call, this must be non-null and a valid function *definition* (with a
        /// body) for inlining to proceed.
        IRFunc* callee = nullptr;

        /// The specialization of the function, if any.
        ///
        /// For an inlineable call, this must be non-null if the function is generic, but may be
        /// null otherwise.
        IRSpecialize* specialize = nullptr;

        /// The generic being specialized.
        ///
        /// For an inlineable call, this must be be non-null if `specialize` is non-null.
        IRGeneric* generic = nullptr;
    };

    // With `CallSiteInfo` defined, we can now understand the
    // basic proces of considering a call site for inlining.

    /// Consider the given `call` site, and possibly inline it.
    bool considerCallSite(IRCall* call)
    {
        // We start by checking if inlining would even be possible,
        // since doing so collects information about the call site
        // that can simplify the following steps.
        //
        // If the call can't be inlined, there is nothing else
        // to consider and we bail out.
        //
        CallSiteInfo callSite;
        if (!canInline(call, callSite))
            return false;

        // If we've decided that we *can* inline the given call
        // site, we next need to check if we *should*. The rules
        // for when we should inline may vary by subclass,
        // so `shouldInline` is a virtual method.
        //
        if (!shouldInline(callSite))
            return false;

        // Finally, if we both *can* and *should* inline the
        // given call site, we hand off the a worker routine
        // that does the meat of the work.
        //
        if (m_modifiedFuncs)
        {
            if (auto parentFunc = getParentFunc(call))
                m_modifiedFuncs->add(parentFunc);
        }
        inlineCallSite(callSite);
        return true;
    }

    // Every subclas of `InliningPassBase` should provide its own
    // definition of `shouldInline`. We define a default implementation
    // here for the benefit of passes that might implement their
    // own logic for deciding what to inline, bypassing `considerCallSite`.

    /// Determine whether `callSite` should be inlined.
    virtual bool shouldInline(CallSiteInfo const& callSite)
    {
        SLANG_UNUSED(callSite);
        return false;
    }

    static bool hasGenericAsmInst(IRInst* func)
    {
        auto f = as<IRFunc>(getResolvedInstForDecorations(func));
        if (!f)
            return false;
        for (auto b : f->getBlocks())
        {
            if (as<IRGenericAsm>(b->getTerminator()))
                return true;
        }
        return false;
    }

    static IRInst* resolveLookups(IRInst* inst)
    {
        if (auto lookup = as<IRLookupWitnessMethod>(inst))
        {
            if (auto resolvedTable = as<IRWitnessTable>(resolveLookups(lookup->getWitnessTable())))
            {
                if (auto result = findWitnessTableEntry(resolvedTable, lookup->getRequirementKey()))
                    return result;
            }
        }

        return inst;
    }

    /// Determine whether `call` can be inlined, and if so write information about it to
    /// `outCallSite`
    bool canInline(IRCall* call, CallSiteInfo& outCallSite)
    {
        // We can start by writing the `call` instruction into our `CallSiteInfo`.
        //
        outCallSite.call = call;

        // Next we consider the callee.
        //
        IRInst* callee = resolveLookups(call->getCallee());

        // If the callee is a `specialize` instruction, then we
        // want to look at what is being specialized instead.
        //
        if (auto specialize = as<IRSpecialize>(callee))
        {
            // If the `specialize` is applied to something other
            // than a `generic` instruction, then we can't
            // inline the call site. This can happen for a
            // call to a generic method in an interface.
            //
            IRGeneric* generic = findSpecializedGeneric(specialize);
            if (!generic)
                return false;

            // If we have a `generic` instruction, then we
            // will look to see if we can determine what
            // it returns. If a result is found, that
            // will be used as the new callee for this
            // call site.
            //
            // If we can't identify the value that the generic
            // yields, then inlining isn't possible.
            //
            callee = findGenericReturnVal(generic);
            if (!callee)
                return false;

            // If we decide to inline this call, then the information
            // we've just extracted about generic specialization
            // will be relevant, so we write it to the `CallSiteInfo` now.
            //
            outCallSite.specialize = specialize;
            outCallSite.generic = generic;
        }

        // Once we've dispensed with any possible generic specialization
        // we will check if the callee is a `func` instruction (`IRFunc`).
        //
        // If it is not, then inlining isn't possible.
        //
        auto calleeFunc = as<IRFunc>(callee);
        if (!calleeFunc)
            return false;
        //
        // If the callee *is* a function, then we can update
        // the `CalleSiteInfo` with what we've found.
        //
        outCallSite.callee = calleeFunc;

        for (auto decor : callee->getDecorations())
        {
            switch (decor->getOp())
            {
            case kIROp_IntrinsicOpDecoration:
                return true;
            }
        }

        // We cannot inline a function that is defined by a generic asm inst.
        if (hasGenericAsmInst(callee))
            return false;

        // At this point the `CallSiteInfo` is complete and
        // could be used for inlining, but we have additional
        // checks to make.
        //
        // In particular, we should only go about inlining
        // a call site if the callee function is a full definition
        // in the IR (not just a declaration).
        //
        if (!isDefinition(calleeFunc))
            return false;

        // We cannot inline a call inside an `IRExpand`.
        // Because this will make the cfg inside the `IRExpand` too complex,
        // and our expand specialization logic isn't general enough to deal
        // with that yet.
        for (auto parent = call->getParent(); parent; parent = parent->getParent())
        {
            if (as<IRExpand>(parent))
                return false;
            if (as<IRGlobalValueWithCode>(parent))
                break;
        }

        // A call at the global scope (e.g. the initializer of a `static const`)
        // can only be inlined if the callee's body is valid at the global scope.
        // A body that works through a local variable would leave a `var` and its
        // stores at the global scope, which no target can emit. Such a call stays
        // a call; the global-constant legalization moves it into the functions
        // that use it, where it is inlined.
        if (!as<IRBlock>(call->getParent()) && !isInlinableAtGlobalScope(calleeFunc))
            return false;
        return true;
    }

    /// Determine whether the body of `callee` can be inlined at the global scope.
    static bool isInlinableAtGlobalScope(IRFunc* callee)
    {
        auto firstBlock = callee->getFirstBlock();
        if (!firstBlock || firstBlock->getNextBlock() || !as<IRReturn>(firstBlock->getTerminator()))
            return false;
        for (auto inst : firstBlock->getOrdinaryInsts())
        {
            // Debug markers do not introduce runtime side effects or local storage, and
            // `inlineSingleBlockFuncBody` does not clone them outside a function body.
            if (isDebugInfoInst(inst))
                continue;
            if (inst == firstBlock->getTerminator())
                continue;
            switch (inst->getOp())
            {
            case kIROp_Var:
            case kIROp_Load:
            case kIROp_Store:
                return false;
            default:
                if (inst->mightHaveSideEffects())
                    return false;
                break;
            }
        }
        return true;
    }

    // Find an existing debug function for the given function
    IRInst* findExistingDebugFunc(IRFunc* func)
    {
        if (auto debugFuncDecor = func->findDecoration<IRDebugFuncDecoration>())
        {
            return debugFuncDecor->getDebugFunc();
        }
        return nullptr;
    }

    struct DebugInlineInfo
    {
        IRInst* newDebugInlinedAt = nullptr;
        IRInst* calleeDebugFunc = nullptr;
    };

    // Insert the inline-site record before the call and restore the caller's scope after it.
    // Insert neither when the source line or either function's debug scope is unavailable.
    DebugInlineInfo emitCalleeDebugInlinedAt(IRCall* call, IRFunc* callee, IRBuilder& builder)
    {
        IRDebugLine* lastDebugLine = nullptr;

        if (!callee->findDecoration<IRDebugLocationDecoration>())
        {
            return DebugInlineInfo();
        }

        // Each block starts in its enclosing function's scope. Explicit scope instructions
        // assign a new current state; DebugNoScope clears it rather than popping a stack.
        // Consider two sibling calls: leaf(); leaf();. The restore after the first call
        // must stop this scan so the second call does not inherit the first inline chain.
        auto callerFunc = getParentFunc(call);
        IRInst* callerScope = callerFunc ? findExistingDebugFunc(callerFunc) : nullptr;
        IRInst* callDebugInlinedAt = nullptr;
        for (IRInst* inst = call->getPrevInst(); inst; inst = inst->getPrevInst())
        {
            if (as<IRDebugNoScope>(inst))
            {
                callerScope = nullptr;
                break;
            }
            if (auto scope = as<IRDebugScope>(inst))
            {
                callerScope = scope->getScope();
                callDebugInlinedAt = scope->getInlinedAt();
                break;
            }
        }

        // Find the last IRDebugLine to extract debug info.
        for (IRInst* inst = call->getPrevInst(); inst; inst = inst->getPrevInst())
        {
            if (auto debugLine = as<IRDebugLine>(inst))
            {
                lastDebugLine = debugLine;
                break;
            }
        }

        // Functions without a source location may have no IRDebugFuncDecoration.
        // Leave the scope unchanged when we cannot describe both sides of the inline call.
        auto calleeDebugFunc = findExistingDebugFunc(callee);
        if (!lastDebugLine || !callerScope || !calleeDebugFunc)
            return DebugInlineInfo();

        // Restore the state only when we can also describe the inlined region. A caller
        // without an inline chain needs a scope-only instruction, not DebugNoScope.
        builder.setInsertAfter(call);
        builder.emitDebugScope(callerScope, callDebugInlinedAt);
        builder.setInsertBefore(call);
        auto newDebugInlinedAt = builder.emitDebugInlinedAt(
            lastDebugLine->getLineStart(),
            lastDebugLine->getColStart(),
            lastDebugLine->getSource(),
            callerScope,
            callDebugInlinedAt);
        return DebugInlineInfo{newDebugInlinedAt, calleeDebugFunc};
    }

    /// Inline the given `callSite`, which is assumed to have been validated
    void inlineCallSite(CallSiteInfo const& callSite)
    {
        // Information about the call site, including
        // the `call` instruction and the callee `func`
        // should already have been computed and stored
        // in the `CallSiteInfo`.
        //
        IRCall* call = callSite.call;
        IRFunc* callee = callSite.callee;

        // We will use the existing IR cloning infrastructure to clone
        // the body of the callee, but we need to establish an
        // environment for cloning in which any parameters of
        // the callee are replaced with the matching arguments
        // at the call site.
        //
        IRCloneEnv env;

        // We also need an `IRBuilder` to construct the cloned IR,
        // and will set it up to insert before the `call` that
        // is going to be replaced.
        //
        IRBuilder builder(m_module);
        builder.setInsertBefore(call);

        // If callee is an intrinsic op, just issue that intrinsic and be done.
        if (auto intrinsicOpDecor = callee->findDecoration<IRIntrinsicOpDecoration>())
        {
            List<IRInst*> args;
            for (UInt i = 0; i < call->getArgCount(); i++)
                args.add(call->getArg(i));
            auto op = intrinsicOpDecor->getIntrinsicOp();
            if (op == kIROp_Nop)
            {
                SLANG_RELEASE_ASSERT(call->getArgCount() >= 1);
                call->replaceUsesWith(call->getArg(0));
            }
            else
            {
                auto newCall = builder.emitIntrinsicInst(
                    call->getFullType(),
                    op,
                    args.getCount(),
                    args.getBuffer());
                call->replaceUsesWith(newCall);
            }
            call->removeAndDeallocate();
            return;
        }

        // If the callee is a generic function, then we will
        // need to include the substitution of generic parameters
        // with their argument values in our cloning.
        //
        if (auto specialize = callSite.specialize)
        {
            auto generic = callSite.generic;

            // We start by establishing a mapping from the
            // generic parameters to the matching arguments.
            //
            Int argCounter = 0;
            for (auto param : generic->getParams())
            {
                SLANG_ASSERT(argCounter < (Int)specialize->getArgCount());
                auto arg = specialize->getArg(argCounter++);

                env.mapOldValToNew.add(param, arg);
            }
            SLANG_ASSERT(argCounter == (Int)specialize->getArgCount());

            // We also need to clone any instructions in the
            // body of the `generic` being specialized, since
            // these might construct types or constants that
            // reference the generic parameters.
            //
            auto body = generic->getFirstBlock();
            SLANG_ASSERT(!body->getNextBlock()); // All IR generics should have a single block.

            for (auto inst : body->getChildren())
            {
                if (inst == callee)
                {
                    // We don't want to create a clone of the callee
                    // function at the call site, since it would
                    // immediately become dead code when we inline
                    // its body.
                }
                else if (as<IRReturn>(inst))
                {
                    // We also don't want to clone any `return`
                    // instruction in the generic, since that is
                    // how they yield their result (which we
                    // already know is `callee`.
                }
                else
                {
                    // In the default case, we just clone the instruction
                    // from the body of the generic into the call site.
                    //
                    // TODO: This assumes that deduplication will work
                    // as intended, so in practice we might run into
                    // problems if we create new instances of IR types
                    // or constants that already exist.
                    //
                    cloneInst(&env, &builder, inst);
                }
            }
        }

        // Compared to dealing with generic parameters, the process
        // for dealing with value parameters is much simpler.
        //
        {
            // For each parameter of the callee function, we
            // insert a mapping into `env` from that parameter to the
            // matching argument at the call site.
            //
            Int argCounter = 0;
            for (auto param : callee->getParams())
            {
                SLANG_ASSERT(argCounter < (Int)call->getArgCount());
                auto arg = call->getArg(argCounter++);
                env.mapOldValToNew.add(param, arg);
            }
            SLANG_ASSERT(argCounter == (Int)call->getArgCount());
        }

        inlineFuncBody(callSite, &env, &builder);
    }

    // When instructions are cloned, with cloneInst no sourceLoc information is copied over by
    // default. Here we attempt some policy about copying sourceLocs when inlining.
    //
    // An assumption here is that [__unsafeForceInlineEarly] will not be in user code (when we have
    // more general inlining this will not follow).
    //
    // Therefore we probably *don't* want to copy sourceLoc from the original definition in the core
    // module because
    //
    // * That won't be much use to the user (they can't easily see the core module code currently
    // for example)
    // * That the definitions in the core module are currently 'mundane' and largely exist to flesh
    // out language features - such that
    //   their being in the core module would likely be surprising to users
    //
    // That being the case, we actually copy the call sites sourceLoc if it's defined, and only fall
    // back onto the originating loc, if that's not defined.
    //
    // We *could* vary behavior if we knew if the function was defined in the core module. There
    // doesn't appear to be a decoration for this. We could find out by looking at the source loc
    // and checking if it's in the range of the core module - this would actually be a fast and easy
    // but to do properly this way you'd want a way to mark that source range that would also work
    // across serialization.
    //
    // For now this punts on this, and just assumes [__unsafeForceInlineEarly] is not in user code.
    static void _setSourceLoc(IRInst* clonedInst, IRInst* srcInst, CallSiteInfo const& callSite)
    {
        SourceLoc sourceLoc;

        if (callSite.call->sourceLoc.isValid())
        {
            // Default to using the source loc at the call site
            sourceLoc = callSite.call->sourceLoc;
        }
        else if (srcInst->sourceLoc.isValid())
        {
            // If we don't have that copy the inst being cloned sourceLoc
            sourceLoc = srcInst->sourceLoc;
        }

        clonedInst->sourceLoc = sourceLoc;
    }
    static IRInst* _cloneInstWithSourceLoc(
        CallSiteInfo const& callSite,
        IRCloneEnv* env,
        IRBuilder* builder,
        IRInst* inst)
    {
        IRInst* clonedInst = cloneInst(env, builder, inst);
        _setSourceLoc(clonedInst, inst, callSite);
        return clonedInst;
    }

    /// Return whether `inst` is outside the body of any function, that is, at module scope or
    /// directly in the body block of a generic. A global variable's initializer block counts
    /// as a function body, because `moveGlobalVarInitializationToEntryPoints` later moves its
    /// code into a function. Consider `static int g = addOne(divisor);` with a `[ForceInline]`
    /// `addOne`: the locals of `addOne` keep their debug information in that function.
    static bool isOutsideFunctionBody(IRInst* inst)
    {
        for (auto parent = inst->getParent(); parent; parent = parent->getParent())
        {
            if (auto code = as<IRGlobalValueWithCode>(parent))
                return as<IRGeneric>(code) != nullptr;
        }
        return true;
    }

    /// Inline the body of the callee for `callSite`, for a callee that has only
    /// a single basic block.
    ///
    void inlineSingleBlockFuncBody(
        CallSiteInfo const& callSite,
        IRCloneEnv* env,
        IRBuilder* builder,
        IRInst* newDebugInlinedAt,
        IRInst* calleeDebugFunc)
    {
        auto call = callSite.call;
        auto callee = callSite.callee;

        // The callee had better have only a single basic block.
        //
        auto firstBlock = callee->getFirstBlock();
        SLANG_ASSERT(!firstBlock->getNextBlock());

        // We will loop over the instructions in the block and clone
        // them into the same basic block as the `call`.
        //
        builder->setInsertBefore(call);
        if (calleeDebugFunc && newDebugInlinedAt)
            builder->emitDebugScope(calleeDebugFunc, newDebugInlinedAt);

        // Along the way, we will detect any `return` instruction,
        // and remember the (clone of the) returned value.
        //
        IRInst* returnVal = nullptr;
        List<IRDebugInlinedAt*> debugInlinedInsts;
        // A call outside any function body, such as a `static const` initializer at module scope
        // or in the body block of an `IRGeneric`, gets no debug instructions from the callee.
        // Nothing would move them into a function later: `inlineGlobalValuesAndRemoveIfUnused`
        // copies a global instruction only into the functions that use it, and a `DebugValue`
        // has no users. A cloned `DebugValue` would keep its operand, such as a load of a uniform
        // parameter, alive outside any function.
        bool isCallOutsideFunction = isOutsideFunctionBody(call);
        SLANG_ASSERT(!isCallOutsideFunction || !newDebugInlinedAt);
        for (auto inst : firstBlock->getChildren())
        {
            if (isCallOutsideFunction && isDebugInfoInst(inst))
                continue;
            switch (inst->getOp())
            {
            default:
                _cloneInstWithSourceLoc(callSite, env, builder, inst);
                break;

            case kIROp_Param:
                // Parameters of the first block are the parameters of
                // the function itself, so we skip them rather than
                // clone them.
                //
                break;

            case kIROp_Return:
                // We expect to see only a single `return` instruction,
                // and when we see it we note the value being returned.
                //
                SLANG_ASSERT(!returnVal);
                returnVal = findCloneForOperand(env, inst->getOperand(0));
                break;

            case kIROp_DebugScope:
                {
                    auto scope =
                        as<IRDebugScope>(_cloneInstWithSourceLoc(callSite, env, builder, inst));
                    if (newDebugInlinedAt && !scope->getInlinedAt())
                    {
                        builder->setInsertBefore(scope);
                        auto replacement =
                            builder->emitDebugScope(scope->getScope(), newDebugInlinedAt);
                        replacement->sourceLoc = scope->sourceLoc;
                        scope->removeAndDeallocate();
                        builder->setInsertBefore(call);
                    }
                    break;
                }

            case kIROp_DebugInlinedAt:
                {
                    auto clonedInst = _cloneInstWithSourceLoc(callSite, env, builder, inst);
                    if (!as<IRDebugInlinedAt>(clonedInst)->isOuterInlinedPresent())
                        debugInlinedInsts.add(as<IRDebugInlinedAt>(clonedInst));
                    break;
                }
            }
        }
        // Extend each existing inline chain at its root to include this call site.
        for (auto inst : debugInlinedInsts)
        {
            if (newDebugInlinedAt && !inst->isOuterInlinedPresent())
            {
                builder->setInsertAfter(inst);
                auto newInlinedAt = builder->emitDebugInlinedAt(
                    inst->getLine(),
                    inst->getCol(),
                    inst->getFile(),
                    inst->getScope(),
                    newDebugInlinedAt);
                inst->replaceUsesWith(newInlinedAt);
                inst->removeAndDeallocate();
            }
        }
        // We are going to remove the original `call` now that the callee
        // has been inlined, but before we do that we need to replace
        // all uses of the `call` with whatever value was produced by the
        // inlined body of the callee.
        //
        if (returnVal)
        {
            call->replaceUsesWith(returnVal);
        }
        else
        {
            call->replaceUsesWith(builder->getVoidValue());
        }

        // Once the `call` has no uses, we can safely remove it.
        //
        call->removeAndDeallocate();
    }

    /// Inline the body of the callee for `callSite`.
    // Preserve explicit scope transitions while attaching this call's inline chain to
    // the callee's ordinary scopes and to the roots of its existing inline chains.
    // Consider outer() containing an already-inlined leaf(). After leaf() returns,
    // its restore selects outer() without an inline chain. When outer() is itself
    // inlined, that restore must acquire the new call's chain so subsequent locals
    // remain associated with this particular invocation of outer().
    void inlineFuncBody(CallSiteInfo const& callSite, IRCloneEnv* env, IRBuilder* builder)
    {
        auto callee = callSite.callee;
        auto call = callSite.call;

        auto debugInlineInfo = emitCalleeDebugInlinedAt(call, callee, *builder);

        // Collect all arguments that are pointers, so we can propagate their address
        // spaces to the cloned instructions after inlining.
        List<IRInst*> ptrArgList;
        for (UInt i = 0; i < call->getArgCount(); i++)
        {
            auto arg = call->getArg(i);
            if (as<IRPtrTypeBase>(arg->getDataType()))
                ptrArgList.add(arg);
        }

        // inlineCallSite already clones the generic's metadata into this environment.
        // Consider outer<T>() calling leaf<T>(), both early-inlined. Rebuilding outer's
        // DebugFunction here would give its entry scope a different identity from the
        // restored scope and local variables cloned through the environment below.
        debugInlineInfo.calleeDebugFunc = findCloneForOperand(env, debugInlineInfo.calleeDebugFunc);

        // If the callee consists of a single basic block *and* that block
        // ends with a `return` instruction, then we can apply a simple approach
        // to inlining that is compatible with any call site (including those
        // at the global scope).
        //
        auto firstBlock = callee->getFirstBlock();
        SLANG_ASSERT(firstBlock);
        if (!firstBlock->getNextBlock() && as<IRReturn>(firstBlock->getTerminator()))
        {
            inlineSingleBlockFuncBody(
                callSite,
                env,
                builder,
                debugInlineInfo.newDebugInlinedAt,
                debugInlineInfo.calleeDebugFunc);
        }
        else
        {
            // If the callee has multiple blocks, use the more complex inlining approach
            inlineMultipleBlockFuncBody(
                callSite,
                env,
                builder,
                debugInlineInfo.newDebugInlinedAt,
                debugInlineInfo.calleeDebugFunc);
        }

        // Propagate the address space from the argument to the cloned instructions.
        propagateAddressSpaceFromInsts(_Move(ptrArgList));
    }

    // Inline the body of the callee for `callSite`, for a callee that has multiple basic blocks.
    void inlineMultipleBlockFuncBody(
        CallSiteInfo const& callSite,
        IRCloneEnv* env,
        IRBuilder* builder,
        IRInst* newDebugInlinedAt,
        IRInst* calleeDebugFunc)
    {
        auto call = callSite.call;
        auto callee = callSite.callee;

        // If the callee has any non-trivial control flow (multiple basic blocks
        // and terminators other than `return`), we will need to split the control
        // flow of the caller at the block that contains `call`.
        //
        // For any of this to work, we have to assume that the `call` appears
        // in a basic block inside of a function (not, e.g., at the global scope).
        //
        auto callerBlock = callSite.call->getParent();
        SLANG_ASSERT(as<IRBlock>(callerBlock));
        auto callerFunc = callerBlock->getParent();
        SLANG_ASSERT(callerFunc);

        // As a fail-safe for release builds, if the above expectations are somehow
        // *not* met, we will fall back to not inlining the call at all.
        //
        if (!callerFunc)
        {
            return;
        }

        // We will create a new basic block block in the parent function that
        // will contain all the instructions that come *after* the `call`.
        //
        builder->setInsertInto(callerFunc);
        auto afterBlock = builder->createBlock();

        // Many operations (e.g. `cloneInst`) has define-before-use assumptions on the IR.
        // It is important to make sure we keep the ordering of blocks by inserting the
        // second half of the basic block right after `callerBlock`.
        afterBlock->insertAfter(callerBlock);
        afterBlock->sourceLoc = callSite.call->getNextInst()->sourceLoc;
        // Define a param in afterBlock to receive the return value from the call.
        builder->setInsertInto(afterBlock);

        IRInst* returnValParam = nullptr;
        if (callSite.call->getDataType()->getOp() != kIROp_VoidType)
            returnValParam = builder->emitParam(callSite.call->getDataType());

        // Move all insts after the call in `callerBlock` to `afterBlock`.
        {
            auto inst = callSite.call->getNextInst();
            while (inst)
            {
                auto next = inst->getNextInst();
                inst->removeFromParent();
                inst->insertAtEnd(afterBlock);
                inst = next;
            }
        }

        List<IRBlock*> clonedBlocks;
        for (auto calleeBlock : callee->getBlocks())
        {
            auto clonedBlock = builder->createBlock();
            clonedBlock->insertBefore(afterBlock);
            _setSourceLoc(clonedBlock, calleeBlock, callSite);
            env->mapOldValToNew[calleeBlock] = clonedBlock;
        }

        // Insert a branch into the cloned first block at the end of `callerBlock`.
        builder->setInsertInto(callerBlock);
        auto mainBlock = as<IRBlock>(env->mapOldValToNew.getValue(callee->getFirstBlock()));
        auto newBranch = builder->emitLoop(mainBlock, afterBlock, mainBlock);
        _setSourceLoc(newBranch, call, callSite);

        // Clone all basic blocks over to the call site.
        bool isFirstBlock = true;
        for (auto calleeBlock : callee->getBlocks())
        {
            auto clonedBlock = env->mapOldValToNew.getValue(calleeBlock);
            builder->setInsertInto(clonedBlock);
            // We will loop over the instructions of the each block,
            // and clone each of them appropriately.
            //
            for (auto inst : calleeBlock->getChildren())
            {
                if (inst->getOp() == kIROp_Param)
                {
                    // Parameters in the first block can be completely ignored
                    // because they have all been replaced via `env`.
                    if (isFirstBlock)
                    {
                        continue;
                    }
                }

                switch (inst->getOp())
                {
                default:
                    // The default value is to clone the instruction using
                    // the existing cloning infrastructure and the `env`
                    // we have already set up.
                    //
                    // SourceLoc information is copied if there is appropriate data available.
                    _cloneInstWithSourceLoc(callSite, env, builder, inst);
                    break;

                case kIROp_Return:
                    // A return is replaced with a branch into `afterBlock`
                    // to return the control flow to the location after the original `call`.
                    // We also need to note the (clone of the) value being
                    // returned, so that we can use it to replace the value
                    // of the original call.
                    //
                    {
                        auto returnedValue = findCloneForOperand(env, inst->getOperand(0));
                        auto returnBranch =
                            builder->emitBranch(afterBlock, returnValParam ? 1 : 0, &returnedValue);
                        _setSourceLoc(returnBranch, inst, callSite);
                    }
                    break;
                }
            }
            isFirstBlock = false;
        }
        // Attach the outer call to ordinary scopes restored inside the cloned callee.
        // Extend each existing inline chain at its root to include this call site.
        if (newDebugInlinedAt && callee->findDecoration<IRDebugLocationDecoration>())
        {
            for (auto calleeBlock : callee->getBlocks())
            {
                IRBlock* clonedBlock = as<IRBlock>(env->mapOldValToNew.getValue(calleeBlock));
                setInsertBeforeOrdinaryInst(builder, clonedBlock->getFirstOrdinaryInst());
                builder->emitDebugScope(calleeDebugFunc, newDebugInlinedAt);

                List<IRDebugScope*> scopesToInline;
                List<IRDebugInlinedAt*> debugInlinedAtToProcess;
                for (auto inst : clonedBlock->getChildren())
                {
                    if (auto scope = as<IRDebugScope>(inst))
                    {
                        if (!scope->getInlinedAt())
                            scopesToInline.add(scope);
                    }
                    if (auto inlinedAt = as<IRDebugInlinedAt>(inst))
                    {
                        if (!inlinedAt->isOuterInlinedPresent())
                        {
                            debugInlinedAtToProcess.add(inlinedAt);
                        }
                    }
                }
                for (auto scope : scopesToInline)
                {
                    builder->setInsertBefore(scope);
                    auto replacement =
                        builder->emitDebugScope(scope->getScope(), newDebugInlinedAt);
                    replacement->sourceLoc = scope->sourceLoc;
                    scope->removeAndDeallocate();
                }
                for (auto inlinedAt : debugInlinedAtToProcess)
                {
                    builder->setInsertAfter(inlinedAt);
                    auto newInlinedAt = builder->emitDebugInlinedAt(
                        inlinedAt->getLine(),
                        inlinedAt->getCol(),
                        inlinedAt->getFile(),
                        inlinedAt->getScope(),
                        newDebugInlinedAt);
                    inlinedAt->replaceUsesWith(newInlinedAt);
                    inlinedAt->removeAndDeallocate();
                }
            }
        }
        // If there was a `returnVal` instruction that established
        // the return value of the inlined function, then that value
        // should be used to replace any uses of the original call.
        //
        if (returnValParam)
        {
            call->replaceUsesWith(returnValParam);
        }
        else
        {
            call->replaceUsesWith(builder->getVoidValue());
        }

        // Once we've cloned the body of the callee in at the call site,
        // there is no reason to keep around the original `call` instruction,
        // so we remove it.
        //
        call->removeAndDeallocate();
    }
};

/// An inlining pass that inlines calls to `[unsafeForceInlineEarly]` functions
struct MandatoryEarlyInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    MandatoryEarlyInliningPass(IRModule* module)
        : Super(module)
    {
    }

    bool shouldInline(CallSiteInfo const& info)
    {
        if (info.callee->findDecoration<IRIntrinsicOpDecoration>())
            return true;

        if (info.callee->findDecoration<IRUnsafeForceInlineEarlyDecoration>())
            return true;
        return false;
    }
};


bool performMandatoryEarlyInlining(IRModule* module, HashSet<IRInst*>* modifiedFuncs)
{
    SLANG_PROFILE;

    MandatoryEarlyInliningPass pass(module);
    pass.m_modifiedFuncs = modifiedFuncs;
    return pass.considerAllCallSites();
}

// Return whether a call to `callee` may keep its `groupshared` parameters, which are `Workgroup`
// pointers, across the call boundary instead of being inlined away. Direct SPIR-V allows such a
// pointer parameter under the `VariablePointers` capability, so we keep the boundary for a
// `[noinline]` callee when the target already enables `SPV_KHR_variable_pointers`. We never enable
// the extension only to keep a boundary.
static bool canKeepGroupSharedParamsAcrossCall(TargetProgram* targetProgram, IRFunc* callee)
{
    return targetProgram->shouldEmitSPIRVDirectly() &&
           callee->findDecoration<IRNoInlineDecoration>() &&
           targetProgram->getTargetReq()->getTargetCaps().implies(
               CapabilityAtom::SPV_KHR_variable_pointers);
}

namespace
{ // anonymous

// Inlines calls whose parameter or result types need legalization before target emission.
struct TypeInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    TargetProgram* targetProgram;

    bool shouldInlineBorrowRefTypesForSPIRV = false;
    bool shouldInlineNonDefaultMatrixAggregatesForHLSL = false;

    TypeInliningPass(IRModule* module, TargetProgram* inTargetProgram)
        : Super(module), targetProgram(inTargetProgram)
    {
        if (targetProgram->shouldEmitSPIRVDirectly())
        {
            shouldInlineBorrowRefTypesForSPIRV = true;
        }
        auto target = targetProgram->getTargetReq()->getTarget();
        shouldInlineNonDefaultMatrixAggregatesForHLSL = target == CodeGenTarget::HLSL ||
                                                        target == CodeGenTarget::DXIL ||
                                                        target == CodeGenTarget::DXILAssembly;
    }

    // Returns whether a value type contains a matrix whose layout differs from the target default.
    // Matrix layouts are resolved before this pass. Only by-value struct fields and array elements
    // contribute to aggregate storage; pointers and resource handles do not.
    bool containsMatrixWithNonDefaultLayout(IRType* type)
    {
        if (auto matrixType = as<IRMatrixType>(type))
        {
            return getIntVal(matrixType->getLayout()) !=
                   targetProgram->getOptionSet().getMatrixLayoutMode();
        }
        if (auto arrayType = as<IRArrayTypeBase>(type))
            return containsMatrixWithNonDefaultLayout(arrayType->getElementType());
        if (auto structType = as<IRStructType>(type))
        {
            for (auto field : structType->getFields())
            {
                if (containsMatrixWithNonDefaultLayout(field->getFieldType()))
                    return true;
            }
        }
        return false;
    }

    // Returns whether an out/inout parameter needs inlining to preserve its matrix elements in DXC.
    bool doesHLSLAggregateParamRequireInlining(IRType* type)
    {
        if (!shouldInlineNonDefaultMatrixAggregatesForHLSL)
            return false;
        auto valueType = cast<IRPtrTypeBase>(type)->getValueType();
        if (!as<IRStructType>(valueType) && !as<IRArrayTypeBase>(valueType))
            return false;

        // DXC can reorder component accesses inside aggregate output parameters when a matrix
        // field's layout differs from its command-line default. Consider this example:
        //
        //     struct S { column_major float2x3 m; };
        //     void fill(out S s)
        //     {
        //         s.m = (float2x3)0;
        //         s.m[0][1] = 1;
        //         s.m[1][0] = 3;
        //     }
        //
        // With -Zpr, the caller reads 0 at [0][1] and 1 at [1][0], rather than 1 and 3.
        // Bare matrix parameters and ordinary aggregate copies work correctly. Inlining
        // these aggregate calls before DXC removes the faulty parameter copy without
        // changing the fields' storage layout or the default layout of other matrices.
        return containsMatrixWithNonDefaultLayout(valueType);
    }

    bool doesTypeRequireInline(IRType* type, IRInst* arg, IRFunc* callee)
    {
        // TODO(JS):
        // I guess there is a question here about what type around string requires
        // inlining.
        // For example if we had an array of strings etc.
        // For now we just consider just basic string types.
        const auto op = type->getOp();
        switch (op)
        {
        case kIROp_OutParamType:
            return doesHLSLAggregateParamRequireInlining(type);
        case kIROp_RefParamType:
            {
                if (callee->findDecoration<IRNoRefInlineDecoration>())
                    return false;
                return true;
            }
        case kIROp_BorrowInOutParamType:
            if (doesHLSLAggregateParamRequireInlining(type))
                return true;
            [[fallthrough]];
        case kIROp_BorrowInParamType:
            {
                if (shouldInlineBorrowRefTypesForSPIRV)
                {
                    if (!arg)
                        return true;

                    // If the argument is a refernece to a local variable "memory object",
                    // we don't need to inline.
                    auto rootAddr = getRootAddr(arg);
                    if (as<IRVar>(rootAddr) || as<IRGlobalVar>(rootAddr))
                        return false;

                    // Otherwise, we should inline the function before emitting SPIR-V,
                    // because:
                    // 1) SPIRV does not support expressing a function that takes a pointer
                    // parameter whose address space is not Function or Private.
                    // 2) SPIRV does not allow passing a pointer-typed argument that isn't a direct
                    // reference to a variable "memory object". For example, you cannot pass the
                    // result of an access chain to a pointer-typed parameter.
                    //
                    // Note that despite restriction rule (2) above, we still allow passing
                    // an access chain to a local variable to a function in the Slang IR, and we
                    // will introduce an additional copy when we emit SPIR-V. We do this to minimize
                    // inlining in the Slang IR, and introducing additional copy for things already
                    // in Function address space is generally less harmful.
                    return true;
                }
                return false;
            }
        case kIROp_StringType:
        case kIROp_NativeStringType:
        case kIROp_StringLiteralType:
            {
                return true;
            }
        default:
            break;
        }

        return false;
    }

    bool shouldInline(CallSiteInfo const& info)
    {
        auto callee = info.callee;

        if (doesTypeRequireInline(callee->getResultType(), nullptr, callee))
        {
            return true;
        }

        bool keepGroupSharedParams = canKeepGroupSharedParamsAcrossCall(targetProgram, callee);
        Index i = 0;
        for (auto param : callee->getParams())
        {
            bool isKeptGroupSharedParam =
                keepGroupSharedParams && as<IRGroupSharedRate>(param->getRate());
            if (!isKeptGroupSharedParam &&
                doesTypeRequireInline(callee->getParamType(UInt(i)), info.call->getArg(i), callee))
            {
                return true;
            }
            ++i;
        }

        return false;
    }
};

} // namespace

Result performTypeInlining(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
{
    SLANG_UNUSED(sink);

    TypeInliningPass pass(module, targetProgram);
    pass.considerAllCallSites();
    return SLANG_OK;
}

/// Inlines the calls whose callee has a parameter or a result of the type `StringLiteral`.
struct StringLiteralInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    StringLiteralInliningPass(IRModule* module)
        : Super(module)
    {
    }

    bool shouldInline(CallSiteInfo const& info)
    {
        // A function that calls itself has no last call to inline, so its calls stay, and the
        // check that follows the pass reports the instruction of the function that reads the
        // text of the parameter.
        auto callee = info.callee;
        return hasStringLiteralInSignature(callee) && !callsItself(callee);
    }

    /// Return whether `func` has a parameter or a result of the type `StringLiteral`.
    static bool hasStringLiteralInSignature(IRFunc* func)
    {
        if (func->getResultType()->getOp() == kIROp_StringLiteralType)
            return true;
        for (UInt i = 0; i < func->getParamCount(); i++)
        {
            if (func->getParamType(i)->getOp() == kIROp_StringLiteralType)
                return true;
        }
        return false;
    }

    /// Return whether `func` calls itself, or may call itself once its generic is specialized,
    /// directly or through the functions that it calls.
    bool callsItself(IRFunc* func)
    {
        // Inlining a function that does not call itself into another function adds no path
        // from a function to itself and removes none, so the answer for a function stays the
        // same while the pass runs. Inlining a call of a generic function specializes its
        // body, which turns a requirement of a type parameter into one of its implementations,
        // so `hasCallPathTo` counts such a requirement as a call of each implementation.
        if (auto known = m_callsItself.tryGetValue(func))
            return *known;
        HashSet<IRFunc*> visited;
        bool result = hasCallPathTo(func, func, visited);
        m_callsItself.add(func, result);
        return result;
    }

    /// Return the key of the requirement that `callee` looks up in the witness table that a
    /// parameter stands for, as the conformance of a type parameter is, and null for any other
    /// callee.
    static IRInst* findRequirementKeyOfTypeParam(IRInst* callee)
    {
        // Consider `T.again(text)` in `int bounce<T : IAgain>(StringLiteral text)`. The callee
        // is `lookupWitness(w, again)`, where `w` is the parameter of the generic that stands
        // for the conformance of `T`. A requirement that is itself generic adds a `specialize`
        // around the lookup, and a requirement of an associated type looks `w` up in another
        // witness table.
        while (auto specialize = as<IRSpecialize>(callee))
            callee = specialize->getBase();
        auto lookup = as<IRLookupWitnessMethod>(callee);
        if (!lookup)
            return nullptr;
        auto witnessTable = lookup->getWitnessTable();
        while (auto outerLookup = as<IRLookupWitnessMethod>(witnessTable))
            witnessTable = outerLookup->getWitnessTable();
        return as<IRParam>(witnessTable) ? lookup->getRequirementKey() : nullptr;
    }

    /// Return whether `calleeInst` is `target` or a function with a call path to it.
    static bool isOrHasCallPathTo(IRInst* calleeInst, IRFunc* target, HashSet<IRFunc*>& visited)
    {
        // The callee of a call that the pass inlines is a function, or a `specialize` of the
        // generic that holds one when the generics have not been specialized, so we look
        // through a `specialize` as `canInline` does. The entry of a witness table has the
        // same forms.
        auto callee = as<IRFunc>(getResolvedInstForDecorations(calleeInst));
        return callee && (callee == target || hasCallPathTo(callee, target, visited));
    }

    /// Return whether an implementation of the requirement `requirementKey` is `target` or a
    /// function with a call path to it.
    static bool implementationHasCallPathTo(
        IRInst* requirementKey,
        IRFunc* target,
        HashSet<IRFunc*>& visited)
    {
        // Each witness table that implements the requirement has an entry that uses the key,
        // so the uses of the key lead to every implementation in the program.
        for (auto use = requirementKey->firstUse; use; use = use->nextUse)
        {
            auto entry = as<IRWitnessTableEntry>(use->getUser());
            if (!entry || entry->getRequirementKey() != requirementKey)
                continue;
            if (isOrHasCallPathTo(entry->getSatisfyingVal(), target, visited))
                return true;
        }
        return false;
    }

    /// Return whether `from` calls `target`, or may call it once its generic is specialized,
    /// directly or through the functions that it calls. `visited` holds the functions whose
    /// calls have been looked at.
    static bool hasCallPathTo(IRFunc* from, IRFunc* target, HashSet<IRFunc*>& visited)
    {
        if (!visited.add(from))
            return false;
        for (auto block : from->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                auto call = as<IRCall>(inst);
                if (!call)
                    continue;

                // A requirement of a type parameter becomes one of its implementations when
                // the generic is specialized, which inlining a call of the generic does, so
                // such a call leads wherever an implementation of the requirement leads.
                auto calleeInst = resolveLookups(call->getCallee());
                bool leadsToTarget = false;
                if (auto requirementKey = findRequirementKeyOfTypeParam(calleeInst))
                    leadsToTarget = implementationHasCallPathTo(requirementKey, target, visited);
                else
                    leadsToTarget = isOrHasCallPathTo(calleeInst, target, visited);
                if (leadsToTarget)
                    return true;
            }
        }
        return false;
    }

    Dictionary<IRFunc*, bool> m_callsItself;
};

void performStringLiteralInlining(IRModule* module)
{
    StringLiteralInliningPass pass(module);
    pass.considerAllCallSites();
}

struct ForceInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    ForceInliningPass(IRModule* module)
        : Super(module)
    {
    }

    bool shouldInline(CallSiteInfo const& info)
    {
        if (info.callee->findDecoration<IRForceInlineDecoration>() ||
            info.callee->findDecoration<IRUnsafeForceInlineEarlyDecoration>() ||
            info.callee->findDecoration<IRIntrinsicOpDecoration>())
            return true;
        return false;
    }
};

void performForceInlining(IRModule* module)
{
    SLANG_PROFILE;

    ForceInliningPass pass(module);
    pass.considerAllCallSites();
}

bool performForceInlining(IRGlobalValueWithCode* func)
{
    ForceInliningPass pass(func->getModule());
    return pass.considerAllCallSitesRec(func);
}

struct PreAutoDiffForceInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    PreAutoDiffForceInliningPass(IRModule* module)
        : Super(module)
    {
    }

    Dictionary<IRInst*, bool> m_funcCanInline;

    bool shouldInline(CallSiteInfo const& info)
    {
        if (info.callee->findDecoration<IRUnsafeForceInlineEarlyDecoration>() ||
            info.callee->findDecoration<IRIntrinsicOpDecoration>())
            return true;
        bool hasForceInline = false;

        // TODO: Need to come up with a better way to track functions that can be inlined
        // pre-translation. Preferably this would be lowered as an associated attribute of the
        // function (just like the differentiability of functions).
        //
        bool allowPreTranslationInlining = true;
        traverseUsers<IRAnnotation>(
            info.callee,
            [&](IRAnnotation* annotation)
            {
                if (annotation->getTarget() == info.callee)
                    allowPreTranslationInlining = false;
            });

        // If we're inlining a specialized version, then check the specialize inst,
        // since that is what will have the annotations.
        //
        if (info.specialize)
            traverseUsers<IRAnnotation>(
                info.specialize,
                [&](IRAnnotation* annotation)
                {
                    if (annotation->getTarget() == info.specialize)
                        allowPreTranslationInlining = false;
                });

        for (auto decor : info.callee->getDecorations())
        {
            switch (decor->getOp())
            {
            case kIROp_UnsafeForceInlineEarlyDecoration:
            case kIROp_IntrinsicOpDecoration:
                return true;
            case kIROp_ForceInlineDecoration:
                hasForceInline = true;
                break;
                break;
            }
        }

        if (!hasForceInline || !allowPreTranslationInlining)
        {
            return false;
        }

        if (auto result = m_funcCanInline.tryGetValue(info.callee))
            return *result;
        bool canInline = true;
        for (auto block : info.callee->getBlocks())
        {
            for (auto inst : block->getChildren())
            {
                switch (inst->getOp())
                {
                // Avoid inlining functions that have derivative instructions.
                // TODO: Why?
                case kIROp_ForwardDifferentiate:
                case kIROp_BackwardDifferentiate:
                case kIROp_BackwardDifferentiatePrimal:
                case kIROp_BackwardDifferentiatePropagate:
                case kIROp_BackwardRemat:
                    canInline = false;
                    goto end;

                // Also avoid inlining functions with inline-asm instructions.
                case kIROp_SPIRVAsm:
                    canInline = false;
                    goto end;
                }
            }
        }
    end:;
        m_funcCanInline[info.callee] = canInline;
        return canInline;
    }
};

bool performPreAutoDiffForceInlining(IRGlobalValueWithCode* func)
{
    PreAutoDiffForceInliningPass pass(func->getModule());
    return pass.considerAllCallSitesRec(func);
}

bool performPreAutoDiffForceInlining(IRModule* module)
{
    PreAutoDiffForceInliningPass pass(module);
    return pass.considerAllCallSitesRec(module->getModuleInst());
}

// Defined in slang-ir-specialize-resource.cpp
bool isResourceType(IRType* type);
bool isIllegalGLSLParameterType(IRType* type);

/// An inlining pass that inlines calls functions that returns resources.
/// This is needed for glsl targets.
struct GLSLResourceReturnFunctionInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    GLSLResourceReturnFunctionInliningPass(IRModule* module)
        : Super(module)
    {
    }

    bool shouldInline(CallSiteInfo const& info)
    {
        if (isResourceType(info.callee->getResultType()))
        {
            return true;
        }
        for (auto param : info.callee->getParams())
        {
            if (isIllegalGLSLParameterType(param->getDataType()))
                return true;
            auto outType = as<IROutParamTypeBase>(param->getDataType());
            if (!outType)
                continue;
            auto outValueType = outType->getValueType();
            if (isResourceType(outValueType))
                return true;
        }
        return false;
    }
};

void performGLSLResourceReturnFunctionInlining(IRModule* module, TargetProgram* targetProgram)
{
    GLSLResourceReturnFunctionInliningPass pass(module);
    bool changed = true;

    while (changed)
    {
        changed = pass.considerAllCallSites();
        simplifyIR(module, nullptr, IRSimplificationOptions::getFast(targetProgram));
    }
}

struct IntrinsicFunctionInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    IntrinsicFunctionInliningPass(IRModule* module)
        : Super(module)
    {
    }

    bool shouldInline(CallSiteInfo const& info)
    {
        auto func = as<IRFunc>(getResolvedInstForDecorations(info.callee));
        if (!func)
            return false;
        auto returnInst = as<IRReturn>(func->getFirstBlock()->getTerminator());
        if (!returnInst)
            return false;

        // If a function body has only asm blocks + trivial insts (load/store),
        // this is considered as a pure asm function, and we can inline it.
        bool hasSpvAsm = false;
        for (auto inst = func->getFirstBlock()->getFirstOrdinaryInst(); inst != returnInst;
             inst = inst->getNextInst())
        {
            switch (inst->getOp())
            {
            case kIROp_SPIRVAsmOperandInst:
            case kIROp_SPIRVAsm:
                hasSpvAsm = true;
                continue;
            case kIROp_Load:
            case kIROp_LoadFromUninitializedMemory:
            case kIROp_Swizzle:
            case kIROp_Store:
                continue;
            default:
                return false;
            }
        }
        return hasSpvAsm;
    }
};

void performIntrinsicFunctionInlining(IRModule* module)
{
    IntrinsicFunctionInliningPass pass(module);
    bool changed = true;

    while (changed)
    {
        changed = pass.considerAllCallSites();
    }
}

struct CustomInliningPass : InliningPassBase
{
    typedef InliningPassBase Super;

    CustomInliningPass(IRModule* module)
        : Super(module)
    {
    }

    bool shouldInline(CallSiteInfo const&) { return true; }
};

bool inlineCall(IRCall* call)
{
    CustomInliningPass pass(call->getModule());
    return pass.considerCallSite(call);
}

} // namespace Slang
