// unit-test-reflection-thread-ast-builder.cpp

#include "core/slang-string.h"
#include "slang-com-ptr.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

#include <exception>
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

// Appends a description of `type` to `out`: its kind, name, scalar type, shape and resource
// properties, or "null" for a null type. While `depth` is positive it also describes the element
// type and the fields, each at `depth - 1`.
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

// Appends a description of a non-null `typeLayout` to `out`: its type, two levels deep, and its
// binding ranges, descriptor sets and sub-object ranges.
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

// Describes the parameters and global parameters of a non-null `layout`, and the results of
// looking types and fields up by name. The test compares these descriptions across threads, so
// they should exercise every reflection query that inspects a type.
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
// the calling thread. `fn` is skipped if `prepare` or `afterPrepare` throws. An exception from any
// of them is rethrown on the calling thread once the new thread has finished, so a failed check
// aborts the test instead of terminating the process.
template<typename Prepare, typename AfterPrepare, typename Fn>
static void runOnThread(Prepare&& prepare, AfterPrepare&& afterPrepare, Fn&& fn)
{
    std::promise<void> prepared;
    std::promise<bool> released;
    std::exception_ptr workerFailure;
    std::thread worker(
        [&]()
        {
            try
            {
                prepare();
            }
            catch (...)
            {
                workerFailure = std::current_exception();
            }
            prepared.set_value();
            if (workerFailure || !released.get_future().get())
                return;
            try
            {
                fn();
            }
            catch (...)
            {
                workerFailure = std::current_exception();
            }
        });
    prepared.get_future().wait();
    std::exception_ptr callerFailure;
    if (!workerFailure)
    {
        try
        {
            afterPrepare();
        }
        catch (...)
        {
            callerFailure = std::current_exception();
        }
        released.set_value(!callerFailure);
    }
    worker.join();
    if (callerFailure)
        std::rethrow_exception(callerFailure);
    if (workerFailure)
        std::rethrow_exception(workerFailure);
}

// Links a new program from the `computeMain` entry point of `module`. A program caches the types
// it has looked up by name, so each scenario reflects its own program to take the uncached lookup
// path on its thread.
static ComPtr<slang::IComponentType> linkProgram(slang::ISession* session, slang::IModule* module)
{
    ComPtr<slang::IEntryPoint> entryPoint;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entryPoint.writeRef())));
    slang::IComponentType* components[] = {module, entryPoint};
    ComPtr<slang::IComponentType> program;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        session->createCompositeComponentType(components, 2, program.writeRef(), nullptr)));
    ComPtr<slang::IComponentType> linkedProgram;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(program->link(linkedProgram.writeRef(), nullptr)));
    SLANG_CHECK_ABORT(linkedProgram->getLayout() != nullptr);
    return linkedProgram;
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

    const String expected = describeProgram(linkProgram(session, module)->getLayout());

    auto nothing = []() {};

    // A thread that never created a global session has no current AST builder.
    auto program = linkProgram(session, module);
    String onFreshThread;
    runOnThread(nothing, nothing, [&]() { onFreshThread = describeProgram(program->getLayout()); });
    SLANG_CHECK(onFreshThread == expected);

    // Creating a global session makes its builder current on the creating thread.
    program = linkProgram(session, module);
    ComPtr<slang::IGlobalSession> otherGlobalSession;
    String withOtherSession;
    runOnThread(
        [&]()
        {
            SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef())));
        },
        nothing,
        [&]() { withOtherSession = describeProgram(program->getLayout()); });
    otherGlobalSession = nullptr;
    SLANG_CHECK(withOtherSession == expected);

    // Destroying that global session on another thread leaves the creating thread's current
    // builder pointing at a builder that no longer exists.
    program = linkProgram(session, module);
    String afterOtherSessionDestroyed;
    runOnThread(
        [&]()
        {
            SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
                slang_createGlobalSession(SLANG_API_VERSION, otherGlobalSession.writeRef())));
        },
        [&]() { otherGlobalSession = nullptr; },
        [&]() { afterOtherSessionDestroyed = describeProgram(program->getLayout()); });
    SLANG_CHECK(afterOtherSessionDestroyed == expected);
}
