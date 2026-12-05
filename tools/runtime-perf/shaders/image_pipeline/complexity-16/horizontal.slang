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
    v += inputData[y * width + uint((int(x) + -16 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -15 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -14 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -13 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -12 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -11 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -10 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -9 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -8 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -7 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -6 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -5 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -4 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -3 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -2 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + -1 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 0 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 1 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 2 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 3 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 4 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 5 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 6 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 7 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 8 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 9 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 10 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 11 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 12 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 13 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 14 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 15 + int(width)) % int(width))];
    v += inputData[y * width + uint((int(x) + 16 + int(width)) % int(width))];
    outputData[i] = v / 33.0;
}
