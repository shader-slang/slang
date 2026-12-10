#include "slang-ir-lower-generate-and-map-array.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"

// This file turns the `generateArray` and `mapArray` instructions into loops.
//
// Each instruction stands for "call this function once per element and collect the results in
// an array". The instructions exist so that the code that builds an array never holds one that
// is only partly initialized, and so that the passes before this one, derivative generation in
// particular, see the operation as a whole. We replace an instruction with:
//
// * a variable for the result array,
// * a loop over the element indices, whose body calls the element function and stores its
//   result into the variable, and
// * a load of the variable, which takes the place of the instruction.
//
// `lowerToLoop` does that for one instruction and splits the instruction's block to make room
// for the loop. Because of the split, `lowerGenerateAndMapArrayUnder` collects the
// instructions under a function or module before it rewrites any of them.
//
// The pass runs at two stages. The dynamic-dispatch specialization follows `call`
// instructions, so it runs the pass on each function it analyzes. The back end then runs the
// pass on the whole module, after the derivative functions are generated, for the functions
// that specialization did not reach.

namespace Slang
{
namespace
{

/// Add every `generateArray` and `mapArray` instruction under `parent` to `outInsts`.
void collectGenerateAndMapArrayInsts(IRInst* parent, List<IRInst*>& outInsts)
{
    switch (parent->getOp())
    {
    case kIROp_GenerateArray:
    case kIROp_MapArray:
        outInsts.add(parent);
        return;
    default:
        break;
    }
    for (auto child : parent->getChildren())
        collectGenerateAndMapArrayInsts(child, outInsts);
}

/// Replace `inst` with a loop that stores `elementFunc(funcThis, argument)` into each element of
/// a new array, where `argument` is element `i` of `sourceArray`, or `i` itself when there is no
/// `sourceArray`. `funcThis` is null when `elementFunc` is not called on an object. Return
/// whether `inst` was replaced.
bool lowerToLoop(IRInst* inst, IRInst* sourceArray, IRInst* elementFunc, IRInst* funcThis)
{
    // An array without a statically known length has no element count to loop over. `map` and
    // `generate` reject such an array with a `static_assert`, which is checked after this pass,
    // so we leave the instruction in place for that diagnostic.
    auto arrayType = as<IRArrayType>(inst->getDataType());
    if (!arrayType)
        return false;

    // Consider this example:
    //
    //     let %mapped : Array(Float, 4) = mapArray(%values, %addHalf)
    //
    // We turn it into the loop that lowering produces for
    // `for (int index = 0; index < 4; ++index) result[index] = addHalf(values[index]);`:
    //
    //     let %result : Ptr(Array(Float, 4)) = var
    //     loop(%head, %after, %continue, 0)
    //   %head(%index : Int):
    //     ifElse(cmpLT(%index, 4), %body, %after, %body)
    //   %body:
    //     store(getElementPtr(%result, %index), call %addHalf(getElement(%values, %index)))
    //     unconditionalBranch(%continue)
    //   %continue:
    //     unconditionalBranch(%head, add(%index, 1))
    //   %after:
    //     let %mapped : Array(Float, 4) = load(%result)
    //
    // where `%after` holds the instructions that followed `mapArray` in its block.
    IRBuilder builder(inst);
    builder.setInsertBefore(inst);
    IRBuilderSourceLocRAII sourceLocScope(&builder, inst->sourceLoc);

    auto resultVar = builder.emitVar(arrayType);
    builder.addNameHintDecoration(resultVar, UnownedStringSlice("result"));

    auto intType = builder.getIntType();
    IRInst* elementCount = arrayType->getElementCount();
    if (elementCount->getDataType() != intType)
        elementCount = builder.emitCast(intType, elementCount);

    auto block = cast<IRBlock>(inst->getParent());
    auto afterBlock = splitBlockAt(builder.getInsertLoc());
    auto headBlock = builder.createBlock();
    auto bodyBlock = builder.createBlock();
    auto continueBlock = builder.createBlock();
    headBlock->insertAfter(block);
    bodyBlock->insertAfter(headBlock);
    continueBlock->insertAfter(bodyBlock);
    afterBlock->insertAfter(continueBlock);

    builder.setInsertInto(block);
    IRInst* firstIndex = builder.getIntValue(intType, 0);
    builder.emitLoop(headBlock, afterBlock, continueBlock, 1, &firstIndex);

    builder.setInsertInto(headBlock);
    auto index = builder.emitParam(intType);
    builder.addNameHintDecoration(index, UnownedStringSlice("index"));
    builder.emitLoopTest(builder.emitLess(index, elementCount), bodyBlock, afterBlock);

    builder.setInsertInto(bodyBlock);
    auto elementPtr = builder.emitElementAddress(resultVar, index);
    List<IRInst*> args;
    if (funcThis)
        args.add(funcThis);
    args.add(sourceArray ? builder.emitElementExtract(sourceArray, index) : index);
    auto element = builder.emitCallInst(arrayType->getElementType(), elementFunc, args);
    builder.emitStore(elementPtr, element);
    builder.emitBranch(continueBlock);

    builder.setInsertInto(continueBlock);
    IRInst* nextIndex = builder.emitAdd(intType, index, builder.getIntValue(intType, 1));
    builder.addNameHintDecoration(nextIndex, UnownedStringSlice("index"));
    builder.emitBranch(headBlock, 1, &nextIndex);

    builder.setInsertBefore(inst);
    auto result = builder.emitLoad(resultVar);
    inst->transferDecorationsTo(result);
    inst->replaceUsesWith(result);
    inst->removeAndDeallocate();
    return true;
}

/// Replace each `generateArray` and `mapArray` instruction under `root` with a loop, and return
/// whether any instruction was replaced.
bool lowerGenerateAndMapArrayUnder(IRInst* root)
{
    // Lowering an instruction splits its block, so we collect the instructions before we
    // change any of them.
    List<IRInst*> insts;
    collectGenerateAndMapArrayInsts(root, insts);

    bool changed = false;
    for (auto inst : insts)
    {
        if (auto generateArray = as<IRGenerateArray>(inst))
        {
            changed |= lowerToLoop(
                generateArray,
                nullptr,
                generateArray->getElementFunc(),
                generateArray->hasFuncThis() ? generateArray->getFuncThis() : nullptr);
        }
        else
        {
            auto mapArray = cast<IRMapArray>(inst);
            changed |= lowerToLoop(
                mapArray,
                mapArray->getArray(),
                mapArray->getElementFunc(),
                mapArray->hasFuncThis() ? mapArray->getFuncThis() : nullptr);
        }
    }
    return changed;
}

} // namespace

void lowerGenerateAndMapArray(IRModule* module)
{
    lowerGenerateAndMapArrayUnder(module->getModuleInst());
}

bool lowerGenerateAndMapArray(IRFunc* func)
{
    return lowerGenerateAndMapArrayUnder(func);
}

} // namespace Slang
