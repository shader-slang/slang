// Backward autodiff through nested dispatch, where the context of a method holds an interface.
// `Path` stores only a `Diffuse`, so its context is widened. `Glossy` stores one `IBsdf` per
// iteration, and is generic so that its context type is a `specialize`. `Textured` adds a third
// level, and `renderInLoop` stores one context per iteration. dx11 is skipped because fxc cannot
// unroll the loops.

//TEST:COMPARE_COMPUTE(targets=all-dx11, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 1 2 3], stride=4):name=inputBuffer
RWStructuredBuffer<uint> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[anyValueSize(16)]
dyn interface ITex
{
    [Differentiable]
    float lookup(float x);
};

struct TexA : ITex
{
    [Differentiable, NoDiffThis]
    float lookup(float x) { return 2.0f * x; }
};

struct TexB : ITex
{
    [Differentiable, NoDiffThis]
    float lookup(float x) { return x * x; }
};

ITex makeTex(uint id)
{
    if (inputBuffer[id] == 2)
        return TexA();
    return TexB();
}

[anyValueSize(16)]
dyn interface IBsdf
{
    [Differentiable]
    float eval(float x);
};

struct Diffuse : IBsdf
{
    float k;

    [Differentiable, NoDiffThis]
    float eval(float x) { return k * x; }
};

struct Plastic : IBsdf
{
    float k;

    [Differentiable, NoDiffThis]
    float eval(float x) { return k * x * x; }
};

struct Textured : IBsdf
{
    uint texId;

    [Differentiable, NoDiffThis]
    float eval(float x)
    {
        ITex tex = no_diff makeTex(texId);
        return tex.lookup(x) * x;
    }
};

// Reads the buffer so that the backward pass stores the result instead of recomputing it.
IBsdf makeDiffuse(uint id)
{
    return Diffuse(2.0f + float(inputBuffer[id]));
}

IBsdf makeBsdf(uint id)
{
    if (inputBuffer[id] == 1)
        return Plastic(3.0f);
    return Textured(id);
}

[anyValueSize(16)]
dyn interface IIntegrator
{
    [Differentiable]
    float sample(float x);
};

struct Path : IIntegrator
{
    uint bsdfId;

    [Differentiable, NoDiffThis]
    float sample(float x)
    {
        IBsdf bsdf = no_diff makeDiffuse(bsdfId);
        return bsdf.eval(x);
    }
};

interface ITag
{
    float scale();
};

struct TagA : ITag
{
    float scale() { return 1.0f; }
};

ITag makeTag(uint id)
{
    return TagA();
}

struct Glossy<Tg : ITag> : IIntegrator
{
    uint bsdfId;

    [Differentiable, NoDiffThis]
    float sample(float x)
    {
        float result = 0.0f;
        for (uint i = 0; i < 3; i++)
        {
            IBsdf bsdf = no_diff makeBsdf(bsdfId);
            result += bsdf.eval(x);
        }
        return result;
    }
};

IIntegrator makeGlossy<Tg : ITag>(Tg tag, uint id)
{
    return Glossy<Tg>(id);
}

IIntegrator makeIntegrator(uint id)
{
    if (inputBuffer[id] == 0)
        return Path(id);
    return makeGlossy(makeTag(id), id);
}

[Differentiable]
float render(IIntegrator integrator, float x)
{
    return integrator.sample(x);
}

[Differentiable]
float renderInLoop(IIntegrator integrator, float x)
{
    float result = 0.0f;
    for (uint i = 0; i < 2; i++)
        result += integrator.sample(x);
    return result;
}

[shader("compute"), numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    IIntegrator integrator = makeIntegrator(tid.x);
    var dp = diffPair(1.0f, 0.0f);
    bwd_diff(render)(integrator, dp, 1.0f);
    outputBuffer[2 * tid.x] = dp.d;
    dp = diffPair(1.0f, 0.0f);
    bwd_diff(renderInLoop)(integrator, dp, 1.0f);
    outputBuffer[2 * tid.x + 1] = dp.d;
}

// d/dx at x = 1, for `render` and for the two iterations of `renderInLoop`: `Path` with `Diffuse`
// (2x) gives 2. `Glossy` sums three evaluations: `Plastic` (3x^2) gives 3 * 6 = 18, `Textured`
// gives 3 * 4 = 12 with `TexA` (2x * x) and 3 * 3 = 9 with `TexB` (x^2 * x).
// CHECK: 2.0
// CHECK-NEXT: 4.0
// CHECK-NEXT: 18.0
// CHECK-NEXT: 36.0
// CHECK-NEXT: 12.0
// CHECK-NEXT: 24.0
// CHECK-NEXT: 9.0
// CHECK-NEXT: 18.0
