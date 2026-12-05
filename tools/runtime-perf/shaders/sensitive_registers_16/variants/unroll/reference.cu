typedef unsigned int uint;
struct Buffer { float* data; unsigned long long size; };
struct Params { uint count; uint dispatchWidth; };
struct Globals { Buffer inputData; Buffer outputData; Params* params; };
extern "C" __constant__ Globals SLANG_globalParams;
extern "C" __global__ void computeMain()
{
    const float* inputData = SLANG_globalParams.inputData.data;
    float* outputData = SLANG_globalParams.outputData.data;
    uint count = SLANG_globalParams.params->count;
    uint dispatchWidth = SLANG_globalParams.params->dispatchWidth;
    uint i = blockIdx.x * blockDim.x + threadIdx.x + blockIdx.y * dispatchWidth;
    if (i >= count) return;

    float values[16];
    #pragma unroll
    for (uint j = 0; j < 16; ++j)
        values[j] = __ldg(inputData + ((i + j * 17) % count)) + float(j) * 0.001f;
    float x = 0.0f;
    #pragma unroll
    for (uint k = 0; k < 32; ++k)
    {
        uint a = (i + k * 7) % 16;
        uint b = (a + 3) % 16;
        values[a] = values[a] * 0.91f + values[b] * 0.07f;
        x += values[a];
    }
    outputData[i] = x / float(32);
}
