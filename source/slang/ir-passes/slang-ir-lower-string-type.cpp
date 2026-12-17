// slang-ir-lower-string-type.cpp
#include "slang-ir-lower-string-type.h"

#include "slang-ir-legalize-global-values.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
namespace
{

/// Return whether `inst` reads the text of a string literal operand when the program is
/// compiled, so that the operand is no `String` value of the running program.
bool readsStringLiteralAtCompileTime(IRInst* inst)
{
    switch (inst->getOp())
    {
    case kIROp_GetStringHash:
    case kIROp_RequirePrelude:
    case kIROp_RequireTargetExtension:
    case kIROp_GenericAsm:
        return true;
    default:
        return false;
    }
}

/// Copies each module-scope value that holds a `String`, or that is computed from one, into the
/// code that uses it.
struct StringConstantInliningContext : GlobalInstInliningContextGeneric
{
    bool isLegalGlobalInstForTarget(IRInst* inst) override
    {
        auto isStringType = [](IRType* type) { return type && type->getOp() == kIROp_StringType; };
        if (doesTypeOrAnyNestedComponentSatisfyPredicate(inst->getDataType(), isStringType))
            return false;
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            if (isStringType(inst->getOperand(i)->getDataType()))
                return false;
        }
        return true;
    }

    bool isInlinableGlobalInstForTarget(IRInst* inst) override
    {
        // These are the instructions that take a `String` and that the list of
        // `isInlinableGlobalInst` lacks, because no other target evaluates them.
        return inst->getOp() == kIROp_GetStringLength || inst->getOp() == kIROp_GetNativeStr;
    }

    bool shouldBeInlinedForTarget(IRInst* /* user */) override { return false; }

    IRInst* getOutsideASM(IRInst* beforeInst) override { return beforeInst; }
};

/// Implements `lowerStringType`.
struct StringTypeLoweringContext
{
    explicit StringTypeLoweringContext(IRModule* module)
        : m_module(module)
    {
        IRBuilder builder(module);
        m_stringType = builder.getStringType();
        m_byteType = builder.getBasicType(BaseType::UInt8);
        m_lengthType = builder.getInt64Type();
        m_arrayType = builder.getType(kIROp_RuntimeArrayObjectType, m_byteType);
    }

    // ## Functions that the lowered code calls
    //
    // The three operations below need a test for the empty string, and the first one needs two
    // loops. We emit each as a function of the module, the way the ownership pass emits the
    // destroy function of an array object, so that every back end that implements array objects
    // gets strings without code of its own.

    /// Start a function with the name hint `name` that takes one parameter of `paramType` and
    /// returns `resultType`. `builder` is left in the entry block, and `outParam` is the parameter.
    IRFunc* beginHelperFunc(
        IRBuilder& builder,
        const char* name,
        IRType* paramType,
        IRType* resultType,
        IRInst*& outParam)
    {
        builder.setInsertInto(m_module->getModuleInst());
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(1, &paramType, resultType));
        builder.addNameHintDecoration(func, UnownedStringSlice(name));

        builder.setInsertInto(func);
        builder.emitBlock();
        outParam = builder.emitParam(paramType);
        return func;
    }

    /// Emit `while (emitCondition()) { emitBody(); counter++; }` at the position of `builder`,
    /// which is left behind the loop. `counter` is a variable of `m_lengthType`.
    template<typename TEmitCondition, typename TEmitBody>
    void emitCountingLoop(
        IRBuilder& builder,
        IRVar* counter,
        const TEmitCondition& emitCondition,
        const TEmitBody& emitBody)
    {
        // The loop has the shape that lowering gives a `for` loop, which every back end knows
        // how to emit: the header tests the condition, and the continue block increments the
        // counter and branches back.
        auto headerBlock = builder.createBlock();
        auto bodyBlock = builder.createBlock();
        auto exitBlock = builder.createBlock();
        auto continueBlock = builder.createBlock();
        auto breakBlock = builder.createBlock();
        builder.emitLoop(headerBlock, breakBlock, continueBlock);

        builder.insertBlock(headerBlock);
        builder.setInsertInto(headerBlock);
        builder.emitIfElse(emitCondition(), bodyBlock, exitBlock, exitBlock);

        builder.insertBlock(bodyBlock);
        builder.setInsertInto(bodyBlock);
        emitBody();
        builder.emitBranch(continueBlock);

        builder.insertBlock(exitBlock);
        builder.setInsertInto(exitBlock);
        builder.emitBranch(breakBlock);

        builder.insertBlock(continueBlock);
        builder.setInsertInto(continueBlock);
        builder.emitStore(
            counter,
            builder.emitAdd(
                m_lengthType,
                builder.emitLoad(counter),
                builder.getIntValue(m_lengthType, 1)));
        builder.emitBranch(headerBlock);

        builder.insertBlock(breakBlock);
        builder.setInsertInto(breakBlock);
    }

    /// Return the function that makes a `String` with the bytes of a `NativeString`, and create
    /// it on the first request.
    IRFunc* getMakeStringFunc()
    {
        if (m_makeStringFunc)
            return m_makeStringFunc;

        // The function copies the bytes in front of the first zero byte into a new array:
        //
        //     func _makeStringFromNativeString(%text : NativeString) -> RuntimeArrayObject<UInt8>
        //     {
        //         %length = 0
        //         if (%text != null)
        //             while (%text[%length] != 0) %length++
        //         %result = null
        //         if (%length != 0)
        //         {
        //             %result = allocRuntimeArrayObject(%length + 1)
        //             for each %index below %length: %result[%index] = %text[%index]
        //         }
        //         return %result
        //     }
        //
        // A null pointer and a pointer to a zero byte both give the empty string, which is the
        // null reference. The elements of a new array object are zero, so the byte behind the
        // copied ones ends the C string without a store.
        IRBuilder builder(m_module);
        IRInst* text = nullptr;
        m_makeStringFunc = beginHelperFunc(
            builder,
            "_makeStringFromNativeString",
            builder.getNativeStringType(),
            m_arrayType,
            text);

        auto bytePtrType = builder.getPtrType(m_byteType);
        auto zeroByte = builder.getIntValue(m_byteType, 0);
        auto zeroLength = builder.getIntValue(m_lengthType, 0);

        auto length = builder.emitVar(m_lengthType);
        builder.emitStore(length, zeroLength);
        auto result = builder.emitVar(m_arrayType);
        builder.emitStore(result, builder.getNullPtrValue(m_arrayType));
        auto bytes = builder.emitBitCast(bytePtrType, text);

        IRBlock* countBlock = nullptr;
        IRBlock* afterCountBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(bytes, builder.getNullPtrValue(bytePtrType)),
            countBlock,
            afterCountBlock);
        emitCountingLoop(
            builder,
            length,
            [&]()
            {
                auto byte =
                    builder.emitLoad(builder.emitGetOffsetPtr(bytes, builder.emitLoad(length)));
                return builder.emitNeq(byte, zeroByte);
            },
            [&]() {});
        builder.emitBranch(afterCountBlock);

        builder.setInsertInto(afterCountBlock);
        auto byteCount = builder.emitLoad(length);
        IRBlock* copyBlock = nullptr;
        IRBlock* afterCopyBlock = nullptr;
        builder.emitIfWithBlocks(builder.emitNeq(byteCount, zeroLength), copyBlock, afterCopyBlock);
        auto array = builder.emitAllocRuntimeArrayObject(
            m_arrayType,
            builder.emitAdd(m_lengthType, byteCount, builder.getIntValue(m_lengthType, 1)),
            nullptr);
        builder.emitStore(result, array);
        auto index = builder.emitVar(m_lengthType);
        builder.emitStore(index, zeroLength);
        emitCountingLoop(
            builder,
            index,
            [&]() { return builder.emitLess(builder.emitLoad(index), byteCount); },
            [&]()
            {
                auto offset = builder.emitLoad(index);
                builder.emitStore(
                    builder.emitGetRuntimeArrayObjectElementPtr(array, offset),
                    builder.emitLoad(builder.emitGetOffsetPtr(bytes, offset)));
            });
        builder.emitBranch(afterCopyBlock);

        builder.setInsertInto(afterCopyBlock);
        builder.emitReturn(builder.emitLoad(result));
        return m_makeStringFunc;
    }

    /// Return the function that gives the bytes of a `String` as a `NativeString`, and create it
    /// on the first request.
    IRFunc* getGetNativeStringFunc()
    {
        if (m_getNativeStringFunc)
            return m_getNativeStringFunc;

        // The bytes of a string end with a zero byte, so the address of the first one is a C
        // string, and the empty string, which has no array, is the constant `""`:
        //
        //     func _getNativeStringOfString(%string : RuntimeArrayObject<UInt8>) -> NativeString
        //     {
        //         %result = ""
        //         if (%string != null)
        //             %result = getRuntimeArrayObjectElementPtr(%string, 0)
        //         return %result
        //     }
        IRBuilder builder(m_module);
        IRInst* string = nullptr;
        auto nativeStringType = builder.getNativeStringType();
        m_getNativeStringFunc = beginHelperFunc(
            builder,
            "_getNativeStringOfString",
            m_arrayType,
            nativeStringType,
            string);

        auto result = builder.emitVar(nativeStringType);
        builder.emitStore(result, builder.getNativeStringValue(UnownedStringSlice("")));

        IRBlock* bytesBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(string, builder.getNullPtrValue(m_arrayType)),
            bytesBlock,
            afterBlock);
        auto firstByte = builder.emitGetRuntimeArrayObjectElementPtr(
            string,
            builder.getIntValue(m_lengthType, 0));
        builder.emitStore(result, builder.emitBitCast(nativeStringType, firstByte));
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn(builder.emitLoad(result));
        return m_getNativeStringFunc;
    }

    /// Return the function that gives the number of bytes of a `String`, and create it on the
    /// first request.
    IRFunc* getGetLengthFunc()
    {
        if (m_getLengthFunc)
            return m_getLengthFunc;

        // The array of a string has one element for each byte and one for the zero byte behind
        // them, and the empty string has no array:
        //
        //     func _getStringLength(%string : RuntimeArrayObject<UInt8>) -> Int64
        //     {
        //         %result = 0
        //         if (%string != null)
        //             %result = getRuntimeArrayObjectCount(%string) - 1
        //         return %result
        //     }
        IRBuilder builder(m_module);
        IRInst* string = nullptr;
        m_getLengthFunc =
            beginHelperFunc(builder, "_getStringLength", m_arrayType, m_lengthType, string);

        auto result = builder.emitVar(m_lengthType);
        builder.emitStore(result, builder.getIntValue(m_lengthType, 0));

        IRBlock* bytesBlock = nullptr;
        IRBlock* afterBlock = nullptr;
        builder.emitIfWithBlocks(
            builder.emitNeq(string, builder.getNullPtrValue(m_arrayType)),
            bytesBlock,
            afterBlock);
        builder.emitStore(
            result,
            builder.emitSub(
                m_lengthType,
                builder.emitGetRuntimeArrayObjectCount(m_lengthType, string),
                builder.getIntValue(m_lengthType, 1)));
        builder.emitBranch(afterBlock);

        builder.setInsertInto(afterBlock);
        builder.emitReturn(builder.emitLoad(result));
        return m_getLengthFunc;
    }

    // ## Instructions

    /// Return whether `inst` is a string literal whose type is `String`.
    bool isStringValueLiteral(IRInst* inst)
    {
        return as<IRStringLit>(inst) && inst->getDataType() == m_stringType;
    }

    /// Emit, with `builder`, the `String` value that has the text of `literal`.
    IRInst* emitStringOfLiteral(IRBuilder& builder, IRStringLit* literal)
    {
        // A literal is a constant, and a `String` is a reference to an array that the program
        // allocates, so the value of a literal is a new string with a copy of its bytes each
        // time the code that mentions the literal runs. The empty string needs no array.
        auto text = literal->getStringSlice();
        if (text.getLength() == 0)
            return builder.getNullPtrValue(m_arrayType);
        IRInst* nativeLiteral = builder.getNativeStringValue(text);
        return builder.emitCallInst(m_arrayType, getMakeStringFunc(), 1, &nativeLiteral);
    }

    /// Emit, with `builder`, the `NativeString` that points to the bytes of the `String` value
    /// `string`.
    IRInst* emitNativeStringOfString(IRBuilder& builder, IRInst* string)
    {
        // The bytes of a literal are a constant, so its `NativeString` is the literal of that
        // type, which points to bytes that are never released.
        if (auto literal = as<IRStringLit>(string))
            return builder.getNativeStringValue(literal->getStringSlice());
        return builder
            .emitCallInst(builder.getNativeStringType(), getGetNativeStringFunc(), 1, &string);
    }

    /// Replace `inst` with `replacement`, which computes the same value.
    void replaceInst(IRInst* inst, IRInst* replacement)
    {
        inst->transferDecorationsTo(replacement);
        inst->replaceUsesWith(replacement);
        inst->removeAndDeallocate();
    }

    /// Return whether `type` is `String` or a type pack with an element for which this holds.
    bool isStringOrPackWithString(IRType* type)
    {
        if (type == m_stringType)
            return true;
        auto typePack = as<IRTypePack>(type);
        if (!typePack)
            return false;
        for (UInt i = 0; i < typePack->getOperandCount(); i++)
        {
            if (isStringOrPackWithString((IRType*)typePack->getOperand(i)))
                return true;
        }
        return false;
    }

    /// Return `argument` of a `printf` call with every `String` in it replaced by its
    /// `NativeString`, and add the strings that the call must keep alive to `ioPinnedStrings`.
    IRInst* lowerPrintfArgument(
        IRBuilder& builder,
        IRInst* argument,
        List<IRInst*>& ioPinnedStrings)
    {
        if (!isStringOrPackWithString(argument->getDataType()))
            return argument;

        // The conversion is a `getNativeStr`, which `processInst` lowers like the ones that the
        // program wrote.
        if (argument->getDataType() == m_stringType)
        {
            if (!as<IRStringLit>(argument))
                ioPinnedStrings.add(argument);
            return builder.emitGetNativeString(argument);
        }

        // The variadic arguments of a `printf` call are one value pack until `lowerTuples`
        // expands it, so we rebuild a pack that holds a string.
        auto typePack = cast<IRTypePack>(argument->getDataType());
        List<IRInst*> elements;
        for (UInt i = 0; i < typePack->getOperandCount(); i++)
        {
            auto element =
                builder.emitGetTupleElement((IRType*)typePack->getOperand(i), argument, i);
            elements.add(lowerPrintfArgument(builder, element, ioPinnedStrings));
        }
        return builder.emitMakeValuePack((UInt)elements.getCount(), elements.getBuffer());
    }

    /// Pass every `String` argument of the `printf` call `inst` as a `NativeString`.
    void lowerPrintfArguments(IRInst* inst)
    {
        // `printf` is the C function, which reads the argument of a `%s` as a pointer to bytes.
        // The call receives nothing but that pointer, so we pin each string until the call has
        // returned, the way a call of a COM method pins its `String` arguments.
        IRBuilder builder(m_module);
        builder.setInsertBefore(inst);
        List<IRInst*> pinnedStrings;
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            auto argument = inst->getOperand(i);
            auto loweredArgument = lowerPrintfArgument(builder, argument, pinnedStrings);
            if (loweredArgument == argument)
                continue;
            inst->setOperand(i, loweredArgument);

            // A pack that only this call used would otherwise make a `String` of each literal
            // in it.
            if (!argument->hasUses() && argument->getOp() == kIROp_MakeValuePack)
                argument->removeAndDeallocate();
        }
        builder.setInsertAfter(inst);
        for (auto string : pinnedStrings)
            builder.emitKeepPinnedUntilHere(string);
    }

    /// Lower `inst`, an instruction of the code of a function or of the initializer of a global
    /// variable.
    void processInst(IRInst* inst)
    {
        IRBuilder builder(m_module);
        builder.setInsertBefore(inst);

        switch (inst->getOp())
        {
        case kIROp_MakeString:
            {
                // The front end and the passes that marshal native calls make a `String` only
                // from a `NativeString`.
                IRInst* text = inst->getOperand(0);
                SLANG_RELEASE_ASSERT(text->getDataType()->getOp() == kIROp_NativeStringType);
                IRInst* string = nullptr;
                if (auto literal = as<IRStringLit>(text))
                    string = emitStringOfLiteral(builder, literal);
                else
                    string = builder.emitCallInst(m_arrayType, getMakeStringFunc(), 1, &text);
                replaceInst(inst, string);
                return;
            }
        case kIROp_GetNativeStr:
            {
                replaceInst(inst, emitNativeStringOfString(builder, inst->getOperand(0)));
                return;
            }
        case kIROp_GetStringLength:
            {
                IRInst* string = inst->getOperand(0);
                IRInst* length = nullptr;
                if (auto literal = as<IRStringLit>(string))
                {
                    length = builder.getIntValue(
                        inst->getDataType(),
                        literal->getStringSlice().getLength());
                }
                else
                {
                    length = builder.emitCallInst(m_lengthType, getGetLengthFunc(), 1, &string);
                    if (inst->getDataType() != m_lengthType)
                        length = builder.emitCast(inst->getDataType(), length);
                }
                replaceInst(inst, length);
                return;
            }
        case kIROp_PinInTempScope:
        case kIROp_KeepPinnedUntilHere:
            // A pin keeps the array of a string alive for a pointer into it. A literal has no
            // array, and the pointer to its bytes is always valid.
            if (as<IRStringLit>(inst->getOperand(inst->getOperandCount() - 1)))
            {
                inst->removeAndDeallocate();
                return;
            }
            break;
        default:
            break;
        }

        if (readsStringLiteralAtCompileTime(inst))
            return;

        // Every other instruction passes its operands on as values of the running program.
        // Semantic checking gives a literal that is used as a `NativeString` that type, so a
        // literal of type `String` here is a `String` value.
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            if (!isStringValueLiteral(inst->getOperand(i)))
                continue;
            inst->setOperand(
                i,
                emitStringOfLiteral(builder, cast<IRStringLit>(inst->getOperand(i))));
        }
    }

    /// Add the instructions of the code under `parent` to `outInsts`.
    void collectCodeInsts(IRInst* parent, List<IRInst*>& outInsts)
    {
        for (auto child : parent->getChildren())
        {
            if (as<IRBlock>(parent))
                outInsts.add(child);
            collectCodeInsts(child, outInsts);
        }
    }

    void processModule()
    {
        // A string is an object that the program allocates, so no value at module scope can
        // hold one. Consider a table of names:
        //
        //     static const String kNames[2] = { "first", "second" };
        //     String pick(int index) { return kNames[index]; }
        //
        // The table is the `makeArray("first", "second")` at module scope, which is not
        // storage: its value is repeated at each use, and no code retains or releases what it
        // holds. We copy the `makeArray` into `pick`, where the steps below make a string of
        // each literal and the ownership pass releases the strings that `pick` does not return.
        StringConstantInliningContext constantInliningContext;
        constantInliningContext.wrapReferences = false;
        constantInliningContext.inlineGlobalValuesAndRemoveIfUnused(m_module);

        // The arguments of the `printf` calls come next, because that step removes the packs
        // that it replaces and adds instructions that the last step lowers.
        List<IRInst*> insts;
        collectCodeInsts(m_module->getModuleInst(), insts);
        for (auto inst : insts)
        {
            if (inst->getOp() == kIROp_Printf)
                lowerPrintfArguments(inst);
        }

        // The functions that the pass adds use the lowered type, so we collect the code of the
        // module before adding any.
        insts.clear();
        collectCodeInsts(m_module->getModuleInst(), insts);
        for (auto inst : insts)
            processInst(inst);

        // A string literal keeps the type `String`: the literals that are left are operands of
        // decorations and of instructions that read their text when the program is compiled.
        // Every other use of the type is the type of a value, which is now a reference to an
        // array object. We collect the uses before replacing any, because a replacement changes
        // the list of uses.
        List<IRUse*> typeUses;
        for (auto use = m_stringType->firstUse; use; use = use->nextUse)
        {
            auto user = use->getUser();
            if (as<IRStringLit>(user) && use == &user->typeUse)
                continue;
            typeUses.add(use);
        }
        IRBuilder builder(m_module);
        builder.setInsertInto(m_module->getModuleInst());
        for (auto use : typeUses)
            builder.replaceOperand(use, m_arrayType);
    }

    IRModule* m_module;

    /// The type `String`, which the pass lowers.
    IRType* m_stringType = nullptr;
    /// The type of a lowered string, `RuntimeArrayObject<UInt8>`.
    IRType* m_arrayType = nullptr;
    /// The element type of the array of a string.
    IRType* m_byteType = nullptr;
    /// The type in which the functions of the pass count bytes.
    IRType* m_lengthType = nullptr;

    IRFunc* m_makeStringFunc = nullptr;
    IRFunc* m_getNativeStringFunc = nullptr;
    IRFunc* m_getLengthFunc = nullptr;
};

} // namespace

void lowerStringType(IRModule* module)
{
    StringTypeLoweringContext context(module);
    context.processModule();
}

} // namespace Slang
