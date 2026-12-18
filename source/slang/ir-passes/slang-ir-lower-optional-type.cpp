// slang-ir-lower-optional-type.cpp

#include "slang-ir-lower-optional-type.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
enum LoweredOptionalTypeKind
{
    Struct,
    PtrValue,
    ExistentialValue,
};

struct OptionalTypeLoweringContext
{
    IRModule* module;
    DiagnosticSink* sink;

    InstWorkList workList;
    InstHashSet workListSet;

    OptionalTypeLoweringContext(IRModule* inModule)
        : module(inModule), workList(inModule), workListSet(inModule)
    {
    }

    struct LoweredOptionalTypeInfo : public RefObject
    {
        IRType* optionalType = nullptr;
        IRType* valueType = nullptr;
        IRType* loweredType = nullptr;
        IRStructKey* hasValueKey = nullptr;
        IRStructKey* valueKey = nullptr;
        LoweredOptionalTypeKind kind = LoweredOptionalTypeKind::Struct;
    };
    Dictionary<IRInst*, RefPtr<LoweredOptionalTypeInfo>> mapLoweredTypeToOptionalTypeInfo;
    Dictionary<IRInst*, RefPtr<LoweredOptionalTypeInfo>> loweredOptionalTypes;

    // The lowered optional types in the order `getLoweredOptionalType` creates them, in which
    // an optional type comes after the optional type that is its value type.
    List<LoweredOptionalTypeInfo*> loweredOptionalTypeInfos;

    IRType* maybeLowerOptionalType(IRBuilder* builder, IRType* type)
    {
        if (auto info = getLoweredOptionalType(builder, type))
            return info->loweredType;
        else
            return type;
    }

    IRInst* createOptionalStruct(IRType* type, LoweredOptionalTypeInfo* info)
    {
        IRBuilder builder(module);
        builder.setInsertInto(module->getModuleInst());

        info->valueKey = builder.createStructKey();
        builder.addNameHintDecoration(info->valueKey, UnownedStringSlice("value"));
        info->hasValueKey = builder.createStructKey();
        builder.addNameHintDecoration(info->hasValueKey, UnownedStringSlice("hasValue"));

        auto structType = builder.createStructType();
        StringBuilder sb;
        sb << "_slang_Optional_";
        getTypeNameHint(sb, type);
        builder.addNameHintDecoration(structType, sb.getUnownedSlice());
        builder.createStructField(structType, info->valueKey, type);
        builder.createStructField(structType, info->hasValueKey, builder.getBoolType());

        // Optional<T> is structural, but its replacement is a fresh nominal struct in each module.
        // Preserve the original type's identity so an owning optional can cross module boundaries.
        String runtimeName;
        if (getRuntimeTypeMangledName(info->optionalType, runtimeName))
            builder.addDecoration(
                structType,
                kIROp_RuntimeTypeIdentityDecoration,
                builder.getStringValue(runtimeName.getUnownedSlice()));

        info->kind = LoweredOptionalTypeKind::Struct;
        return structType;
    }

    bool typeHasNullValue(IRInst* type, LoweredOptionalTypeKind& outKind)
    {
        // A counted reference is a pointer to an object, so `none` is the null pointer.
        if (isCountedReferenceType(type))
        {
            outKind = LoweredOptionalTypeKind::PtrValue;
            return true;
        }
        switch (type->getOp())
        {
        case kIROp_NativePtrType:
        case kIROp_NativeStringType:
        case kIROp_PtrType:
            outKind = LoweredOptionalTypeKind::PtrValue;
            return true;
        case kIROp_InterfaceType:
            if (isComInterfaceType((IRType*)type))
                outKind = LoweredOptionalTypeKind::PtrValue;
            else
                outKind = LoweredOptionalTypeKind::ExistentialValue;
            return true;
        default:
            return false;
        }
    }

    LoweredOptionalTypeInfo* getLoweredOptionalType(IRBuilder* builder, IRInst* type)
    {
        if (auto loweredInfo = loweredOptionalTypes.tryGetValue(type))
            return loweredInfo->Ptr();
        if (auto loweredInfo = mapLoweredTypeToOptionalTypeInfo.tryGetValue(type))
            return loweredInfo->Ptr();
        if (!type)
            return nullptr;
        if (type->getOp() != kIROp_OptionalType)
            return nullptr;

        RefPtr<LoweredOptionalTypeInfo> info = new LoweredOptionalTypeInfo();
        auto optionalType = cast<IROptionalType>(type);
        auto valueType = optionalType->getValueType();

        // `Optional<T>` uses the null value of `T` as its `none` only if no value of `T` is
        // null, so we ask that question of `T` and not of what `T` lowers to. Consider
        // `Optional<Optional<Node>>` for a class `Node`: the inner optional lowers to a reference
        // whose null value is the inner `none`, so the outer optional is a struct with a flag
        // of its own, which tells `some(none)` from `none`.
        bool valueTypeHasNullValue = typeHasNullValue(valueType, info->kind);
        if (auto valueOptionalType = as<IROptionalType>(valueType))
            valueType = getLoweredOptionalType(builder, valueOptionalType)->loweredType;

        info->optionalType = (IRType*)type;
        info->valueType = valueType;
        if (valueTypeHasNullValue)
        {
            info->loweredType = valueType;
        }
        else
        {
            info->loweredType = (IRType*)createOptionalStruct(valueType, info);
        }
        mapLoweredTypeToOptionalTypeInfo[info->loweredType] = info;
        loweredOptionalTypes[type] = info;
        loweredOptionalTypeInfos.add(info);
        return info.Ptr();
    }

    void addToWorkList(IRInst* inst)
    {
        if (workListSet.contains(inst))
            return;

        workList.add(inst);
        workListSet.add(inst);
    }

    void processMakeOptionalValue(IRMakeOptionalValue* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto info = getLoweredOptionalType(builder, inst->getDataType());
        if (info->loweredType != info->valueType)
        {
            List<IRInst*> operands;
            operands.add(inst->getOperand(0));
            operands.add(builder->getBoolValue(true));
            auto makeStruct = builder->emitMakeStruct(info->loweredType, operands);
            inst->replaceUsesWith(makeStruct);
            inst->removeAndDeallocate();
        }
        else
        {
            inst->replaceUsesWith(inst->getOperand(0));
            inst->removeAndDeallocate();
        }
    }

    void processMakeOptionalNone(IRMakeOptionalNone* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto info = getLoweredOptionalType(builder, inst->getDataType());
        if (info->loweredType != info->valueType)
        {
            // Synthesize a default-constructed placeholder for the payload.
            // The payload is semantically irrelevant when hasValue == false,
            // but we need a well-formed value to satisfy the struct layout.
            //
            // Carry the `none`'s source location onto the synthesized insts so a
            // later diagnostic (e.g. rejecting a default-constructed opaque
            // handle on Khronos targets, issue #7878) points at the user's code.
            // A source-loc scope is used rather than assigning `sourceLoc`
            // directly because for an aggregate payload `emitDefaultConstruct`
            // wraps the inner `DefaultConstruct` (the inst the diagnostic keys
            // on) in a `MakeStruct`/`MakeTuple`/`MakeArray`; the scope applies to
            // every freshly created inst, including those nested ones. Hoisted,
            // deduplicated primitive constants (e.g. `getIntValue(0)` for an
            // `Optional<int>` payload) do not inherit builder source locations,
            // so shared constants are left untouched.
            IRInst* defaultVal;
            auto lastInstBeforePlaceholder = inst->getPrevInst();
            {
                IRBuilderSourceLocRAII sourceLocScope(builder, inst->sourceLoc);
                defaultVal = builder->emitDefaultConstruct(info->valueType);
            }

            // The placeholder of a payload with a field of an optional type holds a
            // `makeOptionalNone` for that field, as in `Optional<Inner>` for
            // `struct Inner { Optional<int> limit; }`. The traversal collected the
            // instructions of this block before we emitted the placeholder, so we add the
            // new instructions to the work list ourselves.
            auto firstPlaceholderInst = lastInstBeforePlaceholder
                                            ? lastInstBeforePlaceholder->getNextInst()
                                            : inst->getParent()->getFirstChild();
            for (auto placeholderInst = firstPlaceholderInst; placeholderInst != inst;
                 placeholderInst = placeholderInst->getNextInst())
            {
                addToWorkList(placeholderInst);
            }

            List<IRInst*> operands;
            operands.add(defaultVal);
            operands.add(builder->getBoolValue(false));
            auto makeStruct = builder->emitMakeStruct(info->loweredType, operands);
            inst->replaceUsesWith(makeStruct);
            inst->removeAndDeallocate();
        }
        else if (info->kind == LoweredOptionalTypeKind::ExistentialValue)
        {
            auto zero = builder->emitDefaultConstruct(info->loweredType);
            inst->replaceUsesWith(zero);
            inst->removeAndDeallocate();
        }
        else
        {
            inst->replaceUsesWith(builder->getNullPtrValue(info->valueType));
            inst->removeAndDeallocate();
        }
    }

    IRInst* getOptionalHasValue(IRBuilder* builder, IRInst* optionalInst)
    {
        auto loweredOptionalTypeInfo = getLoweredOptionalType(builder, optionalInst->getDataType());
        SLANG_ASSERT(loweredOptionalTypeInfo);
        IRInst* result = nullptr;
        switch (loweredOptionalTypeInfo->kind)
        {
        case LoweredOptionalTypeKind::Struct:
            result = builder->emitFieldExtract(
                builder->getBoolType(),
                optionalInst,
                loweredOptionalTypeInfo->hasValueKey);
            break;
        case LoweredOptionalTypeKind::PtrValue:
            result = builder->emitCastPtrToBool(optionalInst);
            break;
        case LoweredOptionalTypeKind::ExistentialValue:
            result = builder->emitIsNullExistential(optionalInst);
            break;
        }
        return result;
    }

    void processGetOptionalHasValue(IROptionalHasValue* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto optionalValue = inst->getOptionalOperand();
        auto hasVal = getOptionalHasValue(builder, optionalValue);
        inst->replaceUsesWith(hasVal);
        inst->removeAndDeallocate();
    }

    void processGetOptionalValue(IRGetOptionalValue* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto base = inst->getOptionalOperand();
        auto loweredOptionalTypeInfo = getLoweredOptionalType(builder, base->getDataType());
        if (loweredOptionalTypeInfo->kind == LoweredOptionalTypeKind::Struct)
        {
            SLANG_ASSERT(loweredOptionalTypeInfo);
            auto getElement = builder->emitFieldExtract(
                loweredOptionalTypeInfo->valueType,
                base,
                loweredOptionalTypeInfo->valueKey);
            inst->replaceUsesWith(getElement);
        }
        else
        {
            inst->replaceUsesWith(base);
        }
        inst->removeAndDeallocate();
    }

    void processOptionalType(IROptionalType* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto loweredOptionalTypeInfo = getLoweredOptionalType(builder, inst);
        SLANG_ASSERT(loweredOptionalTypeInfo);
        SLANG_UNUSED(loweredOptionalTypeInfo);
    }

    void processInst(IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_MakeOptionalValue:
            processMakeOptionalValue((IRMakeOptionalValue*)inst);
            break;
        case kIROp_MakeOptionalNone:
            processMakeOptionalNone((IRMakeOptionalNone*)inst);
            break;
        case kIROp_OptionalHasValue:
            processGetOptionalHasValue((IROptionalHasValue*)inst);
            break;
        case kIROp_GetOptionalValue:
            processGetOptionalValue((IRGetOptionalValue*)inst);
            break;
        case kIROp_OptionalType:
            processOptionalType((IROptionalType*)inst);
            break;
        default:
            break;
        }
    }

    void processModule()
    {
        addToWorkList(module->getModuleInst());

        while (workList.getCount() != 0)
        {
            IRInst* inst = workList.getLast();
            workList.removeLast();
            workListSet.remove(inst);

            processInst(inst);

            for (auto child = inst->getLastChild(); child; child = child->getPrevInst())
            {
                addToWorkList(child);
            }
        }

        // We replace every optional type with its lowered type, and an optional type before the
        // optional type that is its value type. Consider `Optional<Optional<Node>>` for a class
        // `Node`, which lowers to a struct, while `Optional<Node>` lowers to the reference
        // itself. Replacing `Optional<Node>` first would turn the outer type into a second
        // `Optional<Node>`, which the IR merges with the type that is being replaced, so that
        // the outer type would become the reference as well.
        for (Index i = loweredOptionalTypeInfos.getCount() - 1; i >= 0; i--)
        {
            auto info = loweredOptionalTypeInfos[i];
            info->optionalType->replaceUsesWith(info->loweredType);
        }
    }
};

void lowerOptionalType(IRModule* module, DiagnosticSink* sink)
{
    OptionalTypeLoweringContext context(module);
    context.sink = sink;
    context.processModule();
}
} // namespace Slang
