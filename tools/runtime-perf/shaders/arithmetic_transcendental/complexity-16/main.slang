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
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    x = sin(x) * 0.4 + cos(x * 0.7) * 0.2 + 0.1;
    outputData[i] = x;
}
