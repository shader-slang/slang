// Companion regression for #5892 (tests/hlsl/test-5892.slang), covering the CUDA
// side of the same capability change. The readonly non-MS `Load` overloads on
// `_Texture` and the readonly `Buffer<T>` members carry `texture_sm_4_0`
// (= `sm_4_0_version`), whose CUDA term is `_cuda_sm_2_0` rather than the
// `_cuda_sm_6_0` of `sm_4_1_version`. A compute shader that only fetches a
// texel must therefore compile without `warning[E41012]` even when an
// explicit mid-range arch capability is requested -- before the fix this
// request was implicitly upgraded to `cuda_sm_6_0`.
//
// This file is separate from test-5892.slang because that module declares a
// multisampled texture, which the CUDA target cannot legalize even when the
// entry point never uses it.

//TEST:SIMPLE(filecheck=CUDA_LOAD): -target cuda -stage compute -entry cuMain -capability cuda_sm_3_5
// CUDA_LOAD-NOT: warning[E41012]
// CUDA_LOAD: tex2Dfetch

Texture2D<float4> image;
RWStructuredBuffer<float4> output;

[numthreads(1, 1, 1)]
void cuMain(uint3 tid : SV_DispatchThreadID)
{
    output[tid.x] = image.Load(int3(tid.xy, 0));
}
