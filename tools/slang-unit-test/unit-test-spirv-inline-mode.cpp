// unit-test-spirv-inline-mode.cpp

#include "core/slang-string.h"
#include "slang-com-helper.h"
#include "slang-com-ptr.h"
#include "slang-glslang/slang-glslang.h"
#include "slang.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

// `CompilerOptionName::SPIRVInlineMode` (`-spirv-inline`) reaches the SPIR-V optimizer in
// `slang-glslang` as `glslang_CompileRequest_1_4::spirvInlineMode` (issue #14752). These tests
// install a fake `slang-glslang` with `setSharedLibraryLoader`, so they can see the request the
// optimizer receives:
//
// - A library with `glslang_compile_1_4` receives the mode that the API option set.
// - A library that predates `_1_4` can only run the exhaustive inliner. A compile that asks for
//   another mode fails with a diagnostic instead of silently inlining everything, and a compile
//   that keeps the default still works through `glslang_compile_1_3`.
// - At `-O0` no inlining pass runs, so the mode has no effect: the optimizer receives the default,
//   and an older library doesn't reject the compile.

namespace
{

bool gFakeOptimizerWasCalled = false;
unsigned gFakeInlineMode = ~0u;

// Copy the input SPIR-V to the output unchanged, which is a valid answer to the optimize request.
// Returns 0 on success, or 1 when the request or its output callback is missing. Updates no
// globals.
int writeInputAsOutput(glslang_CompileRequest_1_3* request)
{
    if (!request || !request->outputFunc)
    {
        return 1;
    }
    const char* begin = (const char*)request->inputBegin;
    const char* end = (const char*)request->inputEnd;
    request->outputFunc(begin, size_t(end - begin), request->outputUserData);
    return 0;
}

// Stands in for `glslang_compile_1_3`. Sets `gFakeOptimizerWasCalled` and leaves
// `gFakeInlineMode` unchanged, because a `_1_3` request has no inline mode. Returns 0 on success
// and nonzero on failure, as `writeInputAsOutput` does.
int fakeCompile_1_3(glslang_CompileRequest_1_3* request)
{
    gFakeOptimizerWasCalled = true;
    return writeInputAsOutput(request);
}

// Stands in for `glslang_compile_1_4`. Sets `gFakeOptimizerWasCalled`, and records the request's
// `spirvInlineMode` in `gFakeInlineMode` only when `sizeInBytes` covers the `_1_4` struct. A
// smaller request leaves `gFakeInlineMode` unchanged but is not rejected: the result is still
// that of `writeInputAsOutput`, 0 on success and nonzero on failure.
int fakeCompile_1_4(glslang_CompileRequest_1_4* request)
{
    gFakeOptimizerWasCalled = true;
    if (request && request->sizeInBytes >= sizeof(glslang_CompileRequest_1_4))
    {
        gFakeInlineMode = request->spirvInlineMode;
    }
    return writeInputAsOutput(request);
}

// A fake `slang-glslang` shared library. It always exports `glslang_compile_1_3`, and exports
// `glslang_compile_1_4` only when `hasCompile_1_4` is true, so a test can model either a current
// library or one that predates the `_1_4` ABI. Every other symbol is missing.
class FakeGlslangLibrary : public RefObject, public ISlangSharedLibrary
{
public:
    SLANG_REF_OBJECT_IUNKNOWN_ALL

    explicit FakeGlslangLibrary(bool hasCompile_1_4)
        : m_hasCompile_1_4(hasCompile_1_4)
    {
    }

    virtual SLANG_NO_THROW void* SLANG_MCALL castAs(const SlangUUID& guid) SLANG_OVERRIDE
    {
        return getInterface(guid);
    }

    virtual SLANG_NO_THROW void* SLANG_MCALL findSymbolAddressByName(char const* name)
        SLANG_OVERRIDE
    {
        UnownedStringSlice symbol(name);
        if (symbol == "glslang_compile_1_3")
        {
            return (void*)fakeCompile_1_3;
        }
        if (m_hasCompile_1_4 && symbol == "glslang_compile_1_4")
        {
            return (void*)fakeCompile_1_4;
        }
        return nullptr;
    }

protected:
    void* getInterface(const Guid& guid)
    {
        return (guid == ISlangUnknown::getTypeGuid() || guid == ICastable::getTypeGuid() ||
                guid == ISlangSharedLibrary::getTypeGuid())
                   ? static_cast<ISlangSharedLibrary*>(this)
                   : nullptr;
    }

    bool m_hasCompile_1_4;
};

// A shared-library loader that answers a request for `slang-glslang` with a `FakeGlslangLibrary`
// with the given `_1_4` availability, and reports every other library as not found.
class FakeLoader : public RefObject, public ISlangSharedLibraryLoader
{
public:
    SLANG_REF_OBJECT_IUNKNOWN_ALL

    explicit FakeLoader(bool hasCompile_1_4)
        : m_hasCompile_1_4(hasCompile_1_4)
    {
    }

    virtual SLANG_NO_THROW SlangResult SLANG_MCALL
    loadSharedLibrary(const char* path, ISlangSharedLibrary** outLibrary) SLANG_OVERRIDE
    {
        // Serve only `slang-glslang`; on unix the locator probes other libraries first.
        if (UnownedStringSlice(path).indexOf(UnownedStringSlice("slang-glslang")) < 0)
        {
            return SLANG_E_NOT_FOUND;
        }
        ComPtr<ISlangSharedLibrary> library(new FakeGlslangLibrary(m_hasCompile_1_4));
        *outLibrary = library.detach();
        return SLANG_OK;
    }

protected:
    ISlangUnknown* getInterface(const Guid& guid)
    {
        return (guid == ISlangUnknown::getTypeGuid() ||
                guid == ISlangSharedLibraryLoader::getTypeGuid())
                   ? static_cast<ISlangSharedLibraryLoader*>(this)
                   : nullptr;
    }

    bool m_hasCompile_1_4;
};

const char kShaderSource[] = R"SLANG(
    RWStructuredBuffer<float> gOutput;

    float helper(float x)
    {
        return x * 2.0 + 1.0;
    }

    [shader("compute")]
    [numthreads(1, 1, 1)]
    void computeMain(uint3 tid : SV_DispatchThreadID)
    {
        gOutput[tid.x] = helper(float(tid.x)) + helper(float(tid.y));
    }
)SLANG";

void addIntOption(
    List<slang::CompilerOptionEntry>& ioEntries,
    slang::CompilerOptionName name,
    int value)
{
    slang::CompilerOptionEntry entry = {};
    entry.name = name;
    entry.value.kind = slang::CompilerOptionValueKind::Int;
    entry.value.intValue0 = value;
    ioEntries.add(entry);
}

// The result of one `compileToSpirv` call: the compile's `SlangResult` and the diagnostics text it
// produced (empty when there were none).
struct CompileOutcome
{
    SlangResult result = SLANG_FAIL;
    String diagnostics;
};

// Compile the shader to SPIR-V at `optimizationLevel` (`-O1` by default) against the fake library.
// `inlineMode` < 0 leaves the option unset. At `-O0` the optimizer only runs for `-Xspirv-opt`
// passes, so the compile also passes one.
CompileOutcome compileToSpirv(
    bool hasCompile_1_4,
    int inlineMode,
    SlangOptimizationLevel optimizationLevel = SLANG_OPTIMIZATION_LEVEL_DEFAULT)
{
    gFakeOptimizerWasCalled = false;
    gFakeInlineMode = ~0u;

    ComPtr<slang::IGlobalSession> globalSession;
    SLANG_CHECK_ABORT(
        slang_createGlobalSession(SLANG_API_VERSION, globalSession.writeRef()) == SLANG_OK);
    ComPtr<ISlangSharedLibraryLoader> loader(new FakeLoader(hasCompile_1_4));
    globalSession->setSharedLibraryLoader(loader);

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_SPIRV;
    targetDesc.profile = globalSession->findProfile("spirv_1_5");

    List<slang::CompilerOptionEntry> options;
    addIntOption(options, slang::CompilerOptionName::Optimization, optimizationLevel);
    if (optimizationLevel == SLANG_OPTIMIZATION_LEVEL_NONE)
    {
        // `-Xspirv-opt --eliminate-dead-code-aggressive`
        slang::CompilerOptionEntry entry = {};
        entry.name = slang::CompilerOptionName::DownstreamArgs;
        entry.value.kind = slang::CompilerOptionValueKind::String;
        entry.value.stringValue0 = "spirv-opt";
        entry.value.stringValue1 = "--eliminate-dead-code-aggressive";
        options.add(entry);
    }
    // Keeps CI's `SLANG_RUN_SPIRV_VALIDATION=1` from asking the fake for a validator.
    addIntOption(options, slang::CompilerOptionName::SkipSPIRVValidation, 1);
    if (inlineMode >= 0)
    {
        addIntOption(options, slang::CompilerOptionName::SPIRVInlineMode, inlineMode);
    }

    slang::SessionDesc sessionDesc = {};
    sessionDesc.targetCount = 1;
    sessionDesc.targets = &targetDesc;
    sessionDesc.compilerOptionEntries = options.getBuffer();
    sessionDesc.compilerOptionEntryCount = uint32_t(options.getCount());

    ComPtr<slang::ISession> session;
    SLANG_CHECK_ABORT(globalSession->createSession(sessionDesc, session.writeRef()) == SLANG_OK);

    ComPtr<slang::IBlob> diagnostics;
    auto module =
        session->loadModuleFromSourceString("m", "m.slang", kShaderSource, diagnostics.writeRef());
    SLANG_CHECK_ABORT(module != nullptr);

    ComPtr<slang::IEntryPoint> entryPoint;
    module->findEntryPointByName("computeMain", entryPoint.writeRef());
    SLANG_CHECK_ABORT(entryPoint != nullptr);

    slang::IComponentType* components[] = {module, entryPoint.get()};
    ComPtr<slang::IComponentType> composed;
    SLANG_CHECK_ABORT(
        session->createCompositeComponentType(
            components,
            2,
            composed.writeRef(),
            diagnostics.writeRef()) == SLANG_OK);
    ComPtr<slang::IComponentType> linked;
    SLANG_CHECK_ABORT(composed->link(linked.writeRef(), diagnostics.writeRef()) == SLANG_OK);

    CompileOutcome outcome;
    ComPtr<slang::IBlob> code;
    diagnostics.setNull();
    outcome.result = linked->getEntryPointCode(0, 0, code.writeRef(), diagnostics.writeRef());
    if (diagnostics && diagnostics->getBufferSize())
    {
        outcome.diagnostics = String(
            (const char*)diagnostics->getBufferPointer(),
            (const char*)diagnostics->getBufferPointer() + diagnostics->getBufferSize());
    }
    return outcome;
}

bool diagnosticsContain(const CompileOutcome& outcome, const char* text)
{
    return outcome.diagnostics.getUnownedSlice().indexOf(UnownedStringSlice(text)) >= 0;
}

} // namespace

// Each mode set through the API reaches the optimizer unchanged; an unset option is `Exhaustive`.
SLANG_UNIT_TEST(spirvInlineModeReachesOptimizer, NoRenderApi)
{
    const struct
    {
        int option;
        slang::SPIRVInlineMode expected;
    } cases[] = {
        {-1, slang::SPIRVInlineMode::Exhaustive},
        {int(slang::SPIRVInlineMode::Exhaustive), slang::SPIRVInlineMode::Exhaustive},
        {int(slang::SPIRVInlineMode::Opaque), slang::SPIRVInlineMode::Opaque},
        {int(slang::SPIRVInlineMode::None), slang::SPIRVInlineMode::None},
    };
    for (const auto& c : cases)
    {
        const CompileOutcome outcome = compileToSpirv(true, c.option);
        SLANG_CHECK(SLANG_SUCCEEDED(outcome.result));
        SLANG_CHECK(gFakeOptimizerWasCalled);
        SLANG_CHECK(gFakeInlineMode == unsigned(c.expected));
    }
}

// A library without `glslang_compile_1_4` can't honour a non-default mode, so the compile reports
// it instead of inlining everything.
SLANG_UNIT_TEST(spirvInlineModeNeedsCompile_1_4, NoRenderApi)
{
    const CompileOutcome outcome = compileToSpirv(false, int(slang::SPIRVInlineMode::None));
    SLANG_CHECK(SLANG_FAILED(outcome.result));
    SLANG_CHECK(!gFakeOptimizerWasCalled);
    SLANG_CHECK(diagnosticsContain(outcome, "-spirv-inline requires a newer slang-glslang"));
}

// The default mode still compiles through an older library's `glslang_compile_1_3`.
SLANG_UNIT_TEST(spirvInlineModeDefaultWorksWithCompile_1_3, NoRenderApi)
{
    const CompileOutcome outcome = compileToSpirv(false, -1);
    SLANG_CHECK(SLANG_SUCCEEDED(outcome.result));
    SLANG_CHECK(gFakeOptimizerWasCalled);
}

// `-O0` runs no inlining pass, so a non-default mode has no effect there. It reaches the optimizer
// as the default, and a library without `glslang_compile_1_4` still compiles.
SLANG_UNIT_TEST(spirvInlineModeHasNoEffectAtO0, NoRenderApi)
{
    for (bool hasCompile_1_4 : {true, false})
    {
        const CompileOutcome outcome = compileToSpirv(
            hasCompile_1_4,
            int(slang::SPIRVInlineMode::None),
            SLANG_OPTIMIZATION_LEVEL_NONE);
        SLANG_CHECK(SLANG_SUCCEEDED(outcome.result));
        SLANG_CHECK(gFakeOptimizerWasCalled);
        SLANG_CHECK(!diagnosticsContain(outcome, "-spirv-inline requires a newer slang-glslang"));
        if (hasCompile_1_4)
        {
            SLANG_CHECK(gFakeInlineMode == unsigned(slang::SPIRVInlineMode::Exhaustive));
        }
    }
}
