// Exercise lazy autodiff registration in isolated sessions. Check the boundary
// between validation and translation, then link source and serialized libraries
// to verify that derivative dependencies survive a round trip.
#include "slang/ast/slang-ast-builder.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/slang-global-session.h"
#include "slang/slang-module.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

namespace
{
// Each test owns its session so that other tests cannot prime the builtin cache.
struct AutodiffTest
{
    ComPtr<slang::IGlobalSession> global;

    AutodiffTest()
    {
        SLANG_CHECK_ABORT(
            SLANG_SUCCEEDED(slang_createGlobalSession(SLANG_API_VERSION, global.writeRef())));
    }

    Module* get(slang::BuiltinModuleName name = slang::BuiltinModuleName::Autodiff)
    {
        return static_cast<Session*>(global.get())->getBuiltinModule(name);
    }

    ComPtr<slang::ISession> createSession()
    {
        slang::TargetDesc target = {};
        target.format = SLANG_SPIRV;
        slang::SessionDesc desc = {};
        desc.targetCount = 1;
        desc.targets = &target;
        ComPtr<slang::ISession> session;
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(global->createSession(desc, session.writeRef())));
        return session;
    }
};

// Load a named source string and return the session-owned module. Abort on failure.
slang::IModule* load(slang::ISession* session, const char* name, const char* source)
{
    ComPtr<slang::IBlob> diagnostics;
    auto module = session->loadModuleFromSourceString(name, name, source, diagnostics.writeRef());
    SLANG_CHECK_ABORT(module);
    return module;
}

// Link the module's computeMain entry point and return its SPIR-V, aborting
// if entry point lookup, composition, linking or code generation fails.
ComPtr<slang::IBlob> generateCode(slang::ISession* session, slang::IModule* module)
{
    ComPtr<slang::IEntryPoint> entry;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(module->findEntryPointByName("computeMain", entry.writeRef())));
    ComPtr<slang::IBlob> diagnostics;
    slang::IComponentType* parts[] = {module, entry.get()};
    ComPtr<slang::IComponentType> composite;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(session->createCompositeComponentType(
        parts,
        2,
        composite.writeRef(),
        diagnostics.writeRef())));
    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(composite->link(linked.writeRef(), diagnostics.writeRef())));
    ComPtr<slang::IBlob> code;
    SLANG_CHECK_ABORT(
        SLANG_SUCCEEDED(linked->getEntryPointCode(0, 0, code.writeRef(), diagnostics.writeRef())));
    SLANG_CHECK(code && code->getBufferSize());
    return code;
}

const char* kDerivative = R"(
    RWStructuredBuffer<float> data;
    [shader("compute")] [numthreads(1,1,1)]
    void computeMain(uint3 tid : SV_DispatchThreadID)
    {
        let x = data[tid.x];
        let a = fwd_diff(radians)(diffPair(x, 1.0));
        var b = diffPair(x, 0.0);
        bwd_diff(sin)(b, 1.0);
        data[tid.x] = a.d + b.d;
    }
)";

// Require ordinary core APIs to compile and reject unqualified use of a
// private derivative helper, even after another session has loaded it.
void checkPlainLookup(slang::ISession* session)
{
    load(session, "plain", R"(
        DifferentialPair<float3> probe(DifferentialPair<float2> a, DifferentialPair<float2x3> b)
        {
            return mul(a,b);
        }
        float ordinary(float x) { return detach(diffPair(x, 1.0).p); }
        T.Differential product<T : __BuiltinFloatingPointType>(T x, T.Differential d)
        {
            return __mul_p_d(x, d);
        }
        struct Views { TensorView<float> primal; DiffTensorView<float> gradient; }
        void constrained<T : IDifferentiable>(T x) {}
    )");

    ComPtr<slang::IBlob> diagnostics;
    auto invalid = session->loadModuleFromSourceString(
        "privateHelper",
        "privateHelper",
        "DifferentialPair<float> test(DifferentialPair<float2> x) { return __d_dot(x,x); }",
        diagnostics.writeRef());
    SLANG_CHECK(!invalid && diagnostics);
}

} // namespace

SLANG_UNIT_TEST(lazyAutodiffModuleLoading, NoRenderApi)
{
    AutodiffTest test;
    auto first = test.createSession();
    checkPlainLookup(first);
    SLANG_CHECK(!test.get());
    auto derivative = load(first, "derivative", kDerivative);
    auto supplement = test.get();
    SLANG_CHECK_ABORT(supplement);
    SLANG_CHECK(supplement->isBuiltinDependency());
    SLANG_CHECK(!static_cast<Session*>(test.global.get())->coreModules.contains(supplement));

    // The supplement is loaded but has not participated in layout or linking.
    // A different program still has to resolve core intrinsics in this state.
    auto second = test.createSession();
    checkPlainLookup(second);
    auto plain = load(second, "aligned", R"(
        RWByteAddressBuffer buffer;
        struct Block { float4 val[2]; }
        [shader("compute")] [numthreads(1,1,1)]
        void computeMain() { buffer.Store(0, buffer.LoadAligned<Block>(0)); }
    )");
    generateCode(second, plain);
    generateCode(first, derivative);
    generateCode(second, load(second, "again", kDerivative));
    SLANG_CHECK(test.get() == supplement);
    if (slang_getEmbeddedAutodiffModule())
    {
        SLANG_CHECK(supplement->getDeferredBuiltinIR());
        SLANG_CHECK(test.get(slang::BuiltinModuleName::Core)->getDeferredBuiltinIR());
    }
}

SLANG_UNIT_TEST(lazyAutodiffTriggers, NoRenderApi)
{
    // Merely declaring a differentiable API needs no derivative implementations.
    {
        AutodiffTest test;
        auto session = test.createSession();
        load(session, "headers", R"(
            [ForwardDifferentiable] float identity(float x) { return x; }
            interface IThing
            {
                [Differentiable] float load(int index);
                [MaybeDifferentiable] float f(float x);
            }
        )");
        SLANG_CHECK(!test.get());
    }

    // Each trigger must work in isolation.
    const char* cases[] = {
        "[Differentiable] float f(float x) { return sin(x); }",
        "float f(float x) { return fwd_diff(sin)(diffPair(x, 1.0)).d; }",
        "float f(float x) { return x; } [PrimalSubstituteOf(f)] float g(float x) { return x; }",
    };
    for (auto source : cases)
    {
        AutodiffTest test;
        auto session = test.createSession();
        SLANG_CHECK(!test.get());
        load(session, "trigger", source);
        SLANG_CHECK(test.get());
    }
}

SLANG_UNIT_TEST(lazyAutodiffImportedBody, NoRenderApi)
{
    // Checking a differentiable body needs the registrations for sin. A later
    // consumer can request a derivative even after the primal has been linked.
    const char* primal = R"(
        [Differentiable] public float wave(float x) { return sin(x); }
    )";
    const char* plain = R"(
        import waves;
        RWStructuredBuffer<float> data;
        [shader("compute")] [numthreads(1,1,1)]
        void computeMain() { data[0] = wave(data[0]); }
    )";
    const char* derivative = R"(
        import waves;
        RWStructuredBuffer<float> data;
        [shader("compute")] [numthreads(1,1,1)]
        void computeMain()
        {
            var x = diffPair(data[0], 0.0);
            bwd_diff(wave)(x, 1.0);
            data[0] = x.d + fwd_diff(wave)(diffPair(data[0], 1.0)).d;
        }
    )";

    AutodiffTest test;
    auto session = test.createSession();
    auto library = static_cast<Module*>(load(session, "waves", primal));
    auto supplement = test.get();
    SLANG_CHECK_ABORT(supplement);
    SLANG_CHECK(supplement->getAutodiffUse() == Module::AutodiffUse::None);
    SLANG_CHECK(library->getAutodiffUse() == Module::AutodiffUse::Validation);
    generateCode(session, load(session, "plain", plain));
    auto archive = supplement->getDeferredBuiltinIR();
    if (slang_getEmbeddedAutodiffModule())
    {
        SLANG_CHECK_ABORT(archive);
        SLANG_CHECK(archive->isUnloaded());
    }

    auto member = load(session, "member", R"(
        import waves;
        RWStructuredBuffer<float> data;
        [shader("compute")] [numthreads(1,1,1)]
        void computeMain() { data[0] = wave.fwd_diff(diffPair(data[0], 1.0)).d; }
    )");
    generateCode(session, member);
    SLANG_CHECK(static_cast<Module*>(member)->getAutodiffUse() == Module::AutodiffUse::Translation);
    SLANG_CHECK(library->getAutodiffUse() == Module::AutodiffUse::Validation);
    if (archive)
        SLANG_CHECK(!archive->isUnloaded());
    generateCode(session, load(session, "diff", derivative));
    generateCode(session, load(session, "again", plain));

    ComPtr<slang::IBlob> blob;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(library->serialize(blob.writeRef())));
    AutodiffTest other;
    auto reloaded = other.createSession();
    ComPtr<slang::IBlob> diagnostics;
    auto restored = static_cast<Module*>(
        reloaded->loadModuleFromIRBlob("waves", "waves", blob, diagnostics.writeRef()));
    SLANG_CHECK_ABORT(restored);
    // Binary dependencies conservatively retain implementations for lowered calls.
    SLANG_CHECK(restored->getAutodiffUse() == Module::AutodiffUse::Translation);
    generateCode(reloaded, load(reloaded, "diff", derivative));
}

SLANG_UNIT_TEST(lazyAutodiffModuleDependencySurvivesSerialization, NoRenderApi)
{
    ComPtr<slang::IBlob> blob;
    {
        AutodiffTest source;
        auto session = source.createSession();
        auto module = load(session, "saved", kDerivative);
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(module->serialize(blob.writeRef())));
    }
    AutodiffTest target;
    auto session = target.createSession();
    SLANG_CHECK(!target.get());
    ComPtr<slang::IBlob> diagnostics;
    auto module = session->loadModuleFromIRBlob("saved", "saved", blob, diagnostics.writeRef());
    SLANG_CHECK_ABORT(module && target.get());
    auto restored = static_cast<Module*>(module);
    SLANG_CHECK(restored->getAutodiffUse() == Module::AutodiffUse::Translation);
    // Older readers resolve every AST import as a source dependency. This shader
    // has no user imports and must remain loadable without a separate supplement file.
    for (auto decl : restored->getModuleDecl()->getDirectMemberDecls())
        SLANG_CHECK(!as<ImportDecl>(decl));
    generateCode(session, module);
    if (slang_getEmbeddedAutodiffModule())
        SLANG_CHECK(target.get()->getDeferredBuiltinIR());
}

SLANG_UNIT_TEST(lazyAutodiffLegacyLibrary, NoRenderApi)
{
    const char* consumer = R"(
        import waves;
        RWStructuredBuffer<float> data;
        [shader("compute")] [numthreads(1,1,1)]
        void computeMain() { data[0] = wave(data[0]); }
    )";
    ComPtr<slang::IBlob> legacy;
    ComPtr<slang::IBlob> expected;
    {
        AutodiffTest source;
        auto session = source.createSession();
        auto library = static_cast<Module*>(load(session, "waves", R"(
            public float wave(float x) { return fwd_diff(sin)(diffPair(x, 1.0)).d; }
        )"));
        expected = generateCode(session, load(session, "caller", consumer));

        // Recreate the old binary contract without checking in a compiler-specific blob.
        // Its public API had no import of the supplement, but its IR called core.__d_sin.
        auto ir = library->getIRModule();
        bool importsCoreDerivative = false;
        for (auto global : ir->getGlobalInsts())
            if (auto linkage = global->findDecoration<IRImportDecoration>())
                importsCoreDerivative |= linkage->getMangledName().startsWith("_S4core7__d_sin");
        SLANG_CHECK_ABORT(importsCoreDerivative);

        auto oldSession = source.createSession();
        auto oldLibrary = static_cast<Module*>(
            load(oldSession, "waves", "public float wave(float x) { return x; }"));
        oldLibrary->setIRModule(ir);
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(oldLibrary->serialize(legacy.writeRef())));
    }

    AutodiffTest target;
    auto session = target.createSession();
    ComPtr<slang::IBlob> diagnostics;
    auto library = session->loadModuleFromIRBlob("waves", "waves", legacy, diagnostics.writeRef());
    SLANG_CHECK_ABORT(library && target.get());
    auto checkConsumer = [&](const char* name, const char* source)
    {
        auto actual = generateCode(session, load(session, name, source));
        SLANG_CHECK_ABORT(
            actual && expected && actual->getBufferSize() == expected->getBufferSize());
        SLANG_CHECK(
            memcmp(
                actual->getBufferPointer(),
                expected->getBufferPointer(),
                actual->getBufferSize()) == 0);
    };
    checkConsumer("caller", consumer);
    // This extra function needs registrations for validation only. The imported body
    // still needs the implementation even though the caller never differentiates it.
    checkConsumer("validation", R"(
        import waves;
        [Differentiable] float check(float x) { return sin(x); }
        RWStructuredBuffer<float> data;
        [shader("compute")] [numthreads(1,1,1)]
        void computeMain() { data[0] = wave(data[0]); }
    )");
}

SLANG_UNIT_TEST(lazyAutodiffPlainBinary, NoRenderApi)
{
    ComPtr<slang::IBlob> blob;
    {
        AutodiffTest source;
        auto session = source.createSession();
        auto module = load(session, "plain", R"(
            RWStructuredBuffer<float> data;
            [shader("compute")] [numthreads(1,1,1)]
            void computeMain() { data[0] = sin(data[0]); }
        )");
        SLANG_CHECK_ABORT(SLANG_SUCCEEDED(module->serialize(blob.writeRef())));
    }
    AutodiffTest target;
    auto session = target.createSession();
    ComPtr<slang::IBlob> diagnostics;
    auto module = session->loadModuleFromIRBlob("plain", "plain", blob, diagnostics.writeRef());
    SLANG_CHECK_ABORT(module);
    generateCode(session, module);
    SLANG_CHECK(!target.get());
    if (slang_getEmbeddedCoreModule())
        SLANG_CHECK(target.get(slang::BuiltinModuleName::Core)->getDeferredBuiltinIR());
}

SLANG_UNIT_TEST(lazyAutodiffBuiltinRequiresCore, NoRenderApi)
{
    ComPtr<slang::IGlobalSession> global;
    SLANG_CHECK_ABORT(SLANG_SUCCEEDED(
        slang_createGlobalSessionWithoutCoreModule(SLANG_API_VERSION, global.writeRef())));
    auto name = slang::BuiltinModuleName::Autodiff;
    if (auto blob = slang_getEmbeddedAutodiffModule())
        SLANG_CHECK(
            global->loadBuiltinModule(name, blob->getBufferPointer(), blob->getBufferSize()) ==
            SLANG_E_INVALID_ARG);
    SLANG_CHECK(global->compileBuiltinModule(name, 0) == SLANG_E_INVALID_ARG);
}
