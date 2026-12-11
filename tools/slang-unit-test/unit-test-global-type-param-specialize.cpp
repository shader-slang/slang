// unit-test-global-type-param-specialize.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <string.h>

using namespace Slang;

// Positive companion to the E38207 diagnostic from #11316: a module-scope
// `type_param T : IFoo` that *is* given a concrete binding via
// `IComponentType::specialize` must compile cleanly (no E38207) and produce
// code. This exercises the success path of `specializeGlobalGenericParameters`
// — the loop that the diagnostic change touches — which is otherwise only
// covered by GPU/disabled compute tests.
SLANG_UNIT_TEST(globalTypeParamSpecialize, NoRenderApi)
{
    const char* userSourceBody = R"(
        interface IFoo { int get(); }
        struct FooImpl : IFoo { int get() { return 42; } }

        // Module-scope generic parameter (global `type_param`).
        type_param T : IFoo;

        RWStructuredBuffer<int> outputBuffer;

        [shader("compute")]
        [numthreads(1, 1, 1)]
        void computeMain()
        {
            T t;
            outputBuffer[0] = t.get();
        }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");
    slang::CompilerOptionEntry languageVersion = {};
    languageVersion.name = slang::CompilerOptionName::LanguageVersion;
    languageVersion.value.kind = slang::CompilerOptionValueKind::Int;
    languageVersion.value.intValue0 = SLANG_LANGUAGE_VERSION_LEGACY;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntryCount = 1;
    sessionDesc.compilerOptionEntries = &languageVersion;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "m",
        "m.slang",
        userSourceBody,
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IEntryPoint> entryPoint;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entryPoint.writeRef())));

    // Compose the module + entry point so the program carries the module-scope
    // `type_param` as a specialization parameter.
    slang::IComponentType* components[] = {module, entryPoint};
    ComPtr<slang::IComponentType> program;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(session->createCompositeComponentType(components, 2, program.writeRef())));

    // The global `type_param T` shows up as a specialization parameter.
    SLANG_CHECK(program->getSpecializationParamCount() == 1);

    // Bind it to a conforming type and confirm specialization succeeds.
    slang::SpecializationArg specArgs[] = {
        slang::SpecializationArg::fromType(program->getLayout()->findTypeByName("FooImpl"))};
    ComPtr<slang::IComponentType> specialized;
    diagnosticBlob = nullptr;
    auto result =
        program->specialize(specArgs, 1, specialized.writeRef(), diagnosticBlob.writeRef());
    SLANG_CHECK(SLANG_SUCCEEDED(result));
    SLANG_CHECK_ABORT(specialized != nullptr);

    ComPtr<slang::IComponentType> linkedProgram;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(specialized->link(linkedProgram.writeRef())));

    // Code generation must succeed and emit no E38207 diagnostic.
    ComPtr<slang::IBlob> code;
    diagnosticBlob = nullptr;
    linkedProgram->getEntryPointCode(0, 0, code.writeRef(), diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(code != nullptr && code->getBufferSize() != 0);
    if (diagnosticBlob && diagnosticBlob->getBufferPointer())
    {
        const char* diagnostics = (const char*)diagnosticBlob->getBufferPointer();
        SLANG_CHECK(strstr(diagnostics, "38207") == nullptr);
    }

    // Legacy proper-type checking boxes an interface argument. The resulting box does not
    // satisfy the constraint even though the named interface is a subtype of itself.
    auto interfaceType = program->getLayout()->findTypeByName("IFoo");
    SLANG_CHECK_ABORT(interfaceType != nullptr);
    auto invalidArgument = slang::SpecializationArg::fromType(interfaceType);
    ComPtr<slang::IComponentType> invalidSpecialization;
    diagnosticBlob = nullptr;
    SLANG_CHECK(SLANG_FAILED(program->specialize(
        &invalidArgument,
        1,
        invalidSpecialization.writeRef(),
        diagnosticBlob.writeRef())));
    SLANG_CHECK(invalidSpecialization == nullptr);
    SLANG_CHECK_ABORT(diagnosticBlob != nullptr);
    const char* diagnostics = (const char*)diagnosticBlob->getBufferPointer();
    SLANG_CHECK(strstr(diagnostics, "E38021") != nullptr);
}

// A reflected type argument has no source expression. Report a rejected binding at the
// declaration of the global type parameter.
SLANG_UNIT_TEST(globalTypeParamSpecializeDiagnosticLocation, NoRenderApi)
{
    const char* source = "interface IFoo {}\n"
                         "type_param T;\n";
    const char* sourcePath = "global-type-param-location.slang";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    const slang::CompilerOptionEntry languageVersion = {
        .name = slang::CompilerOptionName::LanguageVersion,
        .value = {.intValue0 = SLANG_LANGUAGE_VERSION_202C},
    };
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntryCount = 1;
    sessionDesc.compilerOptionEntries = &languageVersion;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    auto module =
        session->loadModuleFromSourceString("globalTypeParamLocation", sourcePath, source);
    SLANG_CHECK_ABORT(module != nullptr);
    SLANG_CHECK_ABORT(module->getSpecializationParamCount() == 1);
    auto layout = module->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);
    auto interfaceType = layout->findTypeByName("IFoo");
    auto boxType = layout->findTypeByName("dyn IFoo");
    SLANG_CHECK_ABORT(interfaceType != nullptr);
    SLANG_CHECK_ABORT(boxType != nullptr);

    auto interfaceArgument = slang::SpecializationArg::fromType(interfaceType);
    ComPtr<slang::IComponentType> specialized;
    ComPtr<slang::IBlob> diagnostics;
    SLANG_CHECK(SLANG_FAILED(
        module->specialize(&interfaceArgument, 1, specialized.writeRef(), diagnostics.writeRef())));
    SLANG_CHECK(specialized == nullptr);
    SLANG_CHECK_ABORT(diagnostics != nullptr);
    auto diagnosticText = static_cast<const char*>(diagnostics->getBufferPointer());
    SLANG_CHECK_ABORT(diagnosticText != nullptr);
    SLANG_CHECK(strstr(diagnosticText, "E30324") != nullptr);
    SLANG_CHECK(strstr(diagnosticText, "global-type-param-location.slang:2:12") != nullptr);

    auto boxArgument = slang::SpecializationArg::fromType(boxType);
    SLANG_CHECK(SLANG_SUCCEEDED(module->specialize(&boxArgument, 1, specialized.writeRef())));
    SLANG_CHECK(specialized != nullptr);
}
