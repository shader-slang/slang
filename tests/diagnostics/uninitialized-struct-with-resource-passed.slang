// Passing a struct to a helper must compile to DXIL and SPIR-V when the helper
// replaces the texture or ignores the constant buffer containing it. The third
// case checks the warning for a conditionally initialized struct.
// Each run expects the front-end warnings from all three entry points.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passStruct -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passStruct -stage compute -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passStructWithConstantBuffer -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passStructWithConstantBuffer -stage compute -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passStructWrittenOnOnePath -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passStructWrittenOnOnePath -stage compute -Wno-31106 -Wno-31107

Texture2D<float4> gTexture;
RWStructuredBuffer<float4> outputBuffer;

// loadWith replaces both the texture and the scale before reading either field.
struct SampleArgs
{
    Texture2D<float4> texture;
    float4 scale;
};

float4 loadWith(Texture2D<float4> t, SampleArgs args)
{
    args.texture = t;
    args.scale = float4(2);
    return args.texture.Load(int3(0)) * args.scale;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void passStruct()
{
    SampleArgs args;
    outputBuffer[0] = loadWith(gTexture, args);
//CHECK:                      ^ use of uninitialized variable
//CHECK:                      ^ use of uninitialized variable 'args'
}

// Here the texture is nested inside a constant buffer. The callee ignores the entire
// buffer and replaces the outer weight before reading it.
struct ArgsWithConstantBuffer
{
    ConstantBuffer<SampleArgs> constants;
    float4 weight;
};

float4 loadWithWeight(Texture2D<float4> t, ArgsWithConstantBuffer args)
{
    args.weight = float4(3);
    return t.Load(int3(0)) * args.weight;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void passStructWithConstantBuffer()
{
    ArgsWithConstantBuffer args;
    outputBuffer[0] = loadWithWeight(gTexture, args);
//CHECK:                            ^ use of uninitialized variable
//CHECK:                            ^ use of uninitialized variable 'args'
}

cbuffer Settings
{
    uint useArgs;
};

SampleArgs makeArgs()
{
    SampleArgs args;
    args.texture = gTexture;
    args.scale = float4(2);
    return args;
}

float4 loadArgs(SampleArgs args)
{
    return args.texture.Load(int3(0)) * args.scale;
}

// Only useArgs != 0 initializes args, but both paths pass it to loadArgs.
[shader("compute")]
[numthreads(1, 1, 1)]
void passStructWrittenOnOnePath()
{
    SampleArgs args;
    if (useArgs != 0)
        args = makeArgs();
    outputBuffer[0] = loadArgs(args);
//CHECK:                      ^ possible use of uninitialized variable
//CHECK:                      ^ variable 'args' may be uninitialized on some paths; it is only conditionally assigned
}
