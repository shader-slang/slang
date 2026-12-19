// unit-test-entry-point-scoping.cpp
//
// Pins the scoping rules for entry-point discovery: `IModule::findEntryPointByName` finds
// only the entry points defined in that module (not the ones defined in modules it imports),
// and a linked program contains only the entry points that were explicitly composed into it
// as `IEntryPoint` components.

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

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

    // `clear_main` calls `nestedValue` so that `main` is a genuine consumer of `nested0`'s
    // code, rather than a module carrying an unused import.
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

    // A module does not find entry points defined in a module it imports. The out parameter
    // is left unchanged on failure rather than cleared, which the pre-filled pointer pins:
    // a caller-provided value survives the failed call as-is.
    slang::IEntryPoint* outEntryPoint = mainEntryPoint.get();
    SLANG_CHECK_ABORT(
        mainModule->findEntryPointByName("clear_nested0", &outEntryPoint) == SLANG_FAIL);
    SLANG_CHECK_ABORT(outEntryPoint == mainEntryPoint.get());

    // The same entry point is found on the module that defines it.
    ComPtr<slang::IEntryPoint> nestedEntryPoint;
    SLANG_CHECK_ABORT(
        nestedModule->findEntryPointByName("clear_nested0", nestedEntryPoint.writeRef()) ==
        SLANG_OK);
    SLANG_CHECK_ABORT(nestedEntryPoint != nullptr);

    // `findAndCheckEntryPoint` applies the same module scoping. On the importing module the
    // name is not an already-discovered entry point, so the lookup falls through to
    // `findAndValidateEntryPoint`, which rejects a function defined in another module; on
    // the defining module the already-discovered entry point is returned directly.
    ComPtr<slang::IEntryPoint> checkedEntryPoint;
    SLANG_CHECK_ABORT(SLANG_FAILED(mainModule->findAndCheckEntryPoint(
        "clear_nested0",
        SLANG_STAGE_COMPUTE,
        checkedEntryPoint.writeRef(),
        diagnostics.writeRef())));
    SLANG_CHECK_ABORT(
        nestedModule->findAndCheckEntryPoint(
            "clear_nested0",
            SLANG_STAGE_COMPUTE,
            checkedEntryPoint.writeRef(),
            diagnostics.writeRef()) == SLANG_OK);
    SLANG_CHECK_ABORT(checkedEntryPoint != nullptr);

    // Each module reports exactly the entry points defined in its own source, and the
    // by-index accessor exposes the same own-module entry points — both accessors return
    // the module's one cached entry-point object, so pointer identity is pinned here.
    // An out-of-range index fails with `SLANG_E_INVALID_ARG`.
    SLANG_CHECK_ABORT(mainModule->getDefinedEntryPointCount() == 1);
    SLANG_CHECK_ABORT(nestedModule->getDefinedEntryPointCount() == 1);
    ComPtr<slang::IEntryPoint> definedEntryPoint;
    SLANG_CHECK_ABORT(
        mainModule->getDefinedEntryPoint(0, definedEntryPoint.writeRef()) == SLANG_OK);
    SLANG_CHECK_ABORT(definedEntryPoint != nullptr);
    SLANG_CHECK_ABORT(definedEntryPoint.get() == mainEntryPoint.get());
    ComPtr<slang::IEntryPoint> outOfRangeEntryPoint;
    SLANG_CHECK_ABORT(
        mainModule->getDefinedEntryPoint(1, outOfRangeEntryPoint.writeRef()) ==
        SLANG_E_INVALID_ARG);
    SLANG_CHECK_ABORT(
        mainModule->getDefinedEntryPoint(-1, outOfRangeEntryPoint.writeRef()) ==
        SLANG_E_INVALID_ARG);
    // The out-of-range failure leaves the out parameter unchanged as well.
    slang::IEntryPoint* outOfRangeRaw = definedEntryPoint.get();
    SLANG_CHECK_ABORT(mainModule->getDefinedEntryPoint(1, &outOfRangeRaw) == SLANG_E_INVALID_ARG);
    SLANG_CHECK_ABORT(outOfRangeRaw == definedEntryPoint.get());
    // A linked program contains only the entry points explicitly composed into it, so linking
    // a module by itself exposes none, even though the module (and everything it imports) is
    // part of the linked program's dependency graph.
    ComPtr<slang::IComponentType> linkedModule;
    SLANG_CHECK_ABORT(
        mainModule->link(linkedModule.writeRef(), diagnostics.writeRef()) == SLANG_OK);
    SLANG_CHECK_ABORT(linkedModule->getLayout()->getEntryPointCount() == 0);

    // Composing the two entry points explicitly exposes exactly those two in the linked
    // program's reflection, reachable by name through `ProgramLayout::findEntryPointByName`.
    // `nestedModule` is deliberately not a component: composing an entry point brings its
    // defining module's code into the program on its own.
    slang::IComponentType* components[] = {
        mainModule.get(),
        definedEntryPoint.get(),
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
