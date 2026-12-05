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
    uint x = i % width; uint y = i / width; uint height = count / width;
    float v = 0;
    v += inputData[uint((int(y) + -4 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + -3 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + -2 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + -1 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + 0 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + 1 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + 2 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + 3 + int(height)) % int(height)) * width + x];
    v += inputData[uint((int(y) + 4 + int(height)) % int(height)) * width + x];
    outputData[i] = v / 9.0;
}
