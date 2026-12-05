
[[vk::binding(0, 0)]] StructuredBuffer<float> inputData : register(t0);
[[vk::binding(1, 0)]] RWStructuredBuffer<float> outputData : register(u0);
[[vk::binding(2, 0)]] cbuffer Params : register(b0)
{
    uint count;
    uint dispatchWidth;
};
[shader("compute")]

[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;

    float x = inputData[i];
    uint steps = 4 + (i % 5);
    for (uint j = 0; j < 32; ++j)
        for (uint k = 0; k < steps; ++k)
        {
            float y = inputData[(i + j * 13 + k * 7) % count];
            x = x * 0.97 + y * 0.02 + float(k) * 0.0001;
        }
    outputData[i] = x;
}
