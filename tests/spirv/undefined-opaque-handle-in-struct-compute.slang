// Check that a shader that passes a never-written struct holding a texture to a function, which
// samples the texture only on a path that is not taken, runs on Vulkan and returns the value that
// it computes without the struct's texture.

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

// Leave these sampling arguments uninitialized while keeping their resource-access path untaken.
struct SampleArgs
{
    Texture2D<float4> texture;
    SamplerState samplerState;
    float4 scale;
};

// Sample the supplied handles with scale (1, 2, 3, 4) when flags[0] == 0.
// The other path reads args, whose undefined handles must not be accessed by this runtime test.
float4 sampleIfFlagged(Texture2D<float4> t, SamplerState s, SampleArgs args)
{
    float4 r = t.SampleLevel(s, float2(0), 0) * float4(1, 2, 3, 4);
    if (flags[0] != 0)
        r = args.texture.SampleLevel(args.samplerState, float2(0), 0) * args.scale;
    return r;
}

// With the initialized test inputs (flags[0] == 0 and a unit texture), write (1, 2, 3, 4)
// and (1, 1, 1, 1) to the two output elements without reading the undefined sampling arguments.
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
