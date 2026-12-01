#include "slang-ir-check-recursion.h"

#include "slang/ir/slang-ir-util.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{
// True for the functions the force-inline passes expand at each call site. This mirrors
// ForceInliningPass::shouldInline's decoration set except for IRIntrinsicOpDecoration, which
// is deliberately omitted here: an intrinsic-op function is a synthesized definition with no
// lowered body, so it cannot close a recursion cycle.
static bool isForceInlinedFunc(IRFunc* func)
{
    return func->findDecoration<IRForceInlineDecoration>() != nullptr ||
           func->findDecoration<IRUnsafeForceInlineEarlyDecoration>() != nullptr;
}

bool checkTypeRecursionImpl(
    HashSet<IRInst*>& checkedTypes,
    HashSet<IRInst*>& stack,
    IRInst* type,
    IRInst* field,
    DiagnosticSink* sink)
{
    auto visitElementType = [&](IRInst* elementType, IRInst* field) -> bool
    {
        if (!stack.add(elementType))
        {
            if (sink)
                sink->diagnose(Diagnostics::RecursiveType{
                    .typeName = type,
                    .location = (field ? field : type)->sourceLoc,
                });
            return false;
        }
        if (checkedTypes.add(elementType))
            checkTypeRecursionImpl(checkedTypes, stack, elementType, field, sink);
        stack.remove(elementType);
        return true;
    };
    if (auto arrayType = as<IRArrayTypeBase>(type))
    {
        return visitElementType(arrayType->getElementType(), field);
    }
    else if (auto structType = as<IRStructType>(type))
    {
        for (auto sfield : structType->getFields())
            if (!visitElementType(sfield->getFieldType(), sfield))
                return false;
    }
    return true;
}

bool isTypeRecursive(IRType* type)
{
    HashSet<IRInst*> checkedTypes;
    HashSet<IRInst*> stack;
    stack.add(type);
    return !checkTypeRecursionImpl(checkedTypes, stack, type, nullptr, nullptr);
}

void checkTypeRecursion(HashSet<IRInst*>& checkedTypes, IRInst* type, DiagnosticSink* sink)
{
    HashSet<IRInst*> stack;
    if (checkedTypes.add(type))
    {
        stack.add(type);
        checkTypeRecursionImpl(checkedTypes, stack, type, nullptr, sink);
    }
}

void checkForRecursiveTypes(IRModule* module, DiagnosticSink* sink)
{
    HashSet<IRInst*> checkedTypes;
    for (auto globalInst : module->getGlobalInsts())
    {
        switch (globalInst->getOp())
        {
        case kIROp_StructType:
            {
                checkTypeRecursion(checkedTypes, globalInst, sink);
            }
            break;
        default:
            break;
        }
    }
}

void checkFunctionRecursionImpl(
    HashSet<IRFunc*>& checkedFuncs,
    HashSet<IRFunc*>& callStack,
    IRFunc* func,
    DiagnosticSink* sink,
    bool forceInlinedRecursionOnly)
{
    // This function returns nothing: after a recursion cycle is diagnosed it stops scanning
    // the current function, but the module-level walk continues with the next function.
    for (auto block : func->getBlocks())
    {
        for (auto inst : block->getChildren())
        {
            auto callInst = as<IRCall>(inst);
            if (!callInst)
                continue;
            auto callee = as<IRFunc>(callInst->getCallee());
            if (!callee)
                continue;
            // CPU codegen allows recursion, so the walk only follows force-inlined callees: a
            // cycle found this way consists entirely of force-inlined functions, the one shape
            // whose body expansion never terminates.
            if (forceInlinedRecursionOnly && !isForceInlinedFunc(callee))
                continue;
            if (!callStack.add(callee))
            {
                if (forceInlinedRecursionOnly)
                {
                    sink->diagnose(Diagnostics::ForceInlinedFunctionCannotBeRecursive{
                        .callee = callee,
                        .location = callInst->sourceLoc});
                }
                else
                {
                    sink->diagnose(Diagnostics::UnsupportedRecursion{
                        .callee = callee,
                        .location = callInst->sourceLoc});
                }
                return;
            }
            if (checkedFuncs.add(callee))
                checkFunctionRecursionImpl(
                    checkedFuncs,
                    callStack,
                    callee,
                    sink,
                    forceInlinedRecursionOnly);
            callStack.remove(callee);
        }
    }
}

void checkFunctionRecursion(
    HashSet<IRFunc*>& checkedFuncs,
    IRFunc* func,
    DiagnosticSink* sink,
    bool forceInlinedRecursionOnly)
{
    HashSet<IRFunc*> callStack;
    if (checkedFuncs.add(func))
    {
        callStack.add(func);
        checkFunctionRecursionImpl(checkedFuncs, callStack, func, sink, forceInlinedRecursionOnly);
    }
}

void checkForRecursiveFunctions(IRModule* module, TargetRequest* target, DiagnosticSink* sink)
{
    HashSet<IRFunc*> checkedFuncsForRecursionDetection;
    for (auto globalInst : module->getGlobalInsts())
    {
        switch (globalInst->getOp())
        {
        case kIROp_Func:
            if (!isCPUTarget(target))
            {
                checkFunctionRecursion(
                    checkedFuncsForRecursionDetection,
                    as<IRFunc>(globalInst),
                    sink,
                    false);
            }
            else if (isForceInlinedFunc(as<IRFunc>(globalInst)))
            {
                // CPU codegen allows recursion, but a force-inlined callee's body is expanded
                // at each call site, so a recursion cycle among force-inlined functions never
                // terminates the inline fixpoint. Those cycles are diagnosed here too, on
                // CPU targets; other targets catch them in the general walk above. Walking
                // only from force-inlined roots is complete: every member of such a cycle is
                // itself a force-inlined top-level function, so each cycle is reached from
                // its own members.
                checkFunctionRecursion(
                    checkedFuncsForRecursionDetection,
                    as<IRFunc>(globalInst),
                    sink,
                    true);
            }
            break;
        default:
            break;
        }
    }
}

} // namespace Slang
