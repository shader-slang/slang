// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;
[Differentiable] float function(float x) {
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    x = 0.8 * x + 0.05 * x * x;
    return x;
}

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = inputData[i];
    outputData[i] = fwd_diff(function)(diffPair(x, 1.0)).d;
}
