// slang-ir-dll-import.cpp
#include "slang-ir-dll-import.h"

#include "slang-ir-marshal-native-call.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-layout.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-target.h"

namespace Slang
{

/// Gives every `[DllImport]` function a body. The body asks `slang-rt` for the address of the
/// native function the first time it runs, keeps the address in a global variable, and calls
/// the native function through it. The type of the address says that the call follows the C
/// calling convention, which a back end that generates object code then implements.
struct DllImportContext
{
    IRModule* module;
    DiagnosticSink* diagnosticSink;
    TargetProgram* targetProgram;

    IRFunc* loadDllFunc = nullptr;
    IRFunc* loadFuncPtrFunc = nullptr;

    /// Declares the function `name` of the `slang-rt` library, which takes `paramCount`
    /// parameters of `paramTypes` and returns `resultType`.
    IRFunc* createBuiltinIntrinsicFunc(
        UnownedStringSlice name,
        UInt paramCount,
        IRType** paramTypes,
        IRType* resultType)
    {
        IRBuilder builder(module);
        builder.setInsertInto(module->getModuleInst());
        IRFunc* result = builder.createFunc();
        builder.setInsertInto(result);
        auto funcType = builder.getFuncType(paramCount, paramTypes, resultType);
        builder.setDataType(result, funcType);

        // A back end that generates object code calls the function by its symbol, as it calls
        // a function that the program declares with `__extern_cpp`.
        builder.addNameHintDecoration(result, name);
        builder.addExternCppDecoration(result, name);

        // The C++ back end has the declaration of the function in `slang-rt.h`, which names
        // the calling convention and the storage class of the function. A target intrinsic
        // emits no declaration, so the generated code uses that one.
        StringBuilder cppCall;
        cppCall << name << "(";
        for (UInt i = 0; i < paramCount; ++i)
            cppCall << (i ? ", $" : "$") << i;
        cppCall << ")";
        builder.addTargetIntrinsicDecoration(
            result,
            CapabilitySet(CapabilityName::cpp),
            cppCall.getUnownedSlice());
        return result;
    }

    IRFunc* getLoadDllFunc()
    {
        if (!loadDllFunc)
        {
            IRBuilder builder(module);
            builder.setInsertInto(module->getModuleInst());
            // The functions of the runtime take the name of a library or of a function as a
            // `NativeString`, so that the stub passes a constant and allocates nothing.
            IRType* stringType = builder.getNativeStringType();
            loadDllFunc = createBuiltinIntrinsicFunc(
                UnownedStringSlice("_slang_rt_load_dll"),
                1,
                &stringType,
                builder.getPtrType(builder.getVoidType()));
        }
        return loadDllFunc;
    }

    IRFunc* getLoadFuncPtrFunc()
    {
        if (!loadFuncPtrFunc)
        {
            IRBuilder builder(module);
            builder.setInsertInto(module->getModuleInst());

            IRType* stringType = builder.getNativeStringType();
            IRType* uintType = builder.getUIntType();
            IRType* paramTypes[] = {
                builder.getPtrType(builder.getVoidType()),
                stringType,
                uintType};
            loadFuncPtrFunc = createBuiltinIntrinsicFunc(
                UnownedStringSlice("_slang_rt_load_dll_func"),
                3,
                paramTypes,
                builder.getPtrType(builder.getVoidType()));
        }
        return loadFuncPtrFunc;
    }

    uint32_t getStdCallArgumentSize(IRFunc* func)
    {
        uint32_t result = 0;
        for (auto param : func->getParams())
        {
            IRSizeAndAlignment sizeAndAlignment;
            getNaturalSizeAndAlignment(
                targetProgram->getTargetReq(),
                param->getDataType(),
                &sizeAndAlignment);
            result += (uint32_t)align(sizeAndAlignment.size, 4);
        }
        return result;
    }

    void processFunc(IRFunc* func, IRDllImportDecoration* dllImportDecoration)
    {
        SLANG_ASSERT(func->getFirstBlock() == nullptr);

        IRBuilder builder(module);
        NativeCallMarshallingContext marshalContext;
        marshalContext.diagnosticSink = diagnosticSink;
        // The body passes a `String` parameter to the native function as a pointer into its
        // bytes. On a target that counts references the body keeps the parameter alive until
        // the call has returned, because the parameter is a temporary of the caller once a
        // `[ForceInline]` import has been inlined.
        marshalContext.pinsStringArguments =
            doesTargetSupportClassInstances(targetProgram->getTargetReq());
        if (!marshalContext.isFunctionSignatureValidForNativeCall(func))
            return;

        // The body has only the address of the native function, which it loads at run time,
        // so the type of that address says that the function follows the C calling convention.
        auto nativeType = marshalContext.getNativeFuncPtrType(builder, func->getDataType());
        builder.setInsertInto(module->getModuleInst());
        auto funcPtr = builder.createGlobalVar(nativeType);
        builder.setInsertInto(funcPtr);
        builder.emitBlock();
        builder.emitReturn(builder.getNullVoidPtrValue());

        builder.setInsertInto(func);
        auto block = builder.emitBlock();
        builder.setInsertInto(block);

        // Emit parameters.
        auto declaredFuncType = func->getDataType();
        List<IRParam*> params;
        for (UInt i = 0; i < declaredFuncType->getParamCount(); ++i)
        {
            auto paramType = declaredFuncType->getParamType(i);
            params.add(builder.emitParam((IRType*)paramType));
        }

        IRInst* cmpArgs[] = {builder.emitLoad(nativeType, funcPtr), builder.getNullVoidPtrValue()};
        auto isUninitialized =
            builder.emitIntrinsicInst(builder.getBoolType(), kIROp_Eql, 2, cmpArgs);

        auto trueBlock = builder.emitBlock();
        auto afterBlock = builder.emitBlock();

        builder.setInsertInto(block);
        builder.emitIf(isUninitialized, trueBlock, afterBlock);

        builder.setInsertInto(trueBlock);
        IRInst* modulePtr;

        if (dllImportDecoration->getLibraryName() == "")
        {
            modulePtr = builder.getNullVoidPtrValue();
        }
        else
        {
            modulePtr = builder.emitCallInst(
                builder.getPtrType(builder.getVoidType()),
                getLoadDllFunc(),
                builder.getNativeStringValue(dllImportDecoration->getLibraryName()));
        }
        auto argumentSize =
            builder.getIntValue(builder.getUIntType(), getStdCallArgumentSize(func));
        IRInst* loadDllFuncArgs[] = {
            modulePtr,
            builder.getNativeStringValue(dllImportDecoration->getFunctionName()),
            argumentSize};
        auto loadedNativeFuncPtr = builder.emitCallInst(
            builder.getPtrType(builder.getVoidType()),
            getLoadFuncPtrFunc(),
            3,
            loadDllFuncArgs);
        builder.emitStore(funcPtr, builder.emitBitCast(nativeType, loadedNativeFuncPtr));
        builder.emitBranch(afterBlock);
        builder.setInsertInto(afterBlock);

        auto callResult = marshalContext.marshalNativeCall(
            builder,
            declaredFuncType,
            nativeType,
            builder.emitLoad(funcPtr),
            params.getCount(),
            (IRInst**)params.getBuffer());
        builder.emitReturn(callResult);
    }

    void processModule()
    {
        for (auto childFunc : module->getGlobalInsts())
        {
            switch (childFunc->getOp())
            {
            case kIROp_Func:
                if (auto dllImportDecoration = childFunc->findDecoration<IRDllImportDecoration>())
                {
                    processFunc(as<IRFunc>(childFunc), dllImportDecoration);
                }
                break;
            default:
                break;
            }
        }
    }
};

void generateDllImportFuncs(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink)
{
    DllImportContext context;
    context.module = module;
    context.targetProgram = targetProgram;
    context.diagnosticSink = sink;
    return context.processModule();
}

} // namespace Slang
