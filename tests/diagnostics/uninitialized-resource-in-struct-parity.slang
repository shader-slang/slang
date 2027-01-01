// Compare an uninitialized resource local (...Plain) with the same resource in an
// uninitialized aggregate (...Struct). Check Slang's exit status and diagnostics
// for each pair. The SPIR-V and DXIL runs also validate the generated code.
//
// The HLSL, GLSL, Metal and WGSL runs skip downstream validation and make no
// assertions about the emitted text. For example, HLSL can contain an uninitialized
// resource local and GLSL can reference an undeclared value.
//
// Every run sees the front-end warnings for the whole module. The writeOnOnePath
// pair records an existing difference before legalization. The front end warns
// about the conditionally initialized struct but issues no such warning for the
// texture local.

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
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry readParameterBlockPlain -O0
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry readParameterBlockStruct -O0
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry writeOnOnePathPlain
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry writeOnOnePathStruct

Texture2D<float4> gTexture;
SamplerState gSampler;
RWStructuredBuffer<float4> outputBuffer;

cbuffer Settings
{
    uint useArgs;
};

// Resource splitting moves the texture out of the struct and leaves scale behind.
struct TextureArgs
{
    Texture2D<float4> texture;
    float4 scale;
};

// The same split applies when the resource is a structured buffer.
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

// Both kinds of parameter group hold the same ordinary data.
struct Scale
{
    float4 value;
};

// The shader reads constants.value and leaves the outer weight unused.
struct ConstantBufferArgs
{
    ConstantBuffer<Scale> constants;
    float4 weight;
};

// This case keeps the outer weight but reads the value through a parameter block.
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

// Both entry points below initialize their argument only when useArgs != 0,
// then sample it on both paths. Only the struct case produces a warning.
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
