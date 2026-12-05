// unit-test-conformance-id-override-conflict.cpp

// Test that a conformanceIdOverride passed to createTypeConformanceComponentType that
// disagrees with a source-declared [__ConformanceID(...)] ID is diagnosed when the
// conformance component generates its IR (in the component's constructor), instead of
// silently racing at link time (shader-slang/slang#14783).

#include "core/slang-io.h"
#include "core/slang-process.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <stdio.h>
#include <stdlib.h>

using namespace Slang;

SLANG_UNIT_TEST(conformanceIdOverrideConflict, NoRenderApi)
{
    const char* userSourceBody = R"(
        public interface ILight
        {
            float intensity();
        }

        public struct PointLight : [__ConformanceID(1)] ILight
        {
            float intensity() { return 0.0; }
        }
        )";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);

    // A target is needed for the module to expose a type layout at all.
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_HLSL;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "m",
        "m.slang",
        userSourceBody,
        diagnosticBlob.writeRef());
    SLANG_CHECK(module != nullptr);

    auto pointLightType = module->getLayout()->findTypeByName("PointLight");
    auto lightType = module->getLayout()->findTypeByName("ILight");
    SLANG_CHECK(pointLightType != nullptr);
    SLANG_CHECK(lightType != nullptr);

    // An override that disagrees with the source-declared ID is diagnosed: the two are
    // both explicit sources of the same ID, and a silent winner at link time would
    // mis-dispatch.
    {
        ComPtr<slang::ITypeConformance> typeConformance;
        auto result = session->createTypeConformanceComponentType(
            pointLightType,
            lightType,
            typeConformance.writeRef(),
            5,
            diagnosticBlob.writeRef());
        SLANG_CHECK(result == SLANG_OK);
        SLANG_CHECK(typeConformance != nullptr);
        SLANG_CHECK(diagnosticBlob != nullptr);
        auto diagnostics = UnownedStringSlice((const char*)diagnosticBlob->getBufferPointer());
        SLANG_CHECK(diagnostics.indexOf(toSlice("conflicting explicit conformance IDs")) != -1);
    }

    // An override that agrees with the source-declared ID is a no-op, not a conflict.
    {
        ComPtr<slang::ITypeConformance> typeConformance;
        auto result = session->createTypeConformanceComponentType(
            pointLightType,
            lightType,
            typeConformance.writeRef(),
            1,
            diagnosticBlob.writeRef());
        SLANG_CHECK(result == SLANG_OK);
        SLANG_CHECK(typeConformance != nullptr);
        if (diagnosticBlob != nullptr)
        {
            auto diagnostics = UnownedStringSlice((const char*)diagnosticBlob->getBufferPointer());
            SLANG_CHECK(diagnostics.indexOf(toSlice("conflicting explicit conformance IDs")) == -1);
        }
    }
}
