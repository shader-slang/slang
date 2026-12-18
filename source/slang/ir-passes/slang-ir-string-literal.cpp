// slang-ir-string-literal.cpp
//
// The passes in this file give a `StringLiteral` its meaning in the IR, which is a text that is
// known when the program is compiled. A target that has no strings when the program runs first
// gives every `String` value the type `StringLiteral`. A conversion of such a text to another
// string type is a `castStringLiteral`. Inlining makes its operand the literal of the calling
// code, `foldStringLiteralCasts` replaces the cast by a literal, and `checkStringLiteralCasts`
// reports each cast that is left, whose operand leads back to no literal.
#include "slang-ir-string-literal.h"

#include "slang-ir-dominators.h"
#include "slang-ir-simplify-cfg.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

void replaceStringTypeOfValues(IRModule* module, IRType* newType)
{
    IRBuilder builder(module);
    auto stringType = builder.getStringType();

    // A string literal is a constant that the module shares between the code and the
    // decorations, such as the name hint of a function, and a pass that runs later asks the
    // builder for the literal of the type `String` again. The literal therefore keeps its
    // type, and every other use of the type is the type of a value. We collect the uses
    // before replacing any, because a replacement changes the list of uses.
    List<IRUse*> typeUses;
    for (auto use = stringType->firstUse; use; use = use->nextUse)
    {
        auto user = use->getUser();
        if (as<IRStringLit>(user) && use == &user->typeUse)
            continue;
        typeUses.add(use);
    }
    builder.setInsertInto(module->getModuleInst());
    for (auto use : typeUses)
        builder.replaceOperand(use, newType);
}

void replaceStringTypeWithStringLiteralType(IRModule* module)
{
    IRBuilder builder(module);
    auto stringType = builder.getStringType();
    auto stringLiteralType = builder.getStringLiteralType();

    // A literal of the type `String` that code uses is a value of that type as well. The
    // literal itself keeps its type (see `replaceStringTypeOfValues`), so each use as a value
    // gets the literal of the type `StringLiteral` that has the same text. Every use is a
    // value, except for the operand of a decoration or an attribute, which describes the
    // program instead of computing anything.
    List<IRUse*> valueUses;
    for (auto typeUse = stringType->firstUse; typeUse; typeUse = typeUse->nextUse)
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
    builder.setInsertInto(module->getModuleInst());
    for (auto use : valueUses)
    {
        auto text = cast<IRStringLit>(use->get())->getStringSlice();
        builder.replaceOperand(use, builder.getStringValue(stringLiteralType, text));
    }

    replaceStringTypeOfValues(module, stringLiteralType);
}

void replaceGetNativeStrWithCastStringLiteral(IRModule* module)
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
            builder.emitIntrinsicInst(nativeStringType, kIROp_CastStringLiteral, 1, &operand);
        cast->sourceLoc = conversion->sourceLoc;
        conversion->replaceUsesWith(cast);
        conversion->removeAndDeallocate();
    }
}

/// Add every `castStringLiteral` at or under `inst` to `outCasts`. A cast is in a function
/// body, or in the module itself when it is the initial value of a constant.
static void collectStringLiteralCasts(IRInst* inst, List<IRInst*>& outCasts)
{
    for (auto child : inst->getDecorationsAndChildren())
    {
        if (child->getOp() == kIROp_CastStringLiteral)
            outCasts.add(child);
        collectStringLiteralCasts(child, outCasts);
    }
}

/// Replace each block parameter of the type `StringLiteral` that every branch to its block
/// gives one value by that value. Returns true if changed.
static bool removeTrivialStringLiteralParams(IRModule* module)
{
    IRBuilder builder(module);
    auto stringLiteralType = builder.getStringLiteralType();

    // The uses of the type lead to the parameters, and those to their blocks and functions.
    // We collect them before replacing any parameter, because a replacement changes the list
    // of uses.
    HashSet<IRBlock*> blocksWithParam;
    List<IRGlobalValueWithCode*> funcs;
    for (auto use = stringLiteralType->firstUse; use; use = use->nextUse)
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

void foldStringLiteralCasts(IRModule* module)
{
    IRBuilder builder(module);

    // Inlining a call of a function with more than one block makes the result of the call a
    // parameter of the block that follows it, and each `return` a branch that passes its
    // value. Consider:
    //
    //     StringLiteral note(StringLiteral text, bool count)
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
    // of a `String` constant to `StringLiteral` and on to `NativeString`, so we do both until
    // nothing changes.
    for (;;)
    {
        bool changed = removeTrivialStringLiteralParams(module);

        List<IRInst*> casts;
        collectStringLiteralCasts(module->getModuleInst(), casts);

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

Result checkStringLiteralCasts(IRModule* module, DiagnosticSink* sink)
{
    List<IRInst*> casts;
    collectStringLiteralCasts(module->getModuleInst(), casts);

    for (auto cast : casts)
    {
        // Folding removes a cast between two values of one type, so a cast whose result is a
        // `StringLiteral` converts a `String` of a host target, which is a string that the
        // program computes. We look at the result because `lowerStringType` has replaced the
        // type of such an operand. Every other cast reads a `StringLiteral` that leads back to
        // no literal.
        if (cast->getDataType()->getOp() == kIROp_StringLiteralType)
        {
            sink->diagnose(Diagnostics::StringToStringLiteralConversionOfComputedString{
                .location = cast->sourceLoc,
            });
        }
        else
        {
            sink->diagnose(Diagnostics::StringLiteralTextNotKnown{
                .location = cast->sourceLoc,
            });
        }
    }
    return casts.getCount() ? SLANG_FAIL : SLANG_OK;
}

} // namespace Slang
