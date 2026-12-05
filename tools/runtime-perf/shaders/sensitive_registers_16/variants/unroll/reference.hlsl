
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

    float values[16];
    [unroll]
    for (uint j = 0; j < 16; ++j)
        values[j] = inputData[(i + j * 17) % count] + float(j) * 0.001;
    float x = 0.0;
    [unroll]
    for (uint k = 0; k < 32; ++k)
    {
        uint a = (i + k * 7) % 16;
        uint b = (a + 3) % 16;
        values[a] = values[a] * 0.91 + values[b] * 0.07;
        x += values[a];
    }
    outputData[i] = x / float(32);
}
