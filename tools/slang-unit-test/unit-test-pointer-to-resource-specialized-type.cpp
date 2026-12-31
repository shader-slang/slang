// unit-test-pointer-to-resource-specialized-type.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

/// Return the diagnostics of the layout of a SPIR-V program that declares the global parameter
/// `parameterDeclaration` and whose global type parameter `TScene` is `sceneTypeName`. If
/// `shouldSpecializeMaterial` is set, `TScene` is instead the type that
/// `ISession::specializeType` makes from `sceneTypeName` and `ConstantMaterial`.
static String getLayoutDiagnosticsForSceneType(
    UnitTestContext* unitTestContext,
    const char* parameterDeclaration,
    const char* sceneTypeName,
    bool shouldSpecializeMaterial)
{
    String source = R"(
        interface IMaterial
        {
            float4 getColor();
        }

        struct ConstantMaterial : IMaterial
        {
            float4 color;
            float4 getColor() { return color; }
        }

        struct WithTexture
        {
            Texture2D texture;
            float4 value;
        }

        struct SceneWithTexturePointer
        {
            WithTexture* data;
            IMaterial material;
        }

        struct SceneWithPlainPointer
        {
            float4* data;
            IMaterial material;
        }

        type_param TScene;

        RWStructuredBuffer<float4> output;

        [shader("compute")]
        [numthreads(1, 1, 1)]
        void computeMain()
        {
            output[0] = float4(1.0);
        }
        )";
    source.append(parameterDeclaration);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(
        unitTestContext->slangGlobalSession->createSession(sessionDesc, session.writeRef()) ==
        SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "pointerToResourceInSpecializedType",
        "pointerToResourceInSpecializedType.slang",
        source.getBuffer(),
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IEntryPoint> entryPoint;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entryPoint.writeRef())));

    slang::IComponentType* components[] = {module, entryPoint};
    ComPtr<slang::IComponentType> program;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(session->createCompositeComponentType(components, 2, program.writeRef())));
    SLANG_CHECK_ABORT(program->getSpecializationParamCount() == 1);

    auto reflection = module->getLayout();
    SLANG_CHECK_ABORT(reflection != nullptr);
    auto sceneType = reflection->findTypeByName(sceneTypeName);
    SLANG_CHECK_ABORT(sceneType != nullptr);

    if (shouldSpecializeMaterial)
    {
        auto materialType = reflection->findTypeByName("ConstantMaterial");
        SLANG_CHECK_ABORT(materialType != nullptr);

        auto materialArg = slang::SpecializationArg::fromType(materialType);
        sceneType = session->specializeType(sceneType, &materialArg, 1, nullptr);
        SLANG_CHECK_ABORT(sceneType != nullptr);
        SLANG_CHECK_ABORT(sceneType->getKind() == slang::TypeReflection::Kind::Specialized);
    }

    auto sceneArg = slang::SpecializationArg::fromType(sceneType);
    ComPtr<slang::IComponentType> specializedProgram;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(program->specialize(&sceneArg, 1, specializedProgram.writeRef(), nullptr)));
    SLANG_CHECK_ABORT(specializedProgram != nullptr);

    diagnosticBlob = nullptr;
    specializedProgram->getLayout(0, diagnosticBlob.writeRef());
    if (!diagnosticBlob)
        return String();
    return String(UnownedStringSlice(
        (const char*)diagnosticBlob->getBufferPointer(),
        diagnosticBlob->getBufferSize()));
}

// A pointer to data that holds a texture is an error in a global parameter on a target that
// takes textures out of the data that holds them (E39034). The check walks the layout of the
// parameter, and the layout of a type that a host specialized wraps the layout that holds the
// pointer.
//
// Consider a host that chooses `ConstantMaterial` for the interface-typed field `material` of a
// scene type with `ISession::specializeType`, and passes the result as the argument of the
// global type parameter `TScene`. The layout of the parameter `gScene` is then the layout of the
// specialized type, which wraps the layout of the scene struct, whose field `data` is the
// pointer.
SLANG_UNIT_TEST(pointerToResourceInSpecializedType, NoRenderApi)
{
    // Without the specialization, the layout of the parameter is the layout of the struct.
    auto diagnostics = getLayoutDiagnosticsForSceneType(
        unitTestContext,
        "uniform TScene gScene;",
        "SceneWithTexturePointer",
        false);
    SLANG_CHECK(diagnostics.indexOf(toSlice("E39034")) != -1);

    // The specialized type is the type of the parameter.
    diagnostics = getLayoutDiagnosticsForSceneType(
        unitTestContext,
        "uniform TScene gScene;",
        "SceneWithTexturePointer",
        true);
    SLANG_CHECK(diagnostics.indexOf(toSlice("E39034")) != -1);

    // The specialized type is behind a pointer, and the pointer to the texture is behind that.
    diagnostics = getLayoutDiagnosticsForSceneType(
        unitTestContext,
        "uniform TScene* gScene;",
        "SceneWithTexturePointer",
        true);
    SLANG_CHECK(diagnostics.indexOf(toSlice("E39034")) != -1);

    // A pointer to plain data stays legal in a specialized type.
    diagnostics = getLayoutDiagnosticsForSceneType(
        unitTestContext,
        "uniform TScene gScene;",
        "SceneWithPlainPointer",
        true);
    SLANG_CHECK(diagnostics.indexOf(toSlice("error")) == -1);

    diagnostics = getLayoutDiagnosticsForSceneType(
        unitTestContext,
        "uniform TScene* gScene;",
        "SceneWithPlainPointer",
        true);
    SLANG_CHECK(diagnostics.indexOf(toSlice("error")) == -1);
}
