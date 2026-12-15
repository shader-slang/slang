// These tests check diagnostic parity for undefined reads, including the existing
// textual-target limitations: uninitialized HLSL resources, and unnamed undefined
// resource or data arguments in GLSL/WGSL/Metal output. Downstream validation is
// omitted for those targets; the DXIL and SPIR-V cases retain validation.

// Check that a never-written resource has the same outcome on SPIR-V, HLSL, GLSL, Metal and WGSL,
// the targets that split resources out of structs, whether it is a local variable (the `...Plain`
// entry points) or a field of a never-written struct (the `...Struct` entry points): a resource
// that is replaced before use, one that is sampled, a buffer that is read, a `ConstantBuffer` and a
// `ParameterBlock` whose fields are read, and one written on only one path. Each run checks the
// exit status and every diagnostic. The DXIL runs also have DXC check the HLSL for the pairs whose
// local spelling DXC accepts.
//
// The test does not compare the emitted code, but both spellings resolve the resource the same way
// on each target. SPIR-V removes a sample or load through an undefined texture and leaves an
// undefined buffer as an undefined pointer. On HLSL and GLSL, a read through an undefined texture
// or buffer is emitted as it is for the local: HLSL declares an uninitialized local resource, which
// DXC rejects, and GLSL names a value that it does not declare. Metal and WGSL compile every pair.
//
// The front end reports the uninitialized-variable warnings for every function in the module,
// whichever entry point is compiled, so every run expects all of them. They match between the
// spellings, except that the front end does not report a possible use of a resource local that is
// written on only one path, while it does report one for a struct, as it does for a `float4` local.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passUnusedPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passUnusedStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry passUnusedPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry passUnusedStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry passUnusedPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry passUnusedStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readConstantBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readConstantBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readConstantBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readConstantBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readConstantBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readConstantBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readParameterBlockPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readParameterBlockStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readParameterBlockPlain -stage compute -O0
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry readParameterBlockStruct -stage compute -O0
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readParameterBlockPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry readParameterBlockStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readParameterBlockPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry readParameterBlockStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry writeOnOnePathPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry writeOnOnePathStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry writeOnOnePathPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target hlsl -entry writeOnOnePathStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry writeOnOnePathPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target glsl -entry writeOnOnePathStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry passUnusedPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry passUnusedStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry passUnusedPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry passUnusedStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readConstantBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readConstantBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readConstantBufferPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readConstantBufferStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readParameterBlockPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry readParameterBlockStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readParameterBlockPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry readParameterBlockStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry writeOnOnePathPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target metal -entry writeOnOnePathStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry writeOnOnePathPlain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -target wgsl -entry writeOnOnePathStruct -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passUnusedPlain
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passUnusedStruct
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry readConstantBufferPlain
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry readConstantBufferStruct
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry readParameterBlockPlain
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry readParameterBlockStruct
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry writeOnOnePathPlain
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry writeOnOnePathStruct

Texture2D<float4> gTexture;
SamplerState gSampler;
RWStructuredBuffer<float4> outputBuffer;

cbuffer Settings
{
    uint useArgs;
};

// Pair a texture with ordinary data to exercise resource splitting.
struct TextureArgs
{
    Texture2D<float4> texture;
    float4 scale;
};

// Pair a structured buffer with ordinary data to exercise buffer splitting.
struct BufferArgs
{
    StructuredBuffer<float4> values;
    float4 scale;
};

float4 replaceThenLoadPlain(Texture2D<float4> texture)
{
    texture = gTexture;
    return texture.Load(int3(0));
}

float4 replaceThenLoadStruct(TextureArgs args)
{
    args.texture = gTexture;
    return args.texture.Load(int3(0));
}

[numthreads(1, 1, 1)]
void passUnusedPlain()
{
    Texture2D<float4> texture;
    outputBuffer[0] = replaceThenLoadPlain(texture);
//CHECK:                                  ^ use of uninitialized variable
//CHECK:                                  ^ use of uninitialized variable 'texture'
}

[numthreads(1, 1, 1)]
void passUnusedStruct()
{
    TextureArgs args;
    outputBuffer[0] = replaceThenLoadStruct(args);
//CHECK:                                   ^ use of uninitialized variable
//CHECK:                                   ^ use of uninitialized variable 'args'
}

float4 samplePlain(Texture2D<float4> texture)
{
    return texture.SampleLevel(gSampler, float2(0), 0);
}

float4 sampleStruct(TextureArgs args)
{
    return args.texture.SampleLevel(gSampler, float2(0), 0);
}

[numthreads(1, 1, 1)]
void readPlain()
{
    Texture2D<float4> texture;
    outputBuffer[0] = samplePlain(texture);
//CHECK:                         ^ use of uninitialized variable
//CHECK:                         ^ use of uninitialized variable 'texture'
}

[numthreads(1, 1, 1)]
void readStruct()
{
    TextureArgs args;
    outputBuffer[0] = sampleStruct(args);
//CHECK:                          ^ use of uninitialized variable
//CHECK:                          ^ use of uninitialized variable 'args'
}

float4 loadPlain(StructuredBuffer<float4> values)
{
    return values[0];
}

float4 loadStruct(BufferArgs args)
{
    return args.values[0];
}

[numthreads(1, 1, 1)]
void readBufferPlain()
{
    StructuredBuffer<float4> values;
    outputBuffer[0] = loadPlain(values);
//CHECK:                       ^ use of uninitialized variable
//CHECK:                       ^ use of uninitialized variable 'values'
}

[numthreads(1, 1, 1)]
void readBufferStruct()
{
    BufferArgs args;
    outputBuffer[0] = loadStruct(args);
//CHECK:                        ^ use of uninitialized variable
//CHECK:                        ^ use of uninitialized variable 'args'
}

// Provide the ordinary element data read through either kind of parameter group.
struct Scale
{
    float4 value;
};

// Keep the constant-buffer field separate from the aggregate's ordinary weight.
struct ConstantBufferArgs
{
    ConstantBuffer<Scale> constants;
    float4 weight;
};

// Keep the parameter-block field separate from the aggregate's ordinary weight.
struct ParameterBlockArgs
{
    ParameterBlock<Scale> block;
    float4 weight;
};

[numthreads(1, 1, 1)]
void readConstantBufferPlain()
{
    ConstantBuffer<Scale> constants;
    outputBuffer[0] = constants.value;
//CHECK:            ^ use of uninitialized variable
//CHECK:            ^ use of uninitialized variable 'constants'
}

[numthreads(1, 1, 1)]
void readConstantBufferStruct()
{
    ConstantBufferArgs args;
    outputBuffer[0] = args.constants.value;
//CHECK:            ^ use of uninitialized variable
//CHECK:            ^ use of uninitialized variable 'args'
}

[numthreads(1, 1, 1)]
void readParameterBlockPlain()
{
    ParameterBlock<Scale> block;
    outputBuffer[0] = block.value;
//CHECK:            ^ use of uninitialized variable
//CHECK:            ^ use of uninitialized variable 'block'
}

[numthreads(1, 1, 1)]
void readParameterBlockStruct()
{
    ParameterBlockArgs args;
    outputBuffer[0] = args.block.value;
//CHECK:            ^ use of uninitialized variable
//CHECK:            ^ use of uninitialized variable 'args'
}

TextureArgs makeArgs()
{
    TextureArgs args;
    args.texture = gTexture;
    args.scale = float4(2);
    return args;
}

[numthreads(1, 1, 1)]
void writeOnOnePathPlain()
{
    Texture2D<float4> texture;
    if (useArgs != 0)
        texture = gTexture;
    outputBuffer[0] = samplePlain(texture);
}

[numthreads(1, 1, 1)]
void writeOnOnePathStruct()
{
    TextureArgs args;
    if (useArgs != 0)
        args = makeArgs();
    outputBuffer[0] = sampleStruct(args);
//CHECK:                          ^ possible use of uninitialized variable
//CHECK:                          ^ variable 'args' may be uninitialized on some paths; it is only conditionally assigned
}
