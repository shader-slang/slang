#include "material_library.cuh"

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

    float x = inputData[i];
    for (uint j = 0; j < 32; ++j)
    {
        float y = inputData[(i + j * 17) % count];

        x = evaluateMaterial(x, y, ((i + j) & 3) == 0);

    }
    outputData[i] = x;
}
