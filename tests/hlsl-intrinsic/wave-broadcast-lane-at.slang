//TEST_CATEGORY(wave, compute)
//DISABLE_TEST:COMPARE_COMPUTE_EX(targets=cpu): -compute -shaderobj
//DISABLE_TEST:COMPARE_COMPUTE_EX:-slang -compute -shaderobj
//TEST:COMPARE_COMPUTE_EX(targets=dx12): -slang -compute -profile cs_6_0 -shaderobj
// The direct SPIR-V path handles WaveReadLaneAt on a matrix; the via-GLSL path does not, so
// this line pins `targets=vk`, the direct SPIR-V path, rather than the `glsl` target's
// via-GLSL path.
//TEST:COMPARE_COMPUTE_EX(targets=vk): -compute -shaderobj
//TEST:COMPARE_COMPUTE_EX(targets=cuda): -compute -capability cuda_sm_7_0 -shaderobj

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(4, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int idx = int(dispatchThreadID.x);
    
    int value = 0;
    
    // Scalar
    
    value += WaveBroadcastLaneAt(idx, 1);
    
    // vector
    
    {
        float2 v = float2(idx + 1, idx + 2);
        float2 readValue = WaveBroadcastLaneAt(v, 2);
        
        value += int(readValue[0] + readValue[1]);
    }
        
    // matrix
    {
        matrix<int, 2, 2> v = matrix<int, 2, 2>(idx, idx - 1, idx * 3, idx - 2);
        
        matrix<int, 2, 2> readValue = WaveBroadcastLaneAt(v, 3);
        
        value += int(readValue[0][0] + readValue[0][1] + readValue[1][0] + readValue[1][1]);
    }
    
    outputBuffer[idx] = value;
}