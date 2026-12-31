// The program links against the Slang static libraries built with 64-bit
// WebAssembly memory (-sMEMORY64) and compiles a compute shader to WGSL. CI
// builds it with -sSTACK_SIZE=1MB, the stack size that docs/building.md
// recommends, and runs it in node. The shader differentiates a generic function
// through an interface, which needs more than Emscripten's default 64 KB stack,
// so a smaller stack fails the run.

#include "slang-com-ptr.h"
#include "slang.h"

#include <cstdio>

static_assert(sizeof(void*) == 8, "Build with 64-bit memory (-sMEMORY64)");

static const char* kSource = R"(
RWStructuredBuffer<float> outputBuffer;

interface IShape : IDifferentiable
{
    [Differentiable]
    float area();
}

struct Square : IShape
{
    float side;

    [Differentiable]
    float area() { return side * side; }
}

[Differentiable]
float total<T : IShape>(T shape, float scale)
{
    return shape.area() * scale + scale * scale;
}

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    uint idx = dispatchThreadId.x;
    var shape = diffPair(Square(float(idx)), Square.Differential(1.0));
    var scale = diffPair(2.0, 0.0);
    bwd_diff(total<Square>)(shape, scale, 1.0);
    outputBuffer[idx] = fwd_diff(total<Square>)(shape, scale).d + shape.d.side;
}
)";

static void printDiagnostics(slang::IBlob* diagnostics)
{
    if (diagnostics)
        std::fprintf(stderr, "%s\n", (const char*)diagnostics->getBufferPointer());
}

int main()
{
    Slang::ComPtr<slang::IGlobalSession> globalSession;
    if (SLANG_FAILED(slang::createGlobalSession(globalSession.writeRef())))
    {
        std::fprintf(stderr, "Failed to create the global session\n");
        return 1;
    }

    slang::TargetDesc targetDesc = {};
    targetDesc.format = SLANG_WGSL;
    slang::SessionDesc sessionDesc = {};
    sessionDesc.targets = &targetDesc;
    sessionDesc.targetCount = 1;
    Slang::ComPtr<slang::ISession> session;
    if (SLANG_FAILED(globalSession->createSession(sessionDesc, session.writeRef())))
    {
        std::fprintf(stderr, "Failed to create a session\n");
        return 1;
    }

    Slang::ComPtr<slang::IBlob> diagnostics;
    Slang::ComPtr<slang::IModule> module(session->loadModuleFromSourceString(
        "link-test",
        "link-test.slang",
        kSource,
        diagnostics.writeRef()));
    if (!module)
    {
        printDiagnostics(diagnostics);
        return 1;
    }

    Slang::ComPtr<slang::IEntryPoint> entryPoint;
    if (SLANG_FAILED(module->findEntryPointByName("computeMain", entryPoint.writeRef())))
    {
        std::fprintf(stderr, "Failed to find the entry point\n");
        return 1;
    }

    slang::IComponentType* components[] = {module, entryPoint};
    Slang::ComPtr<slang::IComponentType> program;
    if (SLANG_FAILED(session->createCompositeComponentType(
            components,
            2,
            program.writeRef(),
            diagnostics.writeRef())))
    {
        printDiagnostics(diagnostics);
        return 1;
    }

    Slang::ComPtr<slang::IBlob> code;
    if (SLANG_FAILED(program->getEntryPointCode(0, 0, code.writeRef(), diagnostics.writeRef())) ||
        !code || code->getBufferSize() == 0)
    {
        printDiagnostics(diagnostics);
        return 1;
    }

    std::printf("Compiled %zu bytes of WGSL\n", code->getBufferSize());
    return 0;
}
