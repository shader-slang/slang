// unit-test-specialize-type.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// This test exercises the public `specializeType` API error path.
//
// The `LoopNode<P>` pattern is intentionally only ill-formed after `P` is concretely
// specialized. Using `__packBranch(P, EmptyNode, LoopNode<P>)` keeps module loading and
// reflection valid for the unspecialized type, but specializing `LoopNode<int>` forces the
// non-empty branch and produces an infinitely recursive type. The API should report the
// recursion diagnostic and return `nullptr` instead of leaking an exception.
SLANG_UNIT_TEST(specializeTypeInfiniteRecursion, NoRenderApi)
{
    const char* source = R"(
        struct EmptyNode
        {
            int marker;
        }

        struct LoopNode<each P>
        {
            __packBranch(P, EmptyNode, LoopNode<P>) next;
        }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "specializeTypeInfiniteRecursion",
        "specializeTypeInfiniteRecursion.slang",
        source,
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto layout = module->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);

    auto recursiveType = layout->findTypeByName("LoopNode<int>");
    SLANG_CHECK_ABORT(recursiveType != nullptr);

    diagnosticBlob = nullptr;
    auto specializedType =
        session->specializeType(recursiveType, nullptr, 0, diagnosticBlob.writeRef());
    SLANG_CHECK(specializedType == nullptr);
    SLANG_CHECK(diagnosticBlob != nullptr);
    auto diagnostics = UnownedStringSlice(
        (const char*)diagnosticBlob->getBufferPointer(),
        diagnosticBlob->getBufferSize());
    SLANG_CHECK(diagnostics.indexOf(toSlice("maximum type nesting level exceeded")) != -1);

    diagnosticBlob = nullptr;
    specializedType = layout->specializeType(recursiveType, 0, nullptr, diagnosticBlob.writeRef());
    SLANG_CHECK(specializedType == nullptr);
    SLANG_CHECK(diagnosticBlob != nullptr);
    diagnostics = UnownedStringSlice(
        (const char*)diagnosticBlob->getBufferPointer(),
        diagnosticBlob->getBufferSize());
    SLANG_CHECK(diagnostics.indexOf(toSlice("maximum type nesting level exceeded")) != -1);
}

// This test exercises the public reflection `specializeType` API success path: an
// existential-typed field concretized through `ProgramLayout::specializeType`.
//
// `Holder` has an `INode` field, so specializing `Holder` with `Leaf` (a concrete
// `INode`) must succeed: the call returns the specialized type and no diagnostics,
// and the result reflects as `Kind::Specialized` — the documented kind for a type
// produced by this API — rather than an error or the unspecialized input.
SLANG_UNIT_TEST(specializeTypeSuccessPath, NoRenderApi)
{
    const char* source = R"(
        interface INode
        {
            int getValue();
        }

        struct Leaf : INode
        {
            int value;
            int getValue() { return value; }
        }

        struct Holder
        {
            INode node;
            int extra;
        }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "specializeTypeSuccessPath",
        "specializeTypeSuccessPath.slang",
        source,
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto layout = module->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);

    auto holderType = layout->findTypeByName("Holder");
    SLANG_CHECK_ABORT(holderType != nullptr);

    auto leafType = layout->findTypeByName("Leaf");
    SLANG_CHECK_ABORT(leafType != nullptr);

    diagnosticBlob = nullptr;
    slang::TypeReflection* typeArgs[] = {leafType};
    auto specializedType =
        layout->specializeType(holderType, 1, typeArgs, diagnosticBlob.writeRef());
    SLANG_CHECK(specializedType != nullptr);
    SLANG_CHECK(diagnosticBlob == nullptr);
    SLANG_CHECK(specializedType->getKind() == slang::TypeReflection::Kind::Specialized);
}

// A program layout can specialize a box using a conformance declared in its primary
// translation unit, which is compiled by the request outside the session's module loader.
// The source module selects Slang 2026. The reflection query uses the session's Slang 202c rules.
SLANG_UNIT_TEST(specializeTypeSeesPrimaryModuleExtension, NoRenderApi)
{
    const char* source = R"(
        #language slang 2026
        interface IValue { int get(); }
        struct Payload { int value; };
        extension Payload : IValue { int get() { return value; } }
        struct Unrelated { int get() { return 1; } };
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef())));
    ComPtr<slang::ICompileRequest> request;
    request.attach(spCreateCompileRequest(globalSession));
    SLANG_CHECK_ABORT(request != nullptr);
    spAddCodeGenTarget(request, SLANG_HLSL);
    const char* options[] = {"-std", "202c"};
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(spProcessCommandLineArguments(request, options, SLANG_COUNT_OF(options))));
    const int unit = spAddTranslationUnit(request, SLANG_SOURCE_LANGUAGE_SLANG, "primary");
    spAddTranslationUnitSourceString(request, unit, "primary.slang", source);
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(spCompile(request)));

    auto layout = slang::ShaderReflection::get(request);
    SLANG_CHECK_ABORT(layout != nullptr);
    auto boxType = layout->findTypeByName("dyn IValue");
    auto interfaceType = layout->findTypeByName("IValue");
    auto payloadType = layout->findTypeByName("Payload");
    auto unrelatedType = layout->findTypeByName("Unrelated");
    SLANG_CHECK_ABORT(boxType && interfaceType);
    SLANG_CHECK_ABORT(payloadType && unrelatedType);

    slang::TypeReflection* conformingArgs[] = {payloadType};
    ComPtr<slang::IBlob> diagnostics;
    auto specializedType =
        layout->specializeType(boxType, 1, conformingArgs, diagnostics.writeRef());
    SLANG_CHECK_ABORT(specializedType != nullptr);
    SLANG_CHECK(diagnostics == nullptr);
    SLANG_CHECK(specializedType->getKind() == slang::TypeReflection::Kind::Specialized);

    // Having the required method does not supply a conformance witness.
    slang::TypeReflection* unrelatedArgs[] = {unrelatedType};
    SLANG_CHECK(
        layout->specializeType(boxType, 1, unrelatedArgs, diagnostics.writeRef()) == nullptr);
    SLANG_CHECK_ABORT(diagnostics != nullptr);
    auto message = UnownedStringSlice(
        (const char*)diagnostics->getBufferPointer(),
        diagnostics->getBufferSize());
    SLANG_CHECK(message.indexOf(toSlice("type argument doesn't conform to interface")) != -1);

    // The module's version only applies to its source. The API requires an explicit box.
    diagnostics = nullptr;
    SLANG_CHECK(
        layout->specializeType(interfaceType, 1, conformingArgs, diagnostics.writeRef()) ==
        nullptr);
    SLANG_CHECK_ABORT(diagnostics != nullptr);
    message = UnownedStringSlice(
        (const char*)diagnostics->getBufferPointer(),
        diagnostics->getBufferSize());
    SLANG_CHECK(message.indexOf(toSlice("is not a value type")) != -1);
}

// A program layout can be created before the session loads an extension. Queries on
// that layout and on the session can both use the extension's conformance once loaded.
SLANG_UNIT_TEST(specializeTypeSeesExtensionsLoadedAfterLayout, NoRenderApi)
{
    const char* payloadSource = R"(
        module specializeTypePayload;
        public interface IValue { int get(); }
        public struct Payload { public int value; };
        )";
    const char* extensionSource = R"(
        module specializeTypeExtension;
        import specializeTypePayload;
        public extension Payload : IValue { public int get() { return value; } }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef())));

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targets = &targetDesc;
    sessionDesc.targetCount = 1;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    auto payloadModule = session->loadModuleFromSourceString(
        "specializeTypePayload",
        "specialize-type-payload.slang",
        payloadSource);
    SLANG_CHECK_ABORT(payloadModule != nullptr);
    auto layout = payloadModule->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);
    auto boxType = layout->findTypeByName("dyn IValue");
    auto payloadType = layout->findTypeByName("Payload");
    SLANG_CHECK_ABORT(boxType && payloadType);

    slang::TypeReflection* layoutArgs[] = {payloadType};
    const auto sessionArg = slang::SpecializationArg::fromType(payloadType);
    SLANG_CHECK(layout->specializeType(boxType, 1, layoutArgs, nullptr) == nullptr);
    SLANG_CHECK(session->specializeType(boxType, &sessionArg, 1, nullptr) == nullptr);

    // Only the session loads this module. The existing layout's dependencies still
    // come from the module declaring the payload.
    auto extensionModule = session->loadModuleFromSourceString(
        "specializeTypeExtension",
        "specialize-type-extension.slang",
        extensionSource);
    SLANG_CHECK_ABORT(extensionModule != nullptr);
    auto layoutResult = layout->specializeType(boxType, 1, layoutArgs, nullptr);
    SLANG_CHECK_ABORT(layoutResult != nullptr);
    SLANG_CHECK(layoutResult->getKind() == slang::TypeReflection::Kind::Specialized);
    SLANG_CHECK(session->specializeType(boxType, &sessionArg, 1, nullptr) != nullptr);
}
