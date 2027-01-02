// slang-ir-dll-export.cpp
#include "slang-ir-dll-export.h"

#include "slang-ir-marshal-native-call.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

struct DllExportContext
{
    IRModule* module;
    DiagnosticSink* diagnosticSink;

    void processFunc(IRFunc* func, IRDllExportDecoration* dllExportDecoration)
    {
        NativeCallMarshallingContext marshalContext;
        marshalContext.diagnosticSink = diagnosticSink;
        if (!marshalContext.isFunctionSignatureValidForNativeCall(func))
            return;
        IRBuilder builder(module);
        auto wrapper = marshalContext.generateDLLExportWrapperFunc(builder, func);
        dllExportDecoration->removeFromParent();
        dllExportDecoration->insertAtStart(wrapper);
        builder.addNameHintDecoration(wrapper, dllExportDecoration->getFunctionName());
        builder.addExternCppDecoration(wrapper, dllExportDecoration->getFunctionName());
        builder.addPublicDecoration(wrapper);
        builder.addKeepAliveDecoration(wrapper);
        builder.addHLSLExportDecoration(wrapper);
        removeLinkageDecorations(func);
    }

    void processModule()
    {
        struct Candidate
        {
            IRFunc* func;
            IRDllExportDecoration* exportDecoration;
        };
        List<Candidate> candidates;
        for (auto childFunc : module->getGlobalInsts())
        {
            switch (childFunc->getOp())
            {
            case kIROp_Func:
                if (auto dllExportDecoration = childFunc->findDecoration<IRDllExportDecoration>())
                {
                    candidates.add(Candidate{as<IRFunc>(childFunc), dllExportDecoration});
                }
                break;
            default:
                break;
            }
        }

        // Native code finds an exported function by its name alone, and that name is the name of
        // the declaration, without its parameter types or the namespace around it. Two overloads,
        // or two functions of different namespaces, would be exported under one name, so we
        // report the second one instead of exporting it under a name that the program does not
        // show.
        Dictionary<UnownedStringSlice, IRFunc*> exportedFuncs;
        for (auto candidate : candidates)
        {
            const auto exportName = candidate.exportDecoration->getFunctionName();
            if (auto otherFunc = exportedFuncs.tryGetValue(exportName))
            {
                diagnosticSink->diagnose(Diagnostics::DllExportNameConflict{
                    .name = exportName,
                    .location = candidate.func->sourceLoc,
                    .otherLocation = (*otherFunc)->sourceLoc});
                continue;
            }
            exportedFuncs.add(exportName, candidate.func);

            processFunc(candidate.func, candidate.exportDecoration);
        }
    }
};

void generateDllExportFuncs(IRModule* module, DiagnosticSink* sink)
{
    DllExportContext context;
    context.module = module;
    context.diagnosticSink = sink;
    return context.processModule();
}

} // namespace Slang
