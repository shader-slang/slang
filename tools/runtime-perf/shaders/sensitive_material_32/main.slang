
[[vk::binding(0, 0)]] StructuredBuffer<float> inputData : register(t0);
[[vk::binding(1, 0)]] RWStructuredBuffer<float> outputData : register(u0);
[[vk::binding(2, 0)]] cbuffer Params : register(b0)
{
    uint count;
    uint dispatchWidth;
};

interface Transform { float apply(float x, float y); }
struct Diffuse : Transform
{
    float apply(float x, float y) { return x * 0.91 + y * 0.07; }
}
struct Glossy : Transform
{
    float apply(float x, float y) { return x * 0.83 + y * y * 0.13; }
}
struct Layer<T : Transform> : Transform
{
    T inner;
    float apply(float x, float y) { return inner.apply(x, y) * 0.98 + 0.001; }
}
float evaluate<T : Transform>(T t, float x, float y) { return t.apply(x, y); }
[shader("compute")]

[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;

    float x = inputData[i];
    for (uint j = 0; j < 32; ++j)
    {
        float y = inputData[(i + j * 17) % count];

        if (((i + j) & 3) == 0)
            x = evaluate(Layer<Layer<Glossy> >(), x, y);
        else
            x = evaluate(Layer<Layer<Diffuse> >(), x, y);

    }
    outputData[i] = x;
}
