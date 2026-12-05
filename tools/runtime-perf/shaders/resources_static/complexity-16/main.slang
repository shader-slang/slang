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
    x += resources[0][i % 256];
    x += resources[1][i % 256];
    x += resources[2][i % 256];
    x += resources[3][i % 256];
    x += resources[4][i % 256];
    x += resources[5][i % 256];
    x += resources[6][i % 256];
    x += resources[7][i % 256];
    x += resources[8][i % 256];
    x += resources[9][i % 256];
    x += resources[10][i % 256];
    x += resources[11][i % 256];
    x += resources[12][i % 256];
    x += resources[13][i % 256];
    x += resources[14][i % 256];
    x += resources[15][i % 256];
    outputData[i] = x;
}
