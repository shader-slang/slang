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
    #pragma unroll
    for (uint j = 0; j < 32; ++j)
    {
        float y = __ldg(inputData + ((i + j * 17) % count));
        x = ((i + j) & 3) == 0
            ? x * 0.797132f + y * y * 0.124852f + 0.00198f
            : x * 0.873964f + y * 0.067228f + 0.00198f;
    }
    outputData[i] = x;
}
