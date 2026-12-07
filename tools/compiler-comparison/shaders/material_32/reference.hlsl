#include "material_library.hlsli"

[[vk::binding(0, 0)]] StructuredBuffer<float> inputData : register(t0);
[[vk::binding(1, 0)]] RWStructuredBuffer<float> outputData : register(u0);
[[vk::binding(2, 0)]] cbuffer Params : register(b0)
{
    uint count;
    uint dispatchWidth;
};

[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;

    float x = inputData[i];
    for (uint j = 0; j < 32; ++j)
    {
        float y = inputData[(i + j * 17) % count];

        x = evaluateMaterial(x, y, ((i + j) & 3) == 0);

    }
    outputData[i] = x;
}
