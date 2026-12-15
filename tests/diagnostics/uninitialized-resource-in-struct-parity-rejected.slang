// These tests check diagnostic parity for undefined reads, including the existing
// textual-target limitations: uninitialized HLSL resources, and unnamed undefined
// resource or data arguments in GLSL/WGSL/Metal output. Downstream validation is
// omitted for those targets; the SPIR-V cases retain validation.

// Check that a never-written texture that SPIR-V cannot compile is rejected the same way whether it
// is a local variable (the `...Plain` entry points) or a field of a never-written struct (the
// `...Struct` entry points), and that HLSL, GLSL, Metal and WGSL compile both spellings.
//
// A texture copied into an array next to a bound texture stays an undefined handle that the direct
// SPIR-V path can neither remove nor give an `OpUndef`, so both spellings report a use of an
// uninitialized opaque handle at the same place (COPY_PLAIN, COPY_STRUCT). An array of textures
// passed to a function that samples it is a local opaque array, which SPIR-V does not support for
// either spelling (ARRAY_PLAIN, ARRAY_STRUCT). The other targets report only the
// uninitialized-variable warnings for all four entry points (TEXT), and HLSL emits the same
// uninitialized local texture array, read by the sample, for both spellings of the passed array
// (HLSL_ARRAY).
//
// The front end reports the uninitialized-variable warnings for every function in the module,
// whichever entry point is compiled, so every run expects all of them.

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
