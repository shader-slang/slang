// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;
StructuredBuffer<float> resources[1];

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = 0;
    uint base = uint(inputData[0] * 1000) % 1;
    x += resources[(base + 0) % 1][i % 256];
    outputData[i] = x;
}
