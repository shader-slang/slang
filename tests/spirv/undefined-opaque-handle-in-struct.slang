// Undefined resource fields follow the plain-local behavior after type legalization.
// Exercise nested arguments, replaced handles, parameter groups, conditional writes,
// and Poison whose resource uses disappear before emission, at default optimization and -O0.

//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry readOrdinaryField -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry readOrdinaryField -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry passToCalleeThatReplacesHandles -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry passToCalleeThatReplacesHandles -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry sampleFieldOnTakenPath -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry sampleFieldOnTakenPath -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry passNestedToCallee -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry passNestedToCallee -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry readFieldBesideConstantBuffer -stage compute -validate-ir -Wno-41016 -Wno-31106 -Wno-31107
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry readFieldBesideConstantBuffer -stage compute -validate-ir -Wno-41016 -Wno-31106 -Wno-31107 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry sampleThroughConstantBufferOnTakenPath -stage compute -validate-ir -Wno-41016 -Wno-31106 -Wno-31107
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry sampleThroughConstantBufferOnTakenPath -stage compute -validate-ir -Wno-41016 -Wno-31106 -Wno-31107 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry sampleZeroLengthArrayElementOnTakenPath -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry sampleZeroLengthArrayElementOnTakenPath -stage compute -validate-ir -Wno-41016 -O0
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry passStructWrittenOnOnePath -stage compute -validate-ir -Wno-41016
//TEST:SIMPLE(filecheck=CHECK):-target spirv -entry passStructWrittenOnOnePath -stage compute -validate-ir -Wno-41016 -O0

// CHECK-DAG: %[[IMG:[A-Za-z0-9_]+]] = OpTypeImage %float 2D 2 0 0 1
// CHECK-DAG: %[[SMP:[A-Za-z0-9_]+]] = OpTypeSampler
// CHECK-NOT: OpUndef %[[IMG]]
// CHECK-NOT: OpUndef %[[SMP]]

Texture2D<float4> gTexture;
SamplerState gSampler;
RWStructuredBuffer<float4> outputBuffer;

cbuffer Settings
{
    uint useArgs;
};

// Resource splitting separates the texture and sampler from the ordinary scale field.
struct SampleArgs
{
    Texture2D<float4> texture;
    SamplerState samplerState;
    float4 scale;
};

[numthreads(1, 1, 1)]
void readOrdinaryField()
{
    SampleArgs args;
    outputBuffer[0] = args.scale + gTexture.SampleLevel(gSampler, float2(0), 0);
}

// The callee replaces both handles in its copy of args before sampling.
// It reads the original scale only when useArgs is nonzero.
float4 sampleWithArgs(Texture2D<float4> t, SamplerState s, SampleArgs args)
{
    float4 scale = float4(1);
    if (useArgs != 0)
        scale = args.scale;

    SampleArgs copy = args;
    copy.texture = t;
    copy.samplerState = s;
    return scale * copy.texture.SampleLevel(copy.samplerState, float2(0), 0);
}

[numthreads(1, 1, 1)]
void passToCalleeThatReplacesHandles()
{
    SampleArgs args;
    outputBuffer[0] = sampleWithArgs(gTexture, gSampler, args);
}

// If useArgs != 0, a sample from the undefined texture field replaces the sample from gTexture.
[numthreads(1, 1, 1)]
void sampleFieldOnTakenPath()
{
    SampleArgs args;
    float4 r = gTexture.SampleLevel(gSampler, float2(0), 0);
    if (useArgs != 0)
        r = args.texture.SampleLevel(args.samplerState, float2(0), 0);
    outputBuffer[0] = r;
}

// The [noinline] helper receives both sampling handles through the nested SampleArgs field.
struct OuterArgs
{
    SampleArgs inner;
    float2 uv;
};

// Sample the nested handles at outer.uv when useArgs != 0; otherwise sample gTexture at zero.
// The conditional branch exercises undefined arguments in this compile-only test.
[noinline]
float4 sampleNested(OuterArgs outer)
{
    if (useArgs != 0)
        return outer.inner.texture.SampleLevel(outer.inner.samplerState, outer.uv, 0);
    return gTexture.SampleLevel(gSampler, float2(0), 0);
}

[numthreads(1, 1, 1)]
void passNestedToCallee()
{
    OuterArgs outer;
    outputBuffer[0] = sampleNested(outer);
}

// Resource splitting moves the texture out of the constant buffer and leaves scale inside.
struct TextureAndScale
{
    Texture2D<float4> texture;
    float4 scale;
};

// getWeight can read the outer weight without touching the buffer or its extracted texture.
struct ArgsWithConstantBuffer
{
    ConstantBuffer<TextureAndScale> constants;
    float4 weight;
};

float4 getWeight(ArgsWithConstantBuffer args)
{
    return args.weight;
}

[numthreads(1, 1, 1)]
void readFieldBesideConstantBuffer()
{
    ArgsWithConstantBuffer args;
    outputBuffer[0] = getWeight(args) + gTexture.SampleLevel(gSampler, float2(0), 0);
}

// The shader samples gTexture first, then the texture in the undefined buffer if useArgs != 0.
[numthreads(1, 1, 1)]
void sampleThroughConstantBufferOnTakenPath()
{
    ArgsWithConstantBuffer args;
    float4 r = gTexture.SampleLevel(gSampler, float2(0), 0);
    if (useArgs != 0)
        r = args.constants.texture.SampleLevel(gSampler, float2(0), 0);
    outputBuffer[0] = r;
}

cbuffer Indices
{
    uint argsIndex;
};

// When useArgs != 0, the shader replaces the gTexture sample with one from a zero-length array.
// Indexing that array produces poison, so this compile-only test exercises access cleanup.
[numthreads(1, 1, 1)]
void sampleZeroLengthArrayElementOnTakenPath()
{
    SampleArgs noArgs[0];
    float4 r = gTexture.SampleLevel(gSampler, float2(0), 0);
    if (useArgs != 0)
        r = noArgs[argsIndex].texture.SampleLevel(noArgs[argsIndex].samplerState, float2(0), 0);
    outputBuffer[0] = r;
}

// Return the bound texture and sampler with scale float4(2).
SampleArgs makeArgs()
{
    SampleArgs args;
    args.texture = gTexture;
    args.samplerState = gSampler;
    args.scale = float4(2);
    return args;
}

// Sample the supplied texture and sampler at zero and multiply by args.scale.
float4 sampleArgs(SampleArgs args)
{
    return args.texture.SampleLevel(args.samplerState, float2(0), 0) * args.scale;
}

// Only the useArgs != 0 path initializes args. Both paths pass it to sampleArgs.
// This compile-only test exercises the merge of bound and undefined handles.
[numthreads(1, 1, 1)]
void passStructWrittenOnOnePath()
{
    SampleArgs args;
    if (useArgs != 0)
        args = makeArgs();
    outputBuffer[0] = sampleArgs(args);
}
