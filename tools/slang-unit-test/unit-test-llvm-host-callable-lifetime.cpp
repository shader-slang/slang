// unit-test-llvm-host-callable-lifetime.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// When Slang emits a host-callable target through LLVM, the JIT-compiled code lives in the shared
// library object that `getEntryPointHostCallable` returns. The artifact that owns the library must
// be released together with the program that produced it. If a reference to the artifact leaks,
// every compilation keeps a whole LLVM JIT alive, and a long-running process such as test-server
// grows by about 1 MB per compilation.
//
// Consider a host that compiles one kernel, takes the shared library, and then releases the
// session and the program. After the host releases its own reference to the shared library, no
// other reference must remain.
SLANG_UNIT_TEST(llvmHostCallableLifetime, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    if (SLANG_FAILED(globalSession->checkPassThroughSupport(SLANG_PASS_THROUGH_LLVM)))
    {
        SLANG_IGNORE_TEST;
    }

    ComPtr<ISlangSharedLibrary> sharedLibrary;
    {
        slang::TargetDesc targetDesc = {};
        targetDesc.format = SLANG_SHADER_HOST_CALLABLE;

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
        SLANG_CHECK_ABORT(
            globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

        const char* source = R"(
            RWStructuredBuffer<int> outputBuffer;

            [shader("compute")]
            [numthreads(4, 1, 1)]
            void computeMain(uint3 tid : SV_DispatchThreadID)
            {
                outputBuffer[tid.x] = int(tid.x);
            }
            )";

        ComPtr<slang::IBlob> diagnostics;
        ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
            "llvmHostCallableLifetime",
            "llvmHostCallableLifetime.slang",
            source,
            diagnostics.writeRef()));
        SLANG_CHECK_ABORT(module != nullptr);

        ComPtr<slang::IEntryPoint> entryPoint;
        module->findEntryPointByName("computeMain", entryPoint.writeRef());
        SLANG_CHECK_ABORT(entryPoint != nullptr);

        slang::IComponentType* components[] = {module, entryPoint};
        ComPtr<slang::IComponentType> program;
        SLANG_CHECK_ABORT(
            session->createCompositeComponentType(components, 2, program.writeRef(), nullptr) ==
            SLANG_OK);

        ComPtr<slang::IComponentType> linked;
        SLANG_CHECK_ABORT(program->link(linked.writeRef(), nullptr) == SLANG_OK);

        SLANG_CHECK_ABORT(
            linked->getEntryPointHostCallable(
                0,
                0,
                sharedLibrary.writeRef(),
                diagnostics.writeRef()) == SLANG_OK);
        SLANG_CHECK_ABORT(sharedLibrary->findFuncByName("computeMain") != nullptr);
    }

    // The session, the module, and the programs are released at the end of the scope above, so
    // the reference that this test holds is the last one.
    const uint32_t remainingReferences = sharedLibrary.detach()->release();
    SLANG_CHECK(remainingReferences == 0);
}
