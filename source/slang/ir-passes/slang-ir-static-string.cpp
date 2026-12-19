// slang-ir-static-string.cpp
//
// The passes in this file give a `StaticString` its form in the program that a target runs. The
// value of a `StaticString` is always the text of a string literal of the program. A target that
// has pointers represents it as a pointer to the bytes of that text, which is what a
// `NativeString` is, so `lowerStaticStringType` replaces the type by `NativeString`. A target
// without such pointers has no form for the value, so each conversion of one, which is a
// `castStaticString`, has to lead back to a literal: inlining makes its operand the literal of
// the calling code, `foldStaticStringCasts` replaces the cast by a literal, and
// `checkStaticStringCasts` reports each cast that is left. A target that has no strings when
// the program runs first gives every `String` value the type `StaticString`.
#include "slang-ir-static-string.h"

#include "slang-ir-dominators.h"
#include "slang-ir-simplify-cfg.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

void replaceStringTypeOfValues(IRModule* module, IRType* oldType, IRType* newType)
{
    // The builder keeps one instruction for each constant and finds it in a table by its
    // opcode, its type and its value (`_findOrEmitConstant`), which `replaceOperand` does not
    // update. A string literal whose type we replaced here would stay in the table under its
    // old type, and the builder would make a second instruction for the literal of the new
    // type that has the same text. A literal therefore keeps its type: the callers give each
    // use of a literal as a value another instruction, and the literals that are left are
    // operands of decorations, such as the name hint of a function. Every other use of the
    // type is the type of a value. We collect the uses before replacing any, because a
    // replacement changes the list of uses.
    List<IRUse*> typeUses;
    for (auto use = oldType->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        if (as<IRStringLit>(user) && use == &user->typeUse)
            continue;
        typeUses.add(use);
    }
    IRBuilder builder(module);
    builder.setInsertInto(module->getModuleInst());
    for (auto use : typeUses)
        builder.replaceOperand(use, newType);
}

/// Replace each use of a string literal of the type `oldType` as a value by the literal of the
/// type `newType` that has the same text.
static void replaceStringLiteralsUsedAsValues(IRModule* module, IRType* oldType, IRType* newType)
{
    // A literal keeps its type (see `replaceStringTypeOfValues`), so a use of it as a value
    // gets the literal of the new type. Every use is a value, except for the operand of a
    // decoration or an attribute, which describes the program instead of computing anything.
    List<IRUse*> valueUses;
    for (auto typeUse = oldType->firstUse; typeUse; typeUse = typeUse->nextUse)
    {
        auto literal = as<IRStringLit>(typeUse->getUser());
        if (!literal || typeUse != &literal->typeUse)
            continue;
        for (auto use = literal->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (!as<IRDecoration>(user) && !as<IRAttr>(user))
                valueUses.add(use);
        }
    }
    IRBuilder builder(module);
    builder.setInsertInto(module->getModuleInst());
    for (auto use : valueUses)
    {
        auto text = cast<IRStringLit>(use->get())->getStringSlice();
        builder.replaceOperand(use, builder.getStringValue(newType, text));
    }
}

void replaceStringTypeWithStaticStringType(IRModule* module)
{
    IRBuilder builder(module);
    auto stringType = builder.getStringType();
    auto staticStringType = builder.getStaticStringType();
    replaceStringLiteralsUsedAsValues(module, stringType, staticStringType);
    replaceStringTypeOfValues(module, stringType, staticStringType);
}

void replaceGetNativeStrWithCastStaticString(IRModule* module)
{
    IRBuilder builder(module);
    auto nativeStringType = builder.getNativeStringType();

    // The result of a `getNativeStr` is a `NativeString`, so the uses of that type lead to
    // every such instruction. We collect them before replacing any, because a replacement
    // changes the list of uses.
    List<IRInst*> conversions;
    for (auto use = nativeStringType->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        if (user->getOp() == kIROp_GetNativeStr && use == &user->typeUse)
            conversions.add(user);
    }
    for (auto conversion : conversions)
    {
        auto operand = conversion->getOperand(0);
        builder.setInsertBefore(conversion);
        auto cast =
            builder.emitIntrinsicInst(nativeStringType, kIROp_CastStaticString, 1, &operand);
        cast->sourceLoc = conversion->sourceLoc;
        conversion->replaceUsesWith(cast);
        conversion->removeAndDeallocate();
    }
}

/// Add every `castStaticString` at or under `inst` to `outCasts`. A cast is in a function
/// body, or in the module itself when it is the initial value of a constant.
static void collectStaticStringCasts(IRInst* inst, List<IRInst*>& outCasts)
{
    for (auto child : inst->getDecorationsAndChildren())
    {
        if (child->getOp() == kIROp_CastStaticString)
            outCasts.add(child);
        collectStaticStringCasts(child, outCasts);
    }
}

/// Replace each block parameter of the type `StaticString` that every branch to its block
/// gives one value by that value. Returns true if changed.
static bool removeTrivialStaticStringParams(IRModule* module)
{
    IRBuilder builder(module);
    auto staticStringType = builder.getStaticStringType();

    // The uses of the type lead to the parameters, and those to their blocks and functions.
    // We collect them before replacing any parameter, because a replacement changes the list
    // of uses.
    HashSet<IRBlock*> blocksWithParam;
    List<IRGlobalValueWithCode*> funcs;
    for (auto use = staticStringType->firstUse; use; use = use->nextUse)
    {
        auto param = as<IRParam>(use->getUser());
        if (!param || use != &param->typeUse)
            continue;
        auto block = cast<IRBlock>(param->getParent());
        blocksWithParam.add(block);
        auto func = cast<IRGlobalValueWithCode>(block->getParent());
        if (!funcs.contains(func))
            funcs.add(func);
    }

    // `removeTrivialPhiParams` takes a block that the first block of its function leads to,
    // which the blocks in the post-order of the function are, and not the first block itself,
    // whose parameters are those of the function.
    bool changed = false;
    for (auto func : funcs)
    {
        for (auto block : getPostorder(func))
        {
            if (block != func->getFirstBlock() && blocksWithParam.contains(block))
                changed |= removeTrivialPhiParams(block);
        }
    }
    return changed;
}

void foldStaticStringCasts(IRModule* module)
{
    IRBuilder builder(module);

    // Inlining a call of a function with more than one block makes the result of the call a
    // parameter of the block that follows it, and each `return` a branch that passes its
    // value. Consider:
    //
    //     StaticString note(StaticString text, bool count)
    //     {
    //         if (count)
    //             gCount++;
    //         return text;
    //     }
    //     ... String s = note("noted", true); ...
    //
    // The cast of the result reads the parameter, and the one `return` gives it the literal,
    // so we replace such a parameter by its value before we fold. The value of a parameter can
    // be a cast, and the operand of a cast can be a parameter or a cast, as in the conversion
    // of a `String` constant to `StaticString` and on to `NativeString`, so we do both until
    // nothing changes. A round that changes something removes a block parameter or a cast, and
    // neither step adds one, so the loop ends.
    for (;;)
    {
        bool changed = removeTrivialStaticStringParams(module);

        List<IRInst*> casts;
        collectStaticStringCasts(module->getModuleInst(), casts);

        for (auto cast : casts)
        {
            auto operand = cast->getOperand(0);
            auto type = cast->getDataType();
            IRInst* folded = nullptr;
            if (operand->getDataType() == type)
                folded = operand;
            else if (auto literal = as<IRStringLit>(operand))
                folded = builder.getStringValue(type, literal->getStringSlice());
            if (!folded)
                continue;
            cast->replaceUsesWith(folded);
            cast->removeAndDeallocate();
            changed = true;
        }
        if (!changed)
            break;
    }
}

void lowerStaticStringType(IRModule* module)
{
    IRBuilder builder(module);
    auto staticStringType = builder.getStaticStringType();
    auto nativeStringType = builder.getNativeStringType();

    // A conversion of a literal is a literal of the other type, which costs nothing when the
    // program runs, so those are folded first.
    foldStaticStringCasts(module);

    // Consider host code that selects a text when the program runs:
    //
    //     String describe(bool flag)
    //     {
    //         StaticString name = flag ? "yes" : "no";
    //         return name;
    //     }
    //
    // `name` is a pointer to the bytes of one of the two literals. The conversion to
    // `NativeString` is that pointer, and the conversion to `String`, which only a host target
    // has, is a `makeString` of it, which copies the bytes into a new string as it does for
    // every other `NativeString`. A cast whose operand is no `StaticString` converts a
    // `String` that the program computes, which has no literal to point to; it stays, and
    // `checkStaticStringCasts` reports it.
    List<IRInst*> casts;
    collectStaticStringCasts(module->getModuleInst(), casts);
    for (auto cast : casts)
    {
        auto operand = cast->getOperand(0);
        if (operand->getDataType() != staticStringType)
            continue;
        IRInst* pointer = operand;
        if (cast->getDataType() != nativeStringType)
        {
            SLANG_ASSERT(cast->getDataType()->getOp() == kIROp_StringType);
            builder.setInsertBefore(cast);
            pointer = builder.emitMakeString(operand);
            pointer->sourceLoc = cast->sourceLoc;
        }
        cast->replaceUsesWith(pointer);
        cast->removeAndDeallocate();
    }

    replaceStringLiteralsUsedAsValues(module, staticStringType, nativeStringType);
    replaceStringTypeOfValues(module, staticStringType, nativeStringType);
}

Result checkStaticStringCasts(IRModule* module, DiagnosticSink* sink)
{
    List<IRInst*> casts;
    collectStaticStringCasts(module->getModuleInst(), casts);

    for (auto cast : casts)
    {
        // A cast of a `StaticString` is left on a target that has no form for the value, where
        // its operand leads back to no literal. A target that has one lowers every such cast
        // (see `lowerStaticStringType`), so a cast of anything else is the conversion of a
        // `String` that a host program computes.
        if (cast->getOperand(0)->getDataType()->getOp() == kIROp_StaticStringType)
        {
            sink->diagnose(Diagnostics::StaticStringTextNotKnown{
                .location = cast->sourceLoc,
            });
        }
        else
        {
            sink->diagnose(Diagnostics::StringToStaticStringConversionOfComputedString{
                .location = cast->sourceLoc,
            });
        }
    }
    return casts.getCount() ? SLANG_FAIL : SLANG_OK;
}

} // namespace Slang
