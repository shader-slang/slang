// slang-ir-string-hash.cpp
#include "slang-ir-string-hash.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

#include <type_traits>

namespace Slang
{

static void _findGetStringHashRec(IRInst* inst, List<IRGetStringHash*>& outInsts)
{
    for (IRInst* child = inst->getFirstDecorationOrChild(); child; child = child->getNextInst())
    {
        if (IRGetStringHash* getInst = as<IRGetStringHash>(child))
        {
            outInsts.add(getInst);
        }
        _findGetStringHashRec(child, outInsts);
    }
}

void findGetStringHashInsts(IRModule* module, List<IRGetStringHash*>& outInsts)
{
    _findGetStringHashRec(module->getModuleInst(), outInsts);
}

static void _addGlobalHashedStringLiteralsToPool(
    IRGlobalHashedStringLiterals* hashedStringLits,
    StringSlicePool& pool)
{
    const Index count = hashedStringLits->getOperandCount();
    for (Index i = 0; i < count; ++i)
    {
        IRStringLit* stringLit = as<IRStringLit>(hashedStringLits->getOperand(i));
        pool.add(stringLit->getStringSlice());
    }
}

static IRGlobalHashedStringLiterals* _findGlobalHashedStringLiterals(IRModule* module)
{
    IRModuleInst* moduleInst = module->getModuleInst();
    IRGlobalHashedStringLiterals* foundInst = nullptr;
    for (IRInst* child : moduleInst->getChildren())
    {
        if (IRGlobalHashedStringLiterals* hashedStringLits =
                as<IRGlobalHashedStringLiterals>(child))
        {
            SLANG_RELEASE_ASSERT(!foundInst || foundInst == hashedStringLits);
            foundInst = hashedStringLits;
        }
    }

    return foundInst;
}

void findGlobalHashedStringLiterals(IRModule* module, StringSlicePool& pool)
{
    auto hashedStringLits = module->_getOrCreateLinkingInfo()->getGlobalHashedStringLiterals();

    if (hashedStringLits)
        _addGlobalHashedStringLiteralsToPool(hashedStringLits, pool);
}

void addGlobalHashedStringLiterals(const StringSlicePool& pool, IRModule* module)
{
    auto slices = pool.getAdded();
    if (slices.getCount() == 0)
    {
        return;
    }

    SLANG_RELEASE_ASSERT(!_findGlobalHashedStringLiterals(module));

    IRBuilder builder(module);

    // We need to add a global instruction that references all of these string literals
    builder.setInsertInto(module->getModuleInst());

    const Index slicesCount = slices.getCount();

    ShortList<IRInst*> operandInsts;
    for (Index i = 0; i < slicesCount; ++i)
    {
        IRStringLit* stringLit = builder.getStringValue(slices[i]);
        operandInsts.add(stringLit);
    }

    auto globalHashedInst = as<IRGlobalHashedStringLiterals>(builder.emitIntrinsicInst(
        nullptr,
        kIROp_GlobalHashedStringLiterals,
        UInt(slicesCount),
        operandInsts.getArrayView().getBuffer()));

    // Mark to keep alive
    builder.addKeepAliveDecoration(globalHashedInst);
}

Result checkGetStringHashInsts(IRModule* module, DiagnosticSink* sink)
{
    // Check all getStringHash are all on string literals
    List<IRGetStringHash*> insts;
    findGetStringHashInsts(module, insts);

    for (auto inst : insts)
    {
        // Test the operand directly instead of through `getStringLit()`. That accessor is generated
        // from the typed operand declaration and casts without checking, so it hands back a
        // non-null `IRStringLit*` even when the operand is something else entirely -- which is
        // precisely the case this check exists to reject.
        if (as<IRStringLit>(inst->getOperand(0)) == nullptr)
        {
            if (sink)
            {
                sink->diagnose(Diagnostics::GetStringHashMustBeOnStringLiteral{
                    .location = inst->sourceLoc,
                });
            }

            // Doesn't access a string literal
            return SLANG_FAIL;
        }
    }

    return SLANG_OK;
}

/// Add a function to `module` that computes the hash of the bytes that a `NativeString` points
/// to, as a value of `resultType`, and return it.
static IRFunc* createStringHashFunc(IRModule* module, IRType* resultType)
{
    // The function is `getStableHashCode32` over the bytes in front of the first zero byte,
    // which is the number that an emitter writes for the `getStringHash` of a literal whose
    // text has no zero byte in it:
    //
    //     func _getStringHash(%text : NativeString) -> Int
    //     {
    //         %hash = 0
    //         for (%index = 0; %text[%index] != 0; %index++)
    //             %hash = %text[%index] + (%hash << 6) + (%hash << 16) - %hash
    //         return %hash
    //     }
    IRBuilder builder(module);
    builder.setInsertInto(module->getModuleInst());
    IRType* paramType = builder.getNativeStringType();
    auto func = builder.createFunc();
    func->setFullType(builder.getFuncType(1, &paramType, resultType));
    builder.addNameHintDecoration(func, UnownedStringSlice("_getStringHash"));

    builder.setInsertInto(func);
    builder.emitBlock();
    auto text = builder.emitParam(paramType);

    // `getStableHashCode32` widens each byte from a `char`, so a byte of 0x80 or more counts
    // as a negative number when `char` is signed for the compiler that built this one. The
    // function reads the bytes with that signedness, so that a text has one hash whether the
    // compiler or the program computes it.
    auto byteType = builder.getBasicType(std::is_signed_v<char> ? BaseType::Int8 : BaseType::UInt8);
    auto hashType = builder.getUIntType();
    auto indexType = builder.getInt64Type();
    auto bytes = builder.emitBitCast(builder.getPtrType(byteType), text);

    // The hash and the index live in variables rather than block parameters; `eliminatePhis`
    // would turn a block parameter into the same variable.
    auto hash = builder.emitVar(hashType);
    builder.emitStore(hash, builder.getIntValue(hashType, 0));
    auto index = builder.emitVar(indexType);
    builder.emitStore(index, builder.getIntValue(indexType, 0));

    auto headerBlock = builder.createBlock();
    auto bodyBlock = builder.createBlock();
    auto exitBlock = builder.createBlock();
    auto continueBlock = builder.createBlock();
    auto breakBlock = builder.createBlock();
    builder.emitLoop(headerBlock, breakBlock, continueBlock);

    headerBlock->insertAtEnd(func);
    builder.setInsertInto(headerBlock);
    auto byte = builder.emitLoad(builder.emitGetOffsetPtr(bytes, builder.emitLoad(index)));
    auto isByteOfText = builder.emitNeq(byte, builder.getIntValue(byteType, 0));
    builder.emitIfElse(isByteOfText, bodyBlock, exitBlock, exitBlock);

    bodyBlock->insertAtEnd(func);
    builder.setInsertInto(bodyBlock);
    auto oldHash = builder.emitLoad(hash);
    auto newHash = builder.emitAdd(
        hashType,
        builder.emitCast(hashType, byte),
        builder.emitShl(hashType, oldHash, builder.getIntValue(hashType, 6)));
    newHash = builder.emitAdd(
        hashType,
        newHash,
        builder.emitShl(hashType, oldHash, builder.getIntValue(hashType, 16)));
    newHash = builder.emitSub(hashType, newHash, oldHash);
    builder.emitStore(hash, newHash);
    builder.emitBranch(continueBlock);

    exitBlock->insertAtEnd(func);
    builder.setInsertInto(exitBlock);
    builder.emitBranch(breakBlock);

    continueBlock->insertAtEnd(func);
    builder.setInsertInto(continueBlock);
    builder.emitStore(
        index,
        builder.emitAdd(indexType, builder.emitLoad(index), builder.getIntValue(indexType, 1)));
    builder.emitBranch(headerBlock);

    breakBlock->insertAtEnd(func);
    builder.setInsertInto(breakBlock);
    builder.emitReturn(builder.emitCast(resultType, builder.emitLoad(hash)));
    return func;
}

void lowerGetStringHashOfRunTimeValues(IRModule* module)
{
    List<IRGetStringHash*> insts;
    findGetStringHashInsts(module, insts);

    // Consider code for a target on which a `StaticString` is a pointer to the bytes of a
    // string literal:
    //
    //     int tagOf(bool flag) { return getStringHash(flag ? "yes" : "no"); }
    //
    // The operand is one of two pointers, so the program computes the hash from the bytes. An
    // operand that is a literal stays, and the emitter writes its hash as a number.
    IRBuilder builder(module);
    IRFunc* hashFunc = nullptr;
    for (auto inst : insts)
    {
        IRInst* text = inst->getOperand(0);
        if (as<IRStringLit>(text))
            continue;
        SLANG_ASSERT(text->getDataType()->getOp() == kIROp_NativeStringType);
        if (!hashFunc)
            hashFunc = createStringHashFunc(module, inst->getDataType());
        builder.setInsertBefore(inst);
        auto call = builder.emitCallInst(inst->getDataType(), hashFunc, 1, &text);
        call->sourceLoc = inst->sourceLoc;
        inst->replaceUsesWith(call);
        inst->removeAndDeallocate();
    }
}

} // namespace Slang
