// unit-test-reflection-thread-ast-builder.cpp

#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <future>
#include <thread>

using namespace Slang;

// Reflection queries inspect AST types, which reads the thread's current AST builder. A thread
// can reach reflection with no current builder (it never created a global session), with the
// builder of another live global session, or with the builder of a global session that was
// destroyed on another thread. Each reflection entry point must establish the builder of the
// object it inspects, so the same queries must give the same answers on any thread.

static const char* kReflectionThreadSource = R"(
    interface IShape
    {
        float area();
    }

    struct Square : IShape
    {
        float side;
        float area() { return side * side; }
    }

    struct Box<T>
    {
        T value;
        int count;
    }

    struct Material
    {
        float4x3 transform;
        float3 tint;
        float weights[4];
        Texture2D<float4> albedo;
        SamplerState sampler;
    }

    ParameterBlock<Material> gMaterial;
    ConstantBuffer<Box<float>> gBox;
    RWStructuredBuffer<uint2> gOutput;
    Texture2DArray<float> gLayers;

    [shader("compute")]
    [numthreads(4, 1, 1)]
    void computeMain(uint3 id : SV_DispatchThreadID)
    {
        gOutput[id.x] = uint2(gLayers.Load(int4(id, 0)), gBox.count);
    }
    )";

static void describeType(StringBuilder& out, slang::TypeReflection* type, int depth)
{
    if (!type)
    {
        out << "null";
        return;
    }
    out << "{kind " << int(type->getKind());
    if (auto name = type->getName())
        out << " name " << name;
    out << " scalar " << int(type->getScalarType());
    out << " rows " << type->getRowCount() << " columns " << type->getColumnCount();
    out << " elements " << Int(type->getElementCount());
    out << " shape " << int(type->getResourceShape());
    out << " access " << int(type->getResourceAccess());
    if (auto resultType = type->getResourceResultType())
        out << " result " << int(resultType->getKind());
    if (depth > 0)
    {
        if (auto elementType = type->getElementType())
        {
            out << " element ";
            describeType(out, elementType, depth - 1);
        }
        const unsigned int fieldCount = type->getFieldCount();
        for (unsigned int i = 0; i < fieldCount; ++i)
        {
            auto field = type->getFieldByIndex(i);
            out << " field " << field->getName() << " ";
            describeType(out, field->getType(), depth - 1);
        }
    }
    out << "}";
}

static void describeTypeLayout(StringBuilder& out, slang::TypeLayoutReflection* typeLayout)
{
    describeType(out, typeLayout->getType(), 2);
    const SlangInt bindingRangeCount = typeLayout->getBindingRangeCount();
    out << " bindingRanges " << bindingRangeCount;
    for (SlangInt i = 0; i < bindingRangeCount; ++i)
    {
        out << " [" << int(typeLayout->getBindingRangeType(i)) << " "
            << typeLayout->getBindingRangeBindingCount(i) << " "
            << typeLayout->isBindingRangeSpecializable(i) << "]";
    }
    out << " descriptorSets " << typeLayout->getDescriptorSetCount();
    out << " subObjectRanges " << typeLayout->getSubObjectRangeCount();
}

static String describeProgram(slang::ProgramLayout* layout)
{
    StringBuilder out;
    const unsigned int parameterCount = layout->getParameterCount();
    for (unsigned int i = 0; i < parameterCount; ++i)
    {
        auto parameter = layout->getParameterByIndex(i);
        out << parameter->getName() << ": index " << parameter->getBindingIndex() << " space "
            << parameter->getBindingSpace() << " ";
        describeTypeLayout(out, parameter->getTypeLayout());
        out << "\n";
    }

    out << "globals: ";
    describeTypeLayout(out, layout->getGlobalParamsTypeLayout());
    out << "\n";

    auto boxType = layout->findTypeByName("Box<float>");
    out << "Box<float>: ";
    describeType(out, boxType, 2);
    out << " generic " << (boxType && boxType->getGenericContainer() ? 1 : 0) << " count ";
    auto countField = boxType ? layout->findVarByNameInType(boxType, "count") : nullptr;
    describeType(out, countField ? countField->getType() : nullptr, 0);
    out << "\n";

    auto shapeType = layout->findTypeByName("IShape");
    auto squareType = layout->findTypeByName("Square");
    out << "Square is IShape: " << (layout->isSubType(squareType, shapeType) ? 1 : 0) << "\n";
    return out.produceString();
}

// Runs `fn` on a new thread, after `prepare` has run on that thread and `afterPrepare` has run on
// the calling thread.
template<typename Prepare, typename AfterPrepare, typename Fn>
static void runOnThread(Prepare&& prepare, AfterPrepare&& afterPrepare, Fn&& fn)
{
    std::promise<void> prepared;
    std::promise<void> released;
    std::thread worker(
        [&]()
        {
            prepare();
            prepared.set_value();
            released.get_future().wait();
            fn();
        });
    prepared.get_future().wait();
    afterPrepare();
    released.set_value();
    worker.join();
}

SLANG_UNIT_TEST(reflectionOnThreadWithoutOwnASTBuilder, NoRenderApi)
{
    slang::IGlobalSession* globalSession = unitTestContext->slangGlobalSession;
    SLANG_CHECK_ABORT(globalSession != nullptr);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(globalSession->createSession(sessionDesc, session.writeRef())));

    ComPtr<slang::IBlob> diagnostics;
    auto module = session->loadModuleFromSourceString(
        "reflectionThreadASTBuilder",
        "reflectionThreadASTBuilder.slang",
        kReflectionThreadSource,
        diagnostics.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IEntryPoint> entryPoint;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entryPoint.writeRef())));
    slang::IComponentType* components[] = {module, entryPoint};
    ComPtr<slang::IComponentType> program;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        session->createCompositeComponentType(components, 2, program.writeRef(), nullptr)));
    ComPtr<slang::IComponentType> linkedProgram;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(program->link(linkedProgram.writeRef(), nullptr)));
    auto layout = linkedProgram->getLayout();
    SLANG_CHECK_ABORT(layout != nullptr);

    const String expected = describeProgram(layout);

    auto nothing = []() {};

    // A thread that never created a global session has no current AST builder.
    String onFreshThread;
    runOnThread(nothing, nothing, [&]() { onFreshThread = describeProgram(layout); });
    SLANG_CHECK(onFreshThread == expected);

    // Creating a global session makes its builder current on the creating thread.
    ComPtr<slang::IGlobalSession> otherGlobalSession;
    String withOtherSession;
    runOnThread(
        [&]()
        {
            SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef())));
        },
        nothing,
        [&]() { withOtherSession = describeProgram(layout); });
    otherGlobalSession = nullptr;
    SLANG_CHECK(withOtherSession == expected);

    // Destroying that global session on another thread leaves the creating thread's current
    // builder pointing at a builder that no longer exists.
    String afterOtherSessionDestroyed;
    runOnThread(
        [&]()
        {
            SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef())));
        },
        [&]() { otherGlobalSession = nullptr; },
        [&]() { afterOtherSessionDestroyed = describeProgram(layout); });
    SLANG_CHECK(afterOtherSessionDestroyed == expected);
}
