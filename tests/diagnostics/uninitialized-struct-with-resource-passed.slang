// Check that passing a never-written struct that holds a texture to a function compiles to DXIL and
// to SPIR-V with only the uninitialized-variable warnings. In the first entry point the function
// replaces the texture before it uses it; in the second the texture is in the element type of a
// `ConstantBuffer` field that the function does not use; in the third the struct is written on only
// one path before a function samples its texture, and the compiler resolves that texture to the
// one written on that path.
//
// The front end reports the uninitialized-variable warning for every function in the module,
// whichever entry point is compiled, so every run expects all of them.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passStruct -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passStruct -stage compute -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passStructWithConstantBuffer -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passStructWithConstantBuffer -stage compute -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target dxil -profile cs_6_0 -entry passStructWrittenOnOnePath -Wno-31106 -Wno-31107
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry passStructWrittenOnOnePath -stage compute -Wno-31106 -Wno-31107

Texture2D<float4> gTexture;
RWStructuredBuffer<float4> outputBuffer;

// Exercise a direct texture field alongside ordinary data passed to a callee.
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

// Leave the parameter group unused while the callee replaces the ordinary weight.
// Its element type contains a texture, so recursive resource containment is exercised too.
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
