// Check that a never-written array of textures compiles to SPIR-V the same way whether it is a
// local variable or a field of a never-written struct.
//
// When useArgs != 0, the shader samples an undefined array element (SAMPLED). The struct
// spelling leaves an `OpUndef` of the image-array type, as the local spelling does; the
// validator accepts it, because VUID-12464 forbids an `OpUndef` only of an image, sampler or
// acceleration-structure type itself. When only an ordinary field of the struct is read (UNUSED),
// no `OpUndef` of the image or image-array type is left.

//TEST:SIMPLE(filecheck=SAMPLED):-target spirv -entry sampleArrayOnTakenPath -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=SAMPLED):-target spirv -entry sampleArrayOnTakenPath -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=SAMPLED):-target spirv -entry sampleArrayFieldOnTakenPath -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=SAMPLED):-target spirv -entry sampleArrayFieldOnTakenPath -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=UNUSED):-target spirv -entry readFieldBesideArray -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=UNUSED):-target spirv -entry readFieldBesideArray -stage compute -validate-ir -Wno-41016 -O0

// SAMPLED: %[[IMG:[A-Za-z0-9_]+]] = OpTypeImage %float 2D 2 0 0 1
// SAMPLED-NOT: OpUndef %[[IMG]]
// SAMPLED: OpUndef %_arr_[[IMG]]_int_2
// SAMPLED-NOT: OpUndef %[[IMG]]

// UNUSED: %[[IMG:[A-Za-z0-9_]+]] = OpTypeImage %float 2D 2 0 0 1
// UNUSED-NOT: OpUndef %[[IMG]]
// UNUSED-NOT: OpUndef %_arr_{{.*}}[[IMG]]_

Texture2D<float4> gTexture;
SamplerState gSampler;
RWStructuredBuffer<float4> outputBuffer;

cbuffer Settings
{
    uint useArgs;
};

// The shader samples gTexture first, then samples the undefined local array if useArgs != 0.
[numthreads(1, 1, 1)]
void sampleArrayOnTakenPath()
{
    Texture2D<float4> textures[2];
    float4 r = gTexture.SampleLevel(gSampler, float2(0), 0);
    if (useArgs != 0)
        r = textures[0].SampleLevel(gSampler, float2(0), 0);
    outputBuffer[0] = r;
}

// Separate the texture array from ordinary data when legalizing an undefined aggregate.
struct ArrayArgs
{
    Texture2D<float4> textures[2];
    float4 scale;
};

// Here the shader samples gTexture first, then the undefined array field if useArgs != 0.
[numthreads(1, 1, 1)]
void sampleArrayFieldOnTakenPath()
{
    ArrayArgs args;
    float4 r = gTexture.SampleLevel(gSampler, float2(0), 0);
    if (useArgs != 0)
        r = args.textures[0].SampleLevel(gSampler, float2(0), 0);
    outputBuffer[0] = r;
}

[numthreads(1, 1, 1)]
void readFieldBesideArray()
{
    ArrayArgs args;
    outputBuffer[0] = args.scale + gTexture.SampleLevel(gSampler, float2(0), 0);
}
