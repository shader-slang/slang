// https://github.com/shader-slang/slang/issues/12278

//TEST:SIMPLE(filecheck=CHECK): -target cuda -entry computeMain -stage compute

// CHECK: struct GlobalParams
// CHECK: SamplerComparisonState g_scmp
// CHECK: Array<SamplerComparisonState> g_scmpArray

SamplerComparisonState g_scmp;
SamplerComparisonState g_scmpArray[];
RWStructuredBuffer<float> g_out;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    g_out[0] = 1.0f;
}
