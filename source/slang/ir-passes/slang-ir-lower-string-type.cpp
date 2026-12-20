// slang-ir-lower-string-type.cpp
//
// The pass replaces `String` with `RuntimeArrayObject<UInt8>` in four steps, whose order matters
// (see `StringTypeLoweringContext::processModule`):
//
// 1. Module-scope values that hold a `String` are copied into the code that uses them, because
//    a string is an object that code allocates and releases. `checkStringConstants` has
//    rejected the `static const` variables whose type holds a string, so these values are the
//    ones that the compiler places at module scope, such as the pack of the literal arguments
//    of a `printf`. A call or a read of a variable at module scope that takes or gives a
//    string is the value of a constant, and so is a string that is made from a pointer that
//    such a call or read gives. It runs once, so a copy at each use is no replacement for it,
//    and the pass reports it before it lowers anything
//    (`StringTypeLoweringContext::reportRunOnceStringConstants`).
// 2. Each `String` argument of a `printf` call becomes a `getNativeStr` of that argument. The
//    next step lowers the instructions that this one adds.
// 3. `makeString`, `getNativeStr` and `getStringLength` become calls of functions that the pass
//    adds to the module, and a literal that is used as a `String` value becomes a call that
//    makes the string. The code is collected before a function is added, because the added
//    functions are written with the lowered type.
// 4. Every remaining use of the type `String` becomes the array object type.
//
// `slang-ir-lower-string-type.h` describes the representation and where the pass sits among the
// other passes.
#include "slang-ir-lower-string-type.h"

#include "slang-ir-legalize-global-values.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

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
    static bool isStringType(IRType* type) { return type && type->getOp() == kIROp_StringType; }

    static bool holdsString(IRType* type)
    {
        return doesTypeOrAnyNestedComponentSatisfyPredicate(type, isStringType);
    }

    bool isLegalGlobalInstForTarget(IRInst* inst) override
    {
        if (holdsString(inst->getDataType()))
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

    /// Return whether `inst` is a computation at module scope, which runs once: a call or a
    /// read of a variable there, or a value that is computed from one. `visited` holds the
    /// values that the question has looked at.
    static bool isModuleScopeComputation(IRInst* inst, HashSet<IRInst*>& visited)
    {
        if (!as<IRModuleInst>(inst->getParent()))
            return false;

        // Several operands can share one value, as both operands of `offset + offset` do. The
        // first look at a value that is computed from a call or a read ends the whole question
        // with `true`, so a value that is reached again is not computed from one.
        if (!visited.add(inst))
            return false;
        switch (inst->getOp())
        {
        case kIROp_Call:
        case kIROp_Load:
            return true;
        default:
            break;
        }
        for (UInt i = 0; i < inst->getOperandCount(); i++)
        {
            if (isModuleScopeComputation(inst->getOperand(i), visited))
                return true;
        }
        return false;
    }

    /// Return whether `inst` is a value at module scope that the context would copy into the
    /// code that uses it, although a copy is not equal to the value that the program computes
    /// once.
    bool isRunOnceStringConstant(IRInst* inst)
    {
        if (!as<IRModuleInst>(inst->getParent()))
            return false;
        switch (inst->getOp())
        {
        case kIROp_Call:
        case kIROp_Load:
            return shouldInlineInst(inst);
        case kIROp_MakeString:
            {
                // Consider `static const int kLength = String(nativeText()).length;`, where
                // `nativeText` returns a `NativeString`. The call neither takes nor makes a
                // string, so it stays at module scope and runs once. The `makeString` of its
                // result is copied into each use, where it reads the bytes behind the pointer
                // when that use runs, which is the text of the constant only if nothing has
                // changed the bytes since.
                HashSet<IRInst*> visited;
                return isModuleScopeComputation(inst->getOperand(0), visited);
            }
        default:
            return false;
        }
    }
};

/// Report each constant under `parent` whose type holds a `String`.
void checkStringConstantsIn(IRInst* parent, DiagnosticSink* sink)
{
    for (auto child : parent->getChildren())
    {
        if (auto generic = as<IRGeneric>(child))
        {
            // The constant of a `static const` member of a generic type, or of a function of
            // one, is an instruction of the generic.
            for (auto block : generic->getBlocks())
                checkStringConstantsIn(block, sink);
            continue;
        }
        auto constant = as<IRGlobalConstant>(child);
        if (constant && StringConstantInliningContext::holdsString(constant->getDataType()))
            sink->diagnose(Diagnostics::ConstantUsesString{.location = constant->sourceLoc});
    }
}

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
    // The operations below need a test for the empty string, and making a string needs loops.
    // We emit each as a function of the module, the way the ownership pass emits the destroy
    // function of an array object, so that every back end that implements array objects gets
    // strings without code of its own.

    /// Start a function with the name hint `name` that takes `paramCount` parameters of
    /// `paramTypes` and returns `resultType`. `builder` is left in the entry block, and
    /// `outParams` receives the parameters.
    IRFunc* beginHelperFunc(
        IRBuilder& builder,
        const char* name,
        UInt paramCount,
        IRType* const* paramTypes,
        IRType* resultType,
        IRInst** outParams)
    {
        builder.setInsertInto(m_module->getModuleInst());
        auto func = builder.createFunc();
        func->setFullType(builder.getFuncType(paramCount, paramTypes, resultType));
        builder.addNameHintDecoration(func, UnownedStringSlice(name));

        builder.setInsertInto(func);
        builder.emitBlock();
        for (UInt i = 0; i < paramCount; i++)
            outParams[i] = builder.emitParam(paramTypes[i]);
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

    /// Return the function that makes a `String` with a copy of a given number of bytes, and
    /// create it on the first request.
    IRFunc* getMakeStringFromBytesFunc()
    {
        if (m_makeStringFromBytesFunc)
            return m_makeStringFromBytesFunc;

        // The function copies `%count` bytes into a new array, whatever their values are:
        //
        //     func _makeStringFromBytes(%text : NativeString, %count : Int64)
        //         -> RuntimeArrayObject<UInt8>
        //     {
        //         %result = null
        //         if (%count != 0)
        //         {
        //             %result = allocRuntimeArrayObject(%count + 1)
        //             for each %index below %count: %result[%index] = %text[%index]
        //         }
        //         return %result
        //     }
        //
        // No bytes give the empty string, which is the null reference. The elements of a new
        // array object are zero, so the byte behind the copied ones ends the C string without
        // a store.
        IRBuilder builder(m_module);
        IRType* paramTypes[] = {builder.getNativeStringType(), m_lengthType};
        IRInst* params[2] = {};
        m_makeStringFromBytesFunc =
            beginHelperFunc(builder, "_makeStringFromBytes", 2, paramTypes, m_arrayType, params);
        auto bytes = builder.emitBitCast(builder.getPtrType(m_byteType), params[0]);
        auto byteCount = params[1];
        auto zeroLength = builder.getIntValue(m_lengthType, 0);

        auto result = builder.emitVar(m_arrayType);
        builder.emitStore(result, builder.getNullPtrValue(m_arrayType));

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
        return m_makeStringFromBytesFunc;
    }

    /// Return the function that makes a `String` with the bytes of a `NativeString`, and create
    /// it on the first request.
    IRFunc* getMakeStringFromNativeStringFunc()
    {
        if (m_makeStringFromNativeStringFunc)
            return m_makeStringFromNativeStringFunc;

        // The bytes of a C string end in front of its first zero byte, so the function counts
        // them and copies that many:
        //
        //     func _makeStringFromNativeString(%text : NativeString) -> RuntimeArrayObject<UInt8>
        //     {
        //         %length = 0
        //         if (%text != null)
        //             while (%text[%length] != 0) %length++
        //         return _makeStringFromBytes(%text, %length)
        //     }
        //
        // A null pointer and a pointer to a zero byte both give the empty string.
        auto makeStringFromBytesFunc = getMakeStringFromBytesFunc();

        IRBuilder builder(m_module);
        IRType* paramType = builder.getNativeStringType();
        IRInst* text = nullptr;
        m_makeStringFromNativeStringFunc = beginHelperFunc(
            builder,
            "_makeStringFromNativeString",
            1,
            &paramType,
            m_arrayType,
            &text);

        auto bytePtrType = builder.getPtrType(m_byteType);
        auto length = builder.emitVar(m_lengthType);
        builder.emitStore(length, builder.getIntValue(m_lengthType, 0));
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
                return builder.emitNeq(byte, builder.getIntValue(m_byteType, 0));
            },
            [&]() {});
        builder.emitBranch(afterCountBlock);

        builder.setInsertInto(afterCountBlock);
        IRInst* args[] = {text, builder.emitLoad(length)};
        builder.emitReturn(builder.emitCallInst(m_arrayType, makeStringFromBytesFunc, 2, args));
        return m_makeStringFromNativeStringFunc;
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
            1,
            &m_arrayType,
            nativeStringType,
            &string);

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
            beginHelperFunc(builder, "_getStringLength", 1, &m_arrayType, m_lengthType, &string);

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
        // time the code that mentions the literal runs. The empty string needs no array. The
        // literal says how many bytes it has, and a zero byte can be one of them, so the copy
        // goes by that count rather than by the end of a C string.
        auto text = literal->getStringSlice();
        if (text.getLength() == 0)
            return builder.getNullPtrValue(m_arrayType);
        IRInst* args[] = {
            builder.getNativeStringValue(text),
            builder.getIntValue(m_lengthType, text.getLength())};
        return builder.emitCallInst(m_arrayType, getMakeStringFromBytesFunc(), 2, args);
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
                // from a `NativeString`, whose bytes end in front of its first zero byte, also
                // when it is a literal.
                IRInst* text = inst->getOperand(0);
                SLANG_RELEASE_ASSERT(text->getDataType()->getOp() == kIROp_NativeStringType);
                replaceInst(
                    inst,
                    builder
                        .emitCallInst(m_arrayType, getMakeStringFromNativeStringFunc(), 1, &text));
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

    /// Report each value at module scope that runs once and that the pass would copy into its
    /// uses (see `isRunOnceStringConstant`), and return whether there is any.
    bool reportRunOnceStringConstants(DiagnosticSink* sink)
    {
        // `checkStringConstants` rejects a constant whose type it can see holds a string.
        // Consider:
        //
        //     int nameLength()
        //     {
        //         static const int kLength = measure("name");
        //         return kLength;
        //     }
        //
        // `replaceGlobalConstants` has replaced the constant with its value, so `kLength` is a
        // call at module scope, which runs once, when the program starts. Its argument is a
        // string, which code has to make and release, and module scope is no code. Copying the
        // call into `nameLength`, as `processModule` copies the pack of the arguments of a
        // `printf`, would run `measure` at each call of `nameLength`, so we reject the
        // constant. The value of `static const T first = T.make();` in a generic that is used
        // with `String` for `T` is such a call as well.
        //
        // A call can be an operand of another one, as in `measure(makeText())`. We report the
        // outer call, which is the one that no other reported value uses.
        bool hasRunOnceConstant = false;
        for (auto inst : m_module->getGlobalInsts())
        {
            if (!m_constantInliningContext.isRunOnceStringConstant(inst))
                continue;
            hasRunOnceConstant = true;
            bool isOperandOfReportedValue = false;
            for (auto use = inst->firstUse; use; use = use->nextUse)
            {
                if (m_constantInliningContext.isRunOnceStringConstant(use->getUser()))
                {
                    isOperandOfReportedValue = true;
                    break;
                }
            }
            if (!isOperandOfReportedValue)
                sink->diagnose(Diagnostics::ConstantUsesString{.location = inst->sourceLoc});
        }
        return hasRunOnceConstant;
    }

    void processModule()
    {
        // A string is an object that the program allocates, so no value at module scope can
        // hold one. Consider the arguments of a `printf` that are all literals:
        //
        //     void greet() { printf("%s %s\n", "hello", "world"); }
        //
        // The pack of the arguments is the `makeValuePack("hello", "world")` at module scope,
        // which is not storage: its value is repeated at each use, and no code retains or
        // releases what it holds. We copy the pack into `greet`, where the next step passes
        // each literal to `printf` as a `NativeString`.
        m_constantInliningContext.wrapReferences = false;
        m_constantInliningContext.inlineGlobalValuesAndRemoveIfUnused(m_module);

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

    /// Decides which module-scope values hold a `String` or are computed from one, for the
    /// report and for the copying.
    StringConstantInliningContext m_constantInliningContext;

    /// The type `String`, which the pass lowers.
    IRType* m_stringType = nullptr;
    /// The type of a lowered string, `RuntimeArrayObject<UInt8>`.
    IRType* m_arrayType = nullptr;
    /// The element type of the array of a string.
    IRType* m_byteType = nullptr;
    /// The type in which the functions of the pass count bytes.
    IRType* m_lengthType = nullptr;

    IRFunc* m_makeStringFromBytesFunc = nullptr;
    IRFunc* m_makeStringFromNativeStringFunc = nullptr;
    IRFunc* m_getNativeStringFunc = nullptr;
    IRFunc* m_getLengthFunc = nullptr;
};

} // namespace

void checkStringConstants(IRModule* module, DiagnosticSink* sink)
{
    // Consider:
    //
    //     static const String kName = "name";
    //     static const String kNames[2] = { "first", "second" };
    //
    // A constant is not storage: no code retains or releases what it holds, and its value is
    // repeated at each use, while a string is an object that the program makes when it runs,
    // so we reject both. The check looks at the constants themselves, because once
    // `replaceGlobalConstants` has replaced each with its value, a use of `kName` is the
    // literal "name", like any other use of that literal.
    //
    // A constant whose type holds no string can still be computed from one, as in
    // `static const int kLength = measure("name");`, and the type of a constant in a generic
    // can be a type parameter. `lowerStringType` reports those, once the code is specialized.
    checkStringConstantsIn(module->getModuleInst(), sink);
}

void lowerStringType(IRModule* module, DiagnosticSink* sink)
{
    StringTypeLoweringContext context(module);
    if (context.reportRunOnceStringConstants(sink))
        return;
    context.processModule();
}

} // namespace Slang
