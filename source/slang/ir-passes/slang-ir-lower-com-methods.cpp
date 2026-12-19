// slang-ir-lower-com-methods.cpp

#include "slang-ir-lower-com-methods.h"

#include "slang-ir-inst-pass-base.h"
#include "slang-ir-marshal-native-call.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-util.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{

/// Gives the methods of `[COM]` interfaces their native signatures: the calls, the interfaces
/// and the implementations in witness tables. A call is rewritten against the declared type of
/// its callee, so a callee gets its native type once every call has been rewritten.
struct ComMethodLoweringContext : public InstPassBase
{
    DiagnosticSink* diagnosticSink = nullptr;

    /// Whether a call keeps what its converted arguments need alive until it has returned (see
    /// `NativeCallMarshallingContext::pinsConvertedArguments`).
    bool pinsConvertedArguments = false;

    /// The callee of each COM call, with the native function type that it gets once every
    /// call of it has been rewritten. Every call of one callee computes the same type, because
    /// the witness table that the callee is looked up in fixes the interface that declares the
    /// method.
    OrderedDictionary<IRLookupWitnessMethod*, IRFuncType*> comCallees;

    /// The requirement keys of the methods of `[COM]` interfaces whose declared signature cannot
    /// cross a native boundary, which `processInterfaceType` has reported.
    HashSet<IRInst*> invalidMethods;

    ComMethodLoweringContext(IRModule* inModule)
        : InstPassBase(inModule)
    {
    }

    /// Returns a context that marshals the signatures of the methods that `interfaceType`
    /// declares.
    NativeCallMarshallingContext getMarshalContext(IRInst* interfaceType)
    {
        NativeCallMarshallingContext marshal;
        marshal.diagnosticSink = diagnosticSink;
        marshal.signatureDecl = interfaceType;
        marshal.pinsConvertedArguments = pinsConvertedArguments;
        return marshal;
    }

    /// Rewrite `comCall`, a call of a method that the `[COM]` interface `interfaceType`
    /// declares, to pass native values.
    void processComCall(IRCall* comCall, IRInst* interfaceType)
    {
        auto marshal = getMarshalContext(interfaceType);
        IRBuilder builder(module);
        builder.setInsertBefore(comCall);
        auto callee = as<IRLookupWitnessMethod>(comCall->getCallee());
        SLANG_ASSERT(callee);

        IRLookupWitnessMethod* innerMostCallee = callee;
        while (innerMostCallee->getOperand(0)->getOp() == kIROp_LookupWitnessMethod)
        {
            innerMostCallee = as<IRLookupWitnessMethod>(innerMostCallee->getOperand(0));
        }
        if (callee != innerMostCallee)
        {
            callee = (IRLookupWitnessMethod*)builder.emitLookupInterfaceMethodInst(
                callee->getDataType(),
                innerMostCallee->getWitnessTable(),
                callee->getRequirementKey());
        }
        auto calleeType = as<IRFuncType>(callee->getDataType());
        SLANG_ASSERT(calleeType);

        auto nativeFuncType = marshal.getNativeFuncType(builder, calleeType);
        comCallees.addIfNotExists(callee, nativeFuncType);
        ShortList<IRInst*> args;
        for (UInt i = 0; i < comCall->getArgCount(); i++)
            args.add(comCall->getArg(i));
        auto currentBlock = builder.getBlock();
        auto nextInst = comCall->getNextInst();
        auto newResult = marshal.marshalNativeCall(
            builder,
            calleeType,
            nativeFuncType,
            callee,
            args.getCount(),
            args.getArrayView().getBuffer());

        comCall->replaceUsesWith(newResult);
        if (builder.getBlock() != currentBlock)
        {
            // `marshalNativeCall` may have replaced the original call with branch insts.
            // If this is the case, we need to move all insts after the original call in the
            // original basic block to the new basic block.
            while (nextInst)
            {
                auto next = nextInst->getNextInst();
                nextInst->removeFromParent();
                nextInst->insertAtEnd(builder.getBlock());
                nextInst = next;
            }
        }
        comCall->removeAndDeallocate();
    }

    void processCall(IRCall* inst)
    {
        auto funcValue = inst->getOperand(0);

        // Detect if this is a call into a COM interface method.
        if (funcValue->getOp() == kIROp_LookupWitnessMethod)
        {
            const auto operand0TypeOp = funcValue->getOperand(0)->getDataType();
            if (auto tableType = as<IRWitnessTableTypeBase>(operand0TypeOp))
            {
                // The method is looked up in a witness table of the interface that declares
                // it, also when the object is used through an interface that inherits from
                // that one. The declaring interface names the conversions of the signature.
                auto interfaceType = tableType->getConformanceType();
                if (interfaceType->findDecoration<IRComInterfaceDecoration>())
                {
                    processComCall(inst, interfaceType);
                    return;
                }
            }
        }
    }

    /// Check the signature of each method that the `[COM]` interface `interfaceType` declares,
    /// and give the method its native type.
    void processInterfaceType(IRInterfaceType* interfaceType)
    {
        if (!interfaceType->findDecoration<IRComInterfaceDecoration>())
            return;
        auto marshal = getMarshalContext(interfaceType);
        IRBuilder builder(module);
        for (UInt i = 0; i < interfaceType->getOperandCount(); i++)
        {
            auto entry = as<IRInterfaceRequirementEntry>(interfaceType->getOperand(i));
            if (!entry)
                continue;
            if (auto funcType = as<IRFuncType>(entry->getRequirementVal()))
            {
                // Slang code can call every method through the interface, and the object can
                // be one that only native code implements, so the declaration is the one place
                // that sees the signature of every method.
                auto method = entry->getRequirementKey();
                if (!marshal.isComMethodDeclValidForNativeCall(method, funcType))
                    invalidMethods.add(method);
                builder.setInsertBefore(funcType);
                entry->setRequirementVal(marshal.getNativeFuncType(builder, funcType));
            }
        }
    }

    void processWitnessTable(IRWitnessTable* witnessTable)
    {
        auto interfaceType = as<IRInterfaceType>(witnessTable->getConformanceType());
        if (!interfaceType)
            return;
        if (!interfaceType->findDecoration<IRComInterfaceDecoration>())
            return;
        auto interfaceReqDict = buildInterfaceRequirementDict(interfaceType);

        IRBuilder builder(module);
        auto marshalContext = getMarshalContext(interfaceType);
        for (auto entry : witnessTable->getEntries())
        {
            IRInst* interfaceRequirement = nullptr;
            if (!interfaceReqDict.tryGetValue(entry->getRequirementKey(), interfaceRequirement))
                continue;
            auto implFunc = as<IRFunc>(entry->getSatisfyingVal());
            if (!implFunc)
                continue;
            // A method whose declaration no call can pass is reported there (see
            // `processInterfaceType`), and its implementation repeats the signature.
            if (invalidMethods.contains(entry->getRequirementKey()))
                continue;
            // Native code calls `implFunc` through the interface, so its signature follows the
            // same rules as a `[DllExport]` function before any wrapper marshals it.
            if (!marshalContext.isComMethodSignatureValidForNativeCall(implFunc))
                continue;
            // If the function already has the same signature as the lowered COM interface method,
            // we don't need to do anything.
            if (isTypeEqual(
                    entry->getSatisfyingVal()->getDataType(),
                    (IRType*)interfaceRequirement))
                continue;
            // Now we need to generate a wrapper function that calls into the original one.
            auto nativeFunc = marshalContext.generateDLLExportWrapperFunc(builder, implFunc);
            entry->setOperand(1, nativeFunc);
        }

        // The type that conforms to a COM interface is a reference to a class, and the class
        // itself lists the interfaces that its instances implement.
        auto classDataType = getReferencedClassDataType(witnessTable->getConcreteType());
        SLANG_RELEASE_ASSERT(classDataType);
        builder.addCOMWitnessDecoration(classDataType, witnessTable);
    }

    void processModule()
    {
        // Translate all Calls to interface methods.
        processInstsOfType<IRCall>(kIROp_Call, [this](IRCall* inst) { processCall(inst); });

        // Update functypes of com callees.
        for (auto& callee : comCallees)
            callee.key->setFullType(callee.value);

        // Check and update the func types of COM interfaces.
        processInstsOfType<IRInterfaceType>(
            kIROp_InterfaceType,
            [this](IRInterfaceType* inst) { processInterfaceType(inst); });

        // Update witness tables of classes that implement COM interfaces.
        // Generate native-to-managed wrappers for each witness table entry.
        processInstsOfType<IRWitnessTable>(
            kIROp_WitnessTable,
            [this](IRWitnessTable* table) { processWitnessTable(table); });
    }
};

void lowerComMethods(IRModule* module, ArtifactStyle artifactStyle, DiagnosticSink* sink)
{
    ComMethodLoweringContext context(module);
    context.diagnosticSink = sink;
    // Only a host target counts references (see `lowerComInterfaces`), and an argument that a
    // call converts for native code, such as a `String`, can own counted memory there.
    context.pinsConvertedArguments = (artifactStyle == ArtifactStyle::Host);

    return context.processModule();
}
} // namespace Slang
