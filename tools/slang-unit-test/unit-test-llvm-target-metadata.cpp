// unit-test-llvm-target-metadata.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Checks that the code of a host program that the LLVM back end generates for `format` has
// metadata.
static void checkLLVMTargetHasMetadata(
    slang::IGlobalSession* globalSession,
    SlangCompileTarget format,
    const char* moduleName)
{
    slang::TargetDesc targetDesc = {};
    targetDesc.format = format;

    slang::CompilerOptionEntry emitViaLLVM = {};
    emitViaLLVM.name = slang::CompilerOptionName::EmitCPUMethod;
    emitViaLLVM.value.kind = slang::CompilerOptionValueKind::Int;
    emitViaLLVM.value.intValue0 = int(SLANG_EMIT_CPU_VIA_LLVM);

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = &emitViaLLVM;
    sessionDesc.compilerOptionEntryCount = 1;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    const char* source = R"(
        export __extern_cpp int addOne(int value)
        {
            return value + 1;
        }
        )";

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        moduleName,
        "llvmTargetMetadata.slang",
        source,
        diagnostics.writeRef()));
    if (!module && diagnostics)
    {
        getTestReporter()->message(
            TestMessageType::TestFailure,
            (const char*)diagnostics->getBufferPointer());
    }
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(module->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> code;
    SLANG_CHECK_ABORT(
        linked->getTargetCode(0, code.writeRef(), diagnostics.writeRef()) == SLANG_OK);
    SLANG_CHECK(code != nullptr && code->getBufferSize() != 0);

    ComPtr<slang::IMetadata> metadata;
    SLANG_CHECK(
        linked->getTargetMetadata(0, metadata.writeRef(), diagnostics.writeRef()) == SLANG_OK);
    SLANG_CHECK_ABORT(metadata != nullptr);

    // A host program has no parameter with a binding, so the metadata says of any location
    // that the code does not use it.
    bool isUsed = true;
    SLANG_CHECK(
        metadata->isParameterLocationUsed(SLANG_PARAMETER_CATEGORY_UNIFORM, 0, 0, isUsed) ==
        SLANG_OK);
    SLANG_CHECK(!isUsed);
}

// The C++ back end gives the metadata of the linked program with the code that it generates,
// and a caller of the compiler reads it with `getTargetMetadata`. The code of the LLVM back
// end has the same metadata, whether the output is LLVM IR or object code.
SLANG_UNIT_TEST(llvmTargetMetadata, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    checkLLVMTargetHasMetadata(globalSession, SLANG_HOST_LLVM_IR, "llvmTargetMetadataIR");
    checkLLVMTargetHasMetadata(globalSession, SLANG_HOST_OBJECT_CODE, "llvmTargetMetadataObject");
}
