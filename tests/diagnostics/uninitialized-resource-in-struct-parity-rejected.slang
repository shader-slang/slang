// Direct SPIR-V rejects both the local and struct spellings before validation.
// COPY keeps an undefined texture next to a bound one in an array. ARRAY passes
// a local array of opaque handles to a sampling function. Check the distinct
// errors for these two cases along with the warnings from all four entry points.
//
// HLSL, GLSL, Metal and WGSL check only Slang's exit status and warnings (TEXT).
// HLSL_ARRAY also checks that the sample reads an uninitialized local array.
// These runs skip downstream validation.

//TEST:SIMPLE(diag=COPY_PLAIN): -target spirv -entry copyPlain -stage compute
//TEST:SIMPLE(diag=COPY_STRUCT): -target spirv -entry copyStruct -stage compute
//TEST:SIMPLE(diag=ARRAY_PLAIN): -target spirv -entry passArrayPlain -stage compute
//TEST:SIMPLE(diag=ARRAY_STRUCT): -target spirv -entry passArrayStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target hlsl -entry copyPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target hlsl -entry copyStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target hlsl -entry passArrayPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target hlsl -entry passArrayStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target glsl -entry copyPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target glsl -entry copyStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target glsl -entry passArrayPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target glsl -entry passArrayStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target metal -entry copyPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target metal -entry copyStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target metal -entry passArrayPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target metal -entry passArrayStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target wgsl -entry copyPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target wgsl -entry copyStruct -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target wgsl -entry passArrayPlain -stage compute
//TEST:SIMPLE(diag=TEXT,exit-code=0,no-downstream-validation): -target wgsl -entry passArrayStruct -stage compute
//TEST:SIMPLE(filecheck=HLSL_ARRAY,no-downstream-validation): -target hlsl -entry passArrayPlain -stage compute
//TEST:SIMPLE(filecheck=HLSL_ARRAY,no-downstream-validation): -target hlsl -entry passArrayStruct -stage compute

// HLSL_ARRAY: Texture2D<float4 > [[ARRAY:[A-Za-z0-9_]+]][2L];
// HLSL_ARRAY: [[ARRAY]][int(0)].SampleLevel(

// Neither spelling gives the local opaque array a source location.
//ARRAY_PLAIN: opaque type in local variable is not supported for Khronos targets
//ARRAY_PLAIN: a resource or other opaque-typed value ('Texture2D') cannot be placed in a function-local variable
//ARRAY_STRUCT: opaque type in local variable is not supported for Khronos targets
//ARRAY_STRUCT: a resource or other opaque-typed value ('Texture2D') cannot be placed in a function-local variable

Texture2D<float4> gTexture;
SamplerState gSampler;
RWStructuredBuffer<float4> outputBuffer;

cbuffer Settings
{
    uint textureIndex;
};

// Supply one undefined texture to an array that also contains a bound texture.
struct TextureArgs
{
    Texture2D<float4> texture;
    float4 scale;
};

[numthreads(1, 1, 1)]
void copyPlain()
{
    Texture2D<float4> texture;
    Texture2D<float4> textures[2] = { gTexture, texture };
//TEXT:                             ^ use of uninitialized variable
//TEXT:                             ^ use of uninitialized variable 'texture'
//ARRAY_STRUCT:                     ^ use of uninitialized variable
//ARRAY_STRUCT:                     ^ use of uninitialized variable 'texture'
//ARRAY_PLAIN:                      ^ use of uninitialized variable
//ARRAY_PLAIN:                      ^ use of uninitialized variable 'texture'
//COPY_STRUCT:                      ^ use of uninitialized variable
//COPY_STRUCT:                      ^ use of uninitialized variable 'texture'
//COPY_PLAIN:                       ^ use of uninitialized variable
//COPY_PLAIN:                       ^ use of uninitialized variable 'texture'
//COPY_PLAIN:                       ^ use of uninitialized opaque handle
//COPY_PLAIN:                       ^ use of uninitialized opaque handle 'Texture2D'
    outputBuffer[0] = textures[textureIndex].Load(int3(0));
}

[numthreads(1, 1, 1)]
void copyStruct()
{
    TextureArgs args;
    Texture2D<float4> textures[2] = { gTexture, args.texture };
//TEXT:                             ^ use of uninitialized variable
//TEXT:                             ^ use of uninitialized variable 'args'
//ARRAY_STRUCT:                     ^ use of uninitialized variable
//ARRAY_STRUCT:                     ^ use of uninitialized variable 'args'
//ARRAY_PLAIN:                      ^ use of uninitialized variable
//ARRAY_PLAIN:                      ^ use of uninitialized variable 'args'
//COPY_STRUCT:                      ^ use of uninitialized variable
//COPY_STRUCT:                      ^ use of uninitialized variable 'args'
//COPY_STRUCT:                      ^ use of uninitialized opaque handle
//COPY_STRUCT:                      ^ use of uninitialized opaque handle 'Texture2D'
//COPY_PLAIN:                       ^ use of uninitialized variable
//COPY_PLAIN:                       ^ use of uninitialized variable 'args'
    outputBuffer[0] = textures[textureIndex].Load(int3(0));
}

// Pass an undefined texture array through an aggregate with an ordinary data field.
struct ArrayArgs
{
    Texture2D<float4> textures[2];
    float4 scale;
};

float4 sampleFirstPlain(Texture2D<float4> textures[2])
{
    return textures[0].SampleLevel(gSampler, float2(0), 0);
}

float4 sampleFirstStruct(ArrayArgs args)
{
    return args.textures[0].SampleLevel(gSampler, float2(0), 0);
}

[numthreads(1, 1, 1)]
void passArrayPlain()
{
    Texture2D<float4> textures[2];
    outputBuffer[0] = sampleFirstPlain(textures);
//TEXT:                               ^ use of uninitialized variable
//TEXT:                               ^ use of uninitialized variable 'textures'
//ARRAY_STRUCT:                       ^ use of uninitialized variable
//ARRAY_STRUCT:                       ^ use of uninitialized variable 'textures'
//ARRAY_PLAIN:                        ^ use of uninitialized variable
//ARRAY_PLAIN:                        ^ use of uninitialized variable 'textures'
//COPY_STRUCT:                        ^ use of uninitialized variable
//COPY_STRUCT:                        ^ use of uninitialized variable 'textures'
//COPY_PLAIN:                         ^ use of uninitialized variable
//COPY_PLAIN:                         ^ use of uninitialized variable 'textures'
}

[numthreads(1, 1, 1)]
void passArrayStruct()
{
    ArrayArgs args;
    outputBuffer[0] = sampleFirstStruct(args);
//TEXT:                                ^ use of uninitialized variable
//TEXT:                                ^ use of uninitialized variable 'args'
//ARRAY_STRUCT:                        ^ use of uninitialized variable
//ARRAY_STRUCT:                        ^ use of uninitialized variable 'args'
//ARRAY_PLAIN:                         ^ use of uninitialized variable
//ARRAY_PLAIN:                         ^ use of uninitialized variable 'args'
//COPY_STRUCT:                         ^ use of uninitialized variable
//COPY_STRUCT:                         ^ use of uninitialized variable 'args'
//COPY_PLAIN:                          ^ use of uninitialized variable
//COPY_PLAIN:                          ^ use of uninitialized variable 'args'
}
