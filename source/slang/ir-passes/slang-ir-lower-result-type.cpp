// slang-ir-lower-result-type.cpp

#include "slang-ir-lower-result-type.h"

#include "slang-ir-any-value-marshalling.h"
#include "slang-ir-explicit-ownership.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-target-program.h"

namespace Slang
{
struct ResultTypeLoweringContext
{
    TargetProgram* targetProgram;
    IRModule* module;
    TargetProgram* program;
    DiagnosticSink* sink;

    InstWorkList workList;
    InstHashSet workListSet;

    ResultTypeLoweringContext(IRModule* inModule, TargetProgram* program)
        : module(inModule), program(program), workList(inModule), workListSet(inModule)
    {
    }

    /// The struct that a `Result<T, E>` is lowered to. Besides the tag, the struct has one of
    /// two layouts. When both types are plain data, the value and the error share
    /// `anyValueField`, and there is no `valueField` or `errorField`. Otherwise there is no
    /// `anyValueField`; the struct has an `errorField`, and a `valueField` unless the value
    /// type is `void`.
    struct LoweredResultTypeInfo : public RefObject
    {
        IRType* resultType = nullptr;
        IRType* loweredType = nullptr;
        IRType* tagType = nullptr;
        IRType* valueType = nullptr;
        IRType* errorType = nullptr;
        IRStructField* tagField = nullptr;
        IRType* anyValueType = nullptr;
        IRStructField* anyValueField = nullptr;
        IRStructField* valueField = nullptr;
        IRStructField* errorField = nullptr;
    };
    Dictionary<IRInst*, RefPtr<LoweredResultTypeInfo>> mapLoweredTypeToResultTypeInfo;
    Dictionary<IRInst*, RefPtr<LoweredResultTypeInfo>> loweredResultTypes;

    IRType* maybeLowerResultType(IRBuilder* builder, IRType* type)
    {
        if (auto info = getLoweredResultType(builder, type))
            return info->loweredType;
        else
            return type;
    }

    LoweredResultTypeInfo* getLoweredResultType(IRBuilder* builder, IRInst* type)
    {
        if (auto loweredInfo = loweredResultTypes.tryGetValue(type))
            return loweredInfo->Ptr();
        if (auto loweredInfo = mapLoweredTypeToResultTypeInfo.tryGetValue(type))
            return loweredInfo->Ptr();

        if (!type)
            return nullptr;
        if (type->getOp() != kIROp_ResultType)
            return nullptr;

        RefPtr<LoweredResultTypeInfo> info = new LoweredResultTypeInfo();
        auto resultType = cast<IRResultType>(type);
        info->resultType = (IRType*)type;

        auto structType = builder->createStructType();
        info->loweredType = structType;
        builder->addNameHintDecoration(structType, UnownedStringSlice("ResultType"));

        info->tagType = builder->getBoolType();
        auto tagKey = builder->createStructKey();
        builder->addNameHintDecoration(tagKey, UnownedStringSlice("tag"));
        info->tagField = builder->createStructField(structType, tagKey, info->tagType);

        SlangInt valueSize = 0;
        auto valueType = resultType->getValueType();
        if (valueType->getOp() != kIROp_VoidType)
        {
            valueSize = getAnyValueSize(valueType, targetProgram->getTargetReq());
            info->valueType = valueType;
        }

        auto errorType = resultType->getErrorType();
        info->errorType = errorType;
        auto errorSize = getAnyValueSize(errorType, targetProgram->getTargetReq());

        // An `AnyValue` holds plain bytes. A type with a negative size has no layout as bytes,
        // as a class reference, or a `String` on a target that emits C++, and a COM reference
        // is counted by the `ComPtr` that holds it, so a result with such a value or error has
        // a field of each type.
        bool isPlainData = valueSize >= 0 && errorSize >= 0 && !holdsComReferences(valueType) &&
                           !holdsComReferences(errorType);
        if (isPlainData)
        {
            info->anyValueType = builder->getAnyValueType(
                builder->getIntValue(builder->getUIntType(), Math::Max(valueSize, errorSize)));
            auto anyValueKey = builder->createStructKey();
            builder->addNameHintDecoration(anyValueKey, UnownedStringSlice("anyValue"));
            info->anyValueField =
                builder->createStructField(structType, anyValueKey, info->anyValueType);
        }
        else
        {
            if (info->valueType)
            {
                auto valueKey = builder->createStructKey();
                builder->addNameHintDecoration(valueKey, UnownedStringSlice("value"));
                info->valueField = builder->createStructField(structType, valueKey, valueType);
            }
            auto errorKey = builder->createStructKey();
            builder->addNameHintDecoration(errorKey, UnownedStringSlice("error"));
            info->errorField = builder->createStructField(structType, errorKey, errorType);
        }

        mapLoweredTypeToResultTypeInfo[info->loweredType] = info;
        loweredResultTypes[type] = info;
        return info.Ptr();
    }

    void addToWorkList(IRInst* inst)
    {
        for (auto ii = inst->getParent(); ii; ii = ii->getParent())
        {
            if (as<IRGeneric>(ii))
                return;
        }

        if (workListSet.contains(inst))
            return;

        workList.add(inst);
        workListSet.add(inst);
    }

    void processMakeResultValue(IRMakeResultValue* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto info = getLoweredResultType(builder, inst->getDataType());

        List<IRInst*> operands;
        operands.add(builder->getBoolValue(false));
        if (info->anyValueField)
        {
            operands.add(builder->emitPackAnyValue(
                info->anyValueType,
                info->valueType ? inst->getOperand(0)
                                : builder->emitDefaultConstruct(info->errorType)));
        }
        else
        {
            if (info->valueField)
                operands.add(inst->getOperand(0));
            operands.add(builder->emitDefaultConstruct(info->errorType));
        }

        auto makeStruct = builder->emitMakeStruct(info->loweredType, operands);
        inst->replaceUsesWith(makeStruct);
        inst->removeAndDeallocate();
    }

    void processMakeResultError(IRMakeResultError* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto info = getLoweredResultType(builder, inst->getDataType());

        List<IRInst*> operands;
        operands.add(builder->getBoolValue(true));
        if (info->anyValueField)
        {
            operands.add(builder->emitPackAnyValue(info->anyValueType, inst->getErrorValue()));
        }
        else
        {
            if (info->valueField)
                operands.add(builder->emitDefaultConstruct(info->valueType));
            operands.add(inst->getErrorValue());
        }

        auto makeStruct = builder->emitMakeStruct(info->loweredType, operands);
        inst->replaceUsesWith(makeStruct);
        inst->removeAndDeallocate();
    }

    IRInst* getResultError(IRBuilder* builder, IRInst* resultInst)
    {
        auto loweredResultTypeInfo = getLoweredResultType(builder, resultInst->getDataType());
        SLANG_ASSERT(loweredResultTypeInfo);
        if (auto errorField = loweredResultTypeInfo->errorField)
        {
            return builder->emitFieldExtract(
                loweredResultTypeInfo->errorType,
                resultInst,
                errorField->getKey());
        }

        // A void success type has no value to store, but its result still contains the tag
        // and packed error. For example, catching `void fail() throws uint` must retrieve
        // the uint from that storage, not substitute the entire result struct for it.
        auto value = builder->emitFieldExtract(
            loweredResultTypeInfo->anyValueType,
            resultInst,
            loweredResultTypeInfo->anyValueField->getKey());
        return builder->emitUnpackAnyValue(loweredResultTypeInfo->errorType, value);
    }

    void processGetResultError(IRGetResultError* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto resultValue = inst->getResultOperand();
        auto errValue = getResultError(builder, resultValue);
        inst->replaceUsesWith(errValue);
        inst->removeAndDeallocate();
    }

    void processGetResultValue(IRGetResultValue* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto base = inst->getResultOperand();
        auto loweredResultTypeInfo = getLoweredResultType(builder, base->getDataType());
        SLANG_ASSERT(loweredResultTypeInfo);
        SLANG_ASSERT(loweredResultTypeInfo->valueType);

        IRInst* value = nullptr;
        if (auto valueField = loweredResultTypeInfo->valueField)
        {
            value = builder->emitFieldExtract(
                loweredResultTypeInfo->valueType,
                base,
                valueField->getKey());
        }
        else
        {
            auto anyValue = builder->emitFieldExtract(
                loweredResultTypeInfo->anyValueType,
                base,
                loweredResultTypeInfo->anyValueField->getKey());
            value = builder->emitUnpackAnyValue(loweredResultTypeInfo->valueType, anyValue);
        }
        inst->replaceUsesWith(value);
        inst->removeAndDeallocate();
    }

    void processIsResultError(IRIsResultError* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto base = inst->getResultOperand();
        auto loweredResultTypeInfo = getLoweredResultType(builder, base->getDataType());
        SLANG_ASSERT(loweredResultTypeInfo);

        auto isFailure = builder->emitFieldExtract(
            loweredResultTypeInfo->tagType,
            base,
            loweredResultTypeInfo->tagField->getKey());

        inst->replaceUsesWith(isFailure);
        inst->removeAndDeallocate();
    }

    void processResultType(IRResultType* inst)
    {
        IRBuilder builderStorage(module);
        auto builder = &builderStorage;
        builder->setInsertBefore(inst);

        auto loweredResultTypeInfo = getLoweredResultType(builder, inst);
        SLANG_ASSERT(loweredResultTypeInfo);
        SLANG_UNUSED(loweredResultTypeInfo);
    }

    void processInst(IRInst* inst)
    {
        switch (inst->getOp())
        {
        case kIROp_MakeResultValue:
            processMakeResultValue((IRMakeResultValue*)inst);
            break;
        case kIROp_MakeResultError:
            processMakeResultError((IRMakeResultError*)inst);
            break;
        case kIROp_GetResultError:
            processGetResultError((IRGetResultError*)inst);
            break;
        case kIROp_GetResultValue:
            processGetResultValue((IRGetResultValue*)inst);
            break;
        case kIROp_IsResultError:
            processIsResultError((IRIsResultError*)inst);
            break;
        case kIROp_ResultType:
            processResultType((IRResultType*)inst);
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

        // Replace all result types with lowered struct types.
        for (const auto& [key, value] : loweredResultTypes)
            key->replaceUsesWith(value->loweredType);
    }
};

void lowerResultType(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
{
    ResultTypeLoweringContext context(module, targetProgram);
    context.targetProgram = targetProgram;
    context.sink = sink;
    context.processModule();
}
} // namespace Slang
