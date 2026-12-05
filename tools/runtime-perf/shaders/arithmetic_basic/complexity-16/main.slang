// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = inputData[i];
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    x = x * 0.91 + 0.03;
    outputData[i] = x;
}
