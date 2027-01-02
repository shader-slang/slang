// unit-test-find-field-index-base-struct-reflection.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// Test that `findFieldIndexByName` handles a struct layout whose first field is the base of the
// struct. That field is declared by an inheritance clause instead of a variable, and reflection
// reports its name as `$base`.

SLANG_UNIT_TEST(findFieldIndexBaseStructReflection, NoRenderApi)
{
    const char* userSourceBody = R"(
        struct B { float x; };
        struct S : B { float y; };
        uniform S gUniform;
        ConstantBuffer<S> gConstantBuffer;
        uniform TextureFootprint2D gFootprint;
        namespace NS { struct D : B { float z; }; }
        uniform NS::D gNamespaced;
        )";
    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module = session->loadModuleFromSourceString(
        "m",
        "m.slang",
        userSourceBody,
        diagnosticBlob.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    auto reflection = module->getLayout();
    SLANG_CHECK_ABORT(reflection != nullptr);
    SLANG_CHECK_ABORT(reflection->getParameterCount() == 4);

    auto checkLayout = [](slang::TypeLayoutReflection* typeLayout, const char* fieldName)
    {
        SLANG_CHECK_ABORT(typeLayout != nullptr);
        SLANG_CHECK_ABORT(typeLayout->getFieldCount() == 2);
        SLANG_CHECK(UnownedStringSlice(typeLayout->getFieldByIndex(0)->getName()) == "$base");
        SLANG_CHECK(typeLayout->findFieldIndexByName("$base") == 0);
        SLANG_CHECK(typeLayout->findFieldIndexByName(fieldName) == 1);
        SLANG_CHECK(typeLayout->findFieldIndexByName("noSuchField") == -1);
    };

    checkLayout(reflection->getParameterByIndex(0)->getTypeLayout(), "y");
    checkLayout(reflection->getParameterByIndex(1)->getTypeLayout()->getElementTypeLayout(), "y");
    checkLayout(reflection->getParameterByIndex(2)->getTypeLayout(), "_isSingleLevel");

    // A qualified name matches the base field like any other field.
    auto structLayout = reflection->getParameterByIndex(0)->getTypeLayout();
    SLANG_CHECK(structLayout->findFieldIndexByName("S::y") == 1);
    SLANG_CHECK(structLayout->findFieldIndexByName("S::$base") == 0);
    SLANG_CHECK(structLayout->findFieldIndexByName("S.$base") == 0);
    SLANG_CHECK(structLayout->findFieldIndexByName("B::$base") == -1);

    auto namespacedLayout = reflection->getParameterByIndex(3)->getTypeLayout();
    checkLayout(namespacedLayout, "z");
    SLANG_CHECK(namespacedLayout->findFieldIndexByName("NS::D::z") == 1);
    SLANG_CHECK(namespacedLayout->findFieldIndexByName("NS::D::$base") == 0);
    SLANG_CHECK(namespacedLayout->findFieldIndexByName("D::$base") == 0);
    SLANG_CHECK(namespacedLayout->findFieldIndexByName("Other::D::$base") == -1);
}
