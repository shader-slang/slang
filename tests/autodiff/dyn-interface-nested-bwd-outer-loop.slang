// Backward autodiff through a nested dispatch that is called in a loop. The backward pass stores
// one `T.MinimalContext` per iteration while the witness-table entries of that associated type are
// still lazily translated placeholders. For the generic `TaggedPath`, whose `Tg` comes from an
// `ITag` value, that entry is a `specialize` of a generic type rather than a placeholder, and
// type-flow resolves it as well.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 1], stride=4):name=inputBuffer
RWStructuredBuffer<uint> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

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

IBsdf makeBsdf(uint id)
{
    if (inputBuffer[id] == 0)
        return Diffuse(2.0f);
    return Plastic(3.0f);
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
        IBsdf bsdf = no_diff makeBsdf(bsdfId);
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

struct TaggedPath<Tg : ITag> : IIntegrator
{
    uint bsdfId;

    [Differentiable, NoDiffThis]
    float sample(float x)
    {
        IBsdf bsdf = no_diff makeBsdf(bsdfId);
        return bsdf.eval(x);
    }
};

IIntegrator makeTaggedPath<Tg : ITag>(Tg tag, uint id)
{
    return TaggedPath<Tg>(id);
}

struct Constant : IIntegrator
{
    [Differentiable, NoDiffThis]
    float sample(float x) { return x; }
};

IIntegrator makeIntegrator(uint id)
{
    if (inputBuffer[id] > 1)
        return Constant();
    if (id == 0)
        return Path(id);
    ITag tag = makeTag(id);
    return makeTaggedPath(tag, id);
}

[Differentiable]
float render(IIntegrator integrator, float x)
{
    float result = 0.0f;
    for (uint i = 0; i < 2; i++)
        result += integrator.sample(x);
    return result;
}

[shader("compute"), numthreads(2, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    IIntegrator integrator = makeIntegrator(tid.x);
    var dp = diffPair(1.0f, 0.0f);
    bwd_diff(render)(integrator, dp, 1.0f);
    outputBuffer[tid.x] = dp.d;
}

// Thread 0 uses `Path` with `Diffuse`, thread 1 `TaggedPath` with `Plastic`. d/dx at x = 1 over two
// iterations: `Diffuse` (2x) gives 2 * 2 = 4; `Plastic` (3x^2) gives 2 * 6 = 12.
// CHECK: 4.0
// CHECK-NEXT: 12.0
