// unit-test-entry-point-scoping.cpp
//
// Pins the scoping rules for entry-point discovery: `IModule::findEntryPointByName` finds
// only the entry points defined in that module (not the ones defined in modules it imports),
// and a linked program contains only the entry points that were explicitly composed into it
// as `IEntryPoint` components.

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <stdio.h>

using namespace Slang;

// Both modules are loaded from source strings in the same session, so `import nested0;`
// resolves to the already-loaded module by name. This exercises the same entry-point scoping
// path as a file-backed import without needing a search path.
SLANG_UNIT_TEST(entryPointScoping, NoRenderApi)
{
    const char* nestedSource = R"(
        public int nestedValue() { return 7; }

        [shader("compute")]
        [numthreads(1, 1, 1)]
        void clear_nested0(uint3 tid : SV_DispatchThreadID)
        {
        }
    )";

    const char* mainSource = R"(
        import nested0;

        [shader("compute")]
        [numthreads(1, 1, 1)]
        void clear_main(uint3 tid : SV_DispatchThreadID)
        {
            int v = nestedValue();
        }
    )";

    auto globalSession = unitTestContext->slangGlobalSession;
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    targetDesc.profile = globalSession->findProfile("sm_5_0");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnostics;
    ComPtr<slang::IModule> nestedModule(session->loadModuleFromSourceString(
        "nested0",
        "nested0.slang",
        nestedSource,
        diagnostics.writeRef()));
    SLANG_CHECK_ABORT(nestedModule != nullptr);

    ComPtr<slang::IModule> mainModule(session->loadModuleFromSourceString(
        "main",
        "main.slang",
        mainSource,
        diagnostics.writeRef()));
    SLANG_CHECK_ABORT(mainModule != nullptr);

    // A module finds the entry points defined in its own source.
    ComPtr<slang::IEntryPoint> mainEntryPoint;
    SLANG_CHECK_ABORT(
        mainModule->findEntryPointByName("clear_main", mainEntryPoint.writeRef()) == SLANG_OK);
    SLANG_CHECK_ABORT(mainEntryPoint != nullptr);

    // A module does not find entry points defined in a module it imports.
    ComPtr<slang::IEntryPoint> importedEntryPoint;
    SLANG_CHECK_ABORT(
        mainModule->findEntryPointByName("clear_nested0", importedEntryPoint.writeRef()) ==
        SLANG_FAIL);

    // The same entry point is found on the module that defines it.
    ComPtr<slang::IEntryPoint> nestedEntryPoint;
    SLANG_CHECK_ABORT(
        nestedModule->findEntryPointByName("clear_nested0", nestedEntryPoint.writeRef()) ==
        SLANG_OK);
    SLANG_CHECK_ABORT(nestedEntryPoint != nullptr);

    // Each module reports exactly the entry points defined in its own source.
    SLANG_CHECK_ABORT(mainModule->getDefinedEntryPointCount() == 1);
    SLANG_CHECK_ABORT(nestedModule->getDefinedEntryPointCount() == 1);

    // A linked program contains only the entry points explicitly composed into it, so linking
    // a module by itself exposes none, even though the module (and everything it imports) is
    // part of the linked program's dependency graph.
    ComPtr<slang::IComponentType> linkedModule;
    SLANG_CHECK_ABORT(
        mainModule->link(linkedModule.writeRef(), diagnostics.writeRef()) == SLANG_OK);
    SLANG_CHECK_ABORT(linkedModule->getLayout()->getEntryPointCount() == 0);

    // Composing the two entry points explicitly exposes exactly those two in the linked
    // program's reflection, reachable by name through `ProgramLayout::findEntryPointByName`.
    slang::IComponentType* components[] = {
        mainModule.get(),
        mainEntryPoint.get(),
        nestedEntryPoint.get()};
    ComPtr<slang::IComponentType> program;
    SLANG_CHECK_ABORT(
        session->createCompositeComponentType(
            components,
            SLANG_COUNT_OF(components),
            program.writeRef(),
            diagnostics.writeRef()) == SLANG_OK);
    ComPtr<slang::IComponentType> linkedProgram;
    SLANG_CHECK_ABORT(program->link(linkedProgram.writeRef(), diagnostics.writeRef()) == SLANG_OK);
    auto layout = linkedProgram->getLayout();
    SLANG_CHECK_ABORT(layout->getEntryPointCount() == 2);
    SLANG_CHECK_ABORT(layout->findEntryPointByName("clear_main") != nullptr);
    SLANG_CHECK_ABORT(layout->findEntryPointByName("clear_nested0") != nullptr);
}
