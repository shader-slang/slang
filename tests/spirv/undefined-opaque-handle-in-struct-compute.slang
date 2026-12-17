// This Vulkan shader passes an uninitialized SampleArgs to sampleIfFlagged.
// The test sets flags[0] to zero so the helper skips the branch that reads those fields.
// The result must still match the scaled sample from the bound texture.

//TEST:COMPARE_COMPUTE(targets=vk,filecheck-buffer=CHECK): -output-using-type -xslang -Wno-41016
//TEST:COMPARE_COMPUTE(targets=vk,filecheck-buffer=CHECK): -output-using-type -xslang -Wno-41016 -xslang -O0

//TEST_INPUT:ubuffer(data=[0], stride=4):name=flags
RWStructuredBuffer<uint> flags;

//TEST_INPUT: Texture2D(size=4, content = one):name gTexture
Texture2D<float4> gTexture;

//TEST_INPUT: Sampler:name gSampler
SamplerState gSampler;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float4> outputBuffer;

// SampleArgs keeps the uninitialized texture, sampler and scale in one argument.
struct SampleArgs
{
    Texture2D<float4> texture;
    SamplerState samplerState;
    float4 scale;
};

// When flags[0] == 0, the helper returns the bound texture sample scaled by (1, 2, 3, 4).
// A nonzero flag would replace that result with a sample from the uninitialized handles in args.
float4 sampleIfFlagged(Texture2D<float4> t, SamplerState s, SampleArgs args)
{
    float4 r = t.SampleLevel(s, float2(0), 0) * float4(1, 2, 3, 4);
    if (flags[0] != 0)
        r = args.texture.SampleLevel(args.samplerState, float2(0), 0) * args.scale;
    return r;
}

// The bound texture returns ones. With flags[0] == 0, the first output is the scaled sample
// (1, 2, 3, 4) and the second is the unscaled sample (1, 1, 1, 1).
[numthreads(1, 1, 1)]
void computeMain()
{
    SampleArgs args;
    outputBuffer[0] = sampleIfFlagged(gTexture, gSampler, args);
    outputBuffer[1] = gTexture.SampleLevel(gSampler, float2(0), 0);
    // CHECK: 1.0
    // CHECK-NEXT: 2.0
    // CHECK-NEXT: 3.0
    // CHECK-NEXT: 4.0
    // CHECK-NEXT: 1.0
    // CHECK-NEXT: 1.0
    // CHECK-NEXT: 1.0
    // CHECK-NEXT: 1.0
}
