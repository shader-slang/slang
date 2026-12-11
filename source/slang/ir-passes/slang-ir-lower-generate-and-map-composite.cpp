#include "slang-ir-lower-generate-and-map-composite.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"

// This file turns the `generateComposite` and `mapComposite` instructions into loops.
//
// Each instruction stands for "call this function once per element and collect the results in
// a composite value". The instructions exist so that the front end, which checks that code
// initializes every class reference, never sees an array that is only partly initialized. We
// replace an instruction with:
//
// * a variable for the result,
// * a loop over the element indices, whose body calls the element function and stores its
//   result into the variable, and
// * a load of the variable, which takes the place of the instruction.
//
// The pass runs once, in the back end. The front end has checked each module by then, so the
// check never sees the result variable of the loop, which is assigned one element at a time.
// The pass runs before specialization, so the instructions it rewrites are the ones in the
// generic functions of the `slang.functional` module, and specialization, dynamic dispatch and
// differentiation then work on a loop of ordinary calls. The loop carries a
// `loopIndependentIterations` decoration, so that a later pass can tell that no iteration
// depends on another. Once specialization has made the element count a constant, the loop
// unrolling pass unrolls the loop of an array of at most 8 elements.

namespace Slang
{
namespace
{

/// Add every `generateComposite` and `mapComposite` instruction under `parent` to `outInsts`.
void collectGenerateAndMapCompositeInsts(IRInst* parent, List<IRInst*>& outInsts)
{
    switch (parent->getOp())
    {
    case kIROp_GenerateComposite:
    case kIROp_MapComposite:
        outInsts.add(parent);
        return;
    default:
        break;
    }
    for (auto child : parent->getChildren())
        collectGenerateAndMapCompositeInsts(child, outInsts);
}

/// Replace `inst` with a loop that stores `elementFunc(funcThis, argument)` into each element of
/// a new array, where `argument` is element `i` of `sourceComposite`, or `i` itself when there
/// is no `sourceComposite`. `funcThis` is null when `elementFunc` is not called on an object.
void lowerToLoop(IRInst* inst, IRInst* sourceComposite, IRInst* elementFunc, IRInst* funcThis)
{
    // The instructions build arrays only; vectors and matrices do not use them yet.
    auto arrayType = as<IRArrayType>(inst->getDataType());
    SLANG_RELEASE_ASSERT(arrayType);

    // Consider this example, from the body of `Array<T, N>.map`:
    //
    //     let %mapped : Array(%U, %N) = mapComposite(%this, %call, %function)
    //
    // We turn it into the loop that lowering produces for
    // `for (int index = 0; index < N; ++index) result[index] = call(function, this[index]);`:
    //
    //     let %result : Ptr(Array(%U, %N)) = var
    //     [loopIndependentIterations]
    //     [loopMaxIters(%N)]
    //     loop(%head, %after, %continue, 0)
    //   %head(%index : Int):
    //     ifElse(cmpLT(%index, %N), %body, %after, %body)
    //   %body:
    //     store(getElementPtr(%result, %index), call %call(%function, getElement(%this, %index)))
    //     unconditionalBranch(%continue)
    //   %continue:
    //     unconditionalBranch(%head, add(%index, 1))
    //   %after:
    //     let %mapped : Array(%U, %N) = load(%result)
    //
    // where `%after` holds the instructions that followed `mapComposite` in its block.
    IRBuilder builder(inst);
    builder.setInsertBefore(inst);
    IRBuilderSourceLocRAII sourceLocScope(&builder, inst->sourceLoc);

    auto resultVar = builder.emitVar(arrayType);
    builder.addNameHintDecoration(resultVar, UnownedStringSlice("result"));

    auto block = cast<IRBlock>(inst->getParent());
    auto afterBlock = splitBlockAt(builder.getInsertLoc());
    auto headBlock = builder.createBlock();
    auto bodyBlock = builder.createBlock();
    auto continueBlock = builder.createBlock();
    headBlock->insertAfter(block);
    bodyBlock->insertAfter(headBlock);
    continueBlock->insertAfter(bodyBlock);
    afterBlock->insertAfter(continueBlock);

    // An iteration reads only the index and values from outside the loop, and stores only into
    // its own element of the result, so the iterations are independent of each other.
    auto intType = builder.getIntType();
    builder.setInsertInto(block);
    IRInst* firstIndex = builder.getIntValue(intType, 0);
    auto loop = builder.emitLoop(headBlock, afterBlock, continueBlock, 1, &firstIndex);
    builder.addDecoration(loop, kIROp_LoopIndependentIterationsDecoration);

    // Reverse-mode differentiation needs a bound on the iteration count of every loop. The front
    // end infers one for a `for` loop like this one; here the bound is the element count.
    builder.addLoopMaxItersDecoration(loop, arrayType->getElementCount());

    builder.setInsertInto(headBlock);
    auto index = builder.emitParam(intType);
    builder.addNameHintDecoration(index, UnownedStringSlice("index"));
    builder.emitLoopTest(
        builder.emitLess(index, arrayType->getElementCount()),
        bodyBlock,
        afterBlock);

    builder.setInsertInto(bodyBlock);
    auto elementPtr = builder.emitElementAddress(resultVar, index);
    List<IRInst*> args;
    if (funcThis)
        args.add(funcThis);
    args.add(sourceComposite ? builder.emitElementExtract(sourceComposite, index) : index);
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
}

} // namespace

void lowerGenerateAndMapComposite(IRModule* module)
{
    // Lowering an instruction splits its block, so we collect the instructions before we
    // change any of them.
    List<IRInst*> insts;
    collectGenerateAndMapCompositeInsts(module->getModuleInst(), insts);

    for (auto inst : insts)
    {
        if (auto generateComposite = as<IRGenerateComposite>(inst))
        {
            lowerToLoop(
                generateComposite,
                nullptr,
                generateComposite->getElementFunc(),
                generateComposite->hasFuncThis() ? generateComposite->getFuncThis() : nullptr);
        }
        else
        {
            auto mapComposite = cast<IRMapComposite>(inst);
            lowerToLoop(
                mapComposite,
                mapComposite->getComposite(),
                mapComposite->getElementFunc(),
                mapComposite->hasFuncThis() ? mapComposite->getFuncThis() : nullptr);
        }
    }
}

} // namespace Slang
