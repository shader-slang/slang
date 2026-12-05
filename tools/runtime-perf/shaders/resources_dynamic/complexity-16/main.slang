// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;
StructuredBuffer<float> resources[16];

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = 0;
    uint base = uint(inputData[0] * 1000) % 16;
    x += resources[(base + 0) % 16][i % 256];
    x += resources[(base + 1) % 16][i % 256];
    x += resources[(base + 2) % 16][i % 256];
    x += resources[(base + 3) % 16][i % 256];
    x += resources[(base + 4) % 16][i % 256];
    x += resources[(base + 5) % 16][i % 256];
    x += resources[(base + 6) % 16][i % 256];
    x += resources[(base + 7) % 16][i % 256];
    x += resources[(base + 8) % 16][i % 256];
    x += resources[(base + 9) % 16][i % 256];
    x += resources[(base + 10) % 16][i % 256];
    x += resources[(base + 11) % 16][i % 256];
    x += resources[(base + 12) % 16][i % 256];
    x += resources[(base + 13) % 16][i % 256];
    x += resources[(base + 14) % 16][i % 256];
    x += resources[(base + 15) % 16][i % 256];
    outputData[i] = x;
}
