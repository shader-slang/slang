// Stability workload. Edit this committed shader directly.
StructuredBuffer<float> inputData;
RWStructuredBuffer<float> outputData;
uniform uint count;
uniform uint width;
uniform uint dispatchWidth;
struct MatrixData { column_major float4x4 value; };
StructuredBuffer<MatrixData> matrices;

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    float x = inputData[i];
    float4 v = float4(x, x + 0.1, x + 0.2, x + 0.3);
    float4x4 m = matrices[i % 16].value;
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    v = mul(m, v);
    outputData[i] = dot(v, float4(1, 2, 3, 4));
}
