// unit-test-ptr-layout.cpp

#include "slang-com-ptr.h"
#include "slang.h"
#include "slang/layout-and-binding/slang-type-layout.h"
#include "unit-test/slang-unit-test.h"

#include <stdio.h>
#include <stdlib.h>

using namespace Slang;

SLANG_UNIT_TEST(pointerTypeLayout, NoRenderApi)
{
    const char* testSource = "struct TestStruct {"
                             "   int3 member0;"
                             "   float member1;"
                             "};";

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK(slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntryCount = 1;
    slang::CompilerOptionEntry compilerOptionEntry = {};
    compilerOptionEntry.name = slang::CompilerOptionName::EmitSpirvViaGLSL;
    compilerOptionEntry.value.kind = slang::CompilerOptionValueKind::Int;
    compilerOptionEntry.value.intValue0 = 1;
    sessionDesc.compilerOptionEntries = &compilerOptionEntry;

    ComPtr<slang::ISession> session;
    SLANG_CHECK(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnosticBlob;
    auto module =
        session->loadModuleFromSourceString("m", "m.slang", testSource, diagnosticBlob.writeRef());
    SLANG_CHECK(module != nullptr);


    auto testBody = [&]()
    {
        auto reflection = module->getLayout();
        auto testStruct = reflection->findTypeByName("Ptr<TestStruct>");
        auto ptrLayout = reflection->getTypeLayout(testStruct);
        auto valueLayout = ptrLayout->getElementTypeLayout();
        SLANG_CHECK_ABORT(valueLayout->getFieldCount() == 2);
        SLANG_CHECK_ABORT(valueLayout->getFieldByIndex(1)->getOffset() == 12);
    };

    testBody();
}

/// Take a reference to the layout object behind a reflection handle.
static RefPtr<RefObject> retainTypeLayout(slang::TypeLayoutReflection* typeLayout)
{
    // The reflection API hands out the address of the compiler's own `TypeLayout` object.
    return static_cast<RefObject*>(reinterpret_cast<TypeLayout*>(typeLayout));
}

// A struct can refer to itself through a pointer, as `Node` does below, and the layout of the
// pointer then leads back to the layout of the struct that contains it. If the pointer layout
// owned the layout it points to, the two layouts would keep each other alive after the session
// that computed them is gone.
//
// Consider a host that asks for the layout of such a type in the three ways the reflection API
// offers, and then releases the session. The references that this test takes must be the only
// ones that remain.
SLANG_UNIT_TEST(selfReferentialPointerTypeLayoutLifetime, NoRenderApi)
{
    const char* testSource = R"(
        struct Node
        {
            Node* next;
            int value;
        }

        uniform Node* gHead;
        )";

    // The layout of `Node` as the layout of the program parameter `gHead` refers to it.
    RefPtr<RefObject> nodeLayoutOfParameter;

    // The layout of `Node` requested for the type itself.
    RefPtr<RefObject> nodeLayoutOfStruct;

    // The layout of `Node` as the layout requested for the type `Ptr<Node>` refers to it.
    RefPtr<RefObject> nodeLayoutOfPointer;

    {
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
            "selfReferentialPointerTypeLayoutLifetime",
            "selfReferentialPointerTypeLayoutLifetime.slang",
            testSource,
            diagnosticBlob.writeRef());
        SLANG_CHECK_ABORT(module != nullptr);

        auto reflection = module->getLayout();
        SLANG_CHECK_ABORT(reflection != nullptr);

        // Check that `ptrTypeLayout` is the layout of a pointer to `Node`, and that the layout of
        // the field `next` leads back to the same layout of `Node`. Return that layout.
        auto getNodeLayoutOfPointer =
            [&](slang::TypeLayoutReflection* ptrTypeLayout) -> slang::TypeLayoutReflection*
        {
            SLANG_CHECK_ABORT(ptrTypeLayout != nullptr);
            SLANG_CHECK_ABORT(ptrTypeLayout->getKind() == slang::TypeReflection::Kind::Pointer);
            auto nodeLayout = ptrTypeLayout->getElementTypeLayout();
            SLANG_CHECK_ABORT(nodeLayout != nullptr);
            SLANG_CHECK_ABORT(nodeLayout->getKind() == slang::TypeReflection::Kind::Struct);
            SLANG_CHECK_ABORT(nodeLayout->getFieldCount() == 2);
            auto nextTypeLayout = nodeLayout->getFieldByIndex(0)->getTypeLayout();
            SLANG_CHECK_ABORT(nextTypeLayout->getKind() == slang::TypeReflection::Kind::Pointer);
            SLANG_CHECK(nextTypeLayout->getElementTypeLayout() == nodeLayout);
            return nodeLayout;
        };

        SLANG_CHECK_ABORT(reflection->getParameterCount() == 1);
        nodeLayoutOfParameter = retainTypeLayout(
            getNodeLayoutOfPointer(reflection->getParameterByIndex(0)->getTypeLayout()));

        auto nodeType = reflection->findTypeByName("Node");
        SLANG_CHECK_ABORT(nodeType != nullptr);
        auto nodeLayout = reflection->getTypeLayout(nodeType);
        SLANG_CHECK_ABORT(nodeLayout != nullptr);
        SLANG_CHECK_ABORT(nodeLayout->getFieldCount() == 2);
        SLANG_CHECK(
            getNodeLayoutOfPointer(nodeLayout->getFieldByIndex(0)->getTypeLayout()) == nodeLayout);
        nodeLayoutOfStruct = retainTypeLayout(nodeLayout);

        auto ptrType = reflection->findTypeByName("Ptr<Node>");
        SLANG_CHECK_ABORT(ptrType != nullptr);
        nodeLayoutOfPointer =
            retainTypeLayout(getNodeLayoutOfPointer(reflection->getTypeLayout(ptrType)));
    }

    // The session and the module are released at the end of the scope above, and the layouts of
    // the program and of the requested types with them.
    SLANG_CHECK(nodeLayoutOfParameter->debugGetReferenceCount() == 1);
    SLANG_CHECK(nodeLayoutOfStruct->debugGetReferenceCount() == 1);
    SLANG_CHECK(nodeLayoutOfPointer->debugGetReferenceCount() == 1);
}
