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

    float x = __ldg(inputData + (i));
    uint steps = 4 + (i % 5);
    #pragma unroll
    for (uint j = 0; j < 32; ++j)
        for (uint k = 0; k < steps; ++k)
        {
            float y = __ldg(inputData + ((i + j * 13 + k * 7) % count));
            x = x * 0.97f + y * 0.02f + float(k) * 0.0001f;
        }
    outputData[i] = x;
}
