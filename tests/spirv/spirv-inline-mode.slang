// `-spirv-inline <mode>` selects the inlining pass of the SPIR-V optimizer's presets (issue #14752).
// The default, `exhaustive`, inlines every call, so each call site gets its own copy of the callee.
// `opaque` inlines only calls that pass an image, a sampler or a sampled image, and `none` inlines
// nothing beyond what Slang inlines itself (`[ForceInline]`). The rest of the preset still runs.
//
// The shader has four helpers:
// - `sampleIt` takes a `SamplerState` parameter, so the opaque inliner inlines it;
// - `plain` and `shade` take only plain values, and `shade` calls `plain`;
// - `forced` is `[ForceInline]`, which Slang inlines in its IR before the SPIR-V optimizer runs.
//
// `-O1` is explicit because slang-test otherwise adds `-O0`, which has no preset.

// The default, and `exhaustive` spelled out: one function, no calls.
//TEST:SIMPLE(filecheck=EXHAUSTIVE): -target spirv-asm -entry computeMain -stage compute -O1
//TEST:SIMPLE(filecheck=EXHAUSTIVE): -target spirv-asm -entry computeMain -stage compute -O1 -spirv-inline exhaustive
//TEST:SIMPLE(filecheck=EXHAUSTIVE): -target spirv-asm -entry computeMain -stage compute -O2 -spirv-inline exhaustive

// `opaque`: `sampleIt` is inlined, the plain helpers stay functions.
//TEST:SIMPLE(filecheck=OPAQUE): -target spirv-asm -entry computeMain -stage compute -O1 -spirv-inline opaque

// `none`, at the default level and at the high level's preset: every helper but `forced` stays a
// function.
//TEST:SIMPLE(filecheck=NONE): -target spirv-asm -entry computeMain -stage compute -O1 -spirv-inline none
//TEST:SIMPLE(filecheck=NONE): -target spirv-asm -entry computeMain -stage compute -O3 -spirv-inline none

// `-spirv-inline` has no effect at `-O0`, which runs no optimizer passes.
//TEST:SIMPLE(filecheck=NONE_O0): -target spirv-asm -entry computeMain -stage compute -O0 -spirv-inline none

// An unknown mode is rejected.
//TEST:SIMPLE(filecheck=BAD,exit-code=1): -target spirv-asm -entry computeMain -stage compute -O1 -spirv-inline some

Texture2D gTex;
SamplerState gSamp;
RWStructuredBuffer<float4> gOut;

float4 sampleIt(SamplerState s, float2 uv)
{
    return gTex.SampleLevel(s, uv, 0);
}

float4 plain(float4 x)
{
    float k = 2.0;
    return x * (k * k + k);
}

float4 shade(float4 x)
{
    return plain(x) + plain(x.yzwx);
}

[ForceInline]
float4 forced(float4 x)
{
    return x.wzyx - 1.0;
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    float2 uv = float2(tid.xy);
    float4 r = sampleIt(gSamp, uv);
    r += shade(r) + shade(forced(r));
    gOut[tid.x] = forced(r);
}

// EXHAUSTIVE: OpEntryPoint
// EXHAUSTIVE-COUNT-1: = OpFunction{{ }}
// EXHAUSTIVE-NOT: = OpFunction{{ }}
// EXHAUSTIVE-NOT: OpFunctionCall

// `sampleIt` is inlined and removed, so it has no name; `plain` and `shade` are still called.
// OPAQUE: OpEntryPoint
// OPAQUE-NOT: OpName %sampleIt
// OPAQUE-NOT: OpName %forced
// OPAQUE: %computeMain = OpFunction
// OPAQUE-NOT: OpFunctionCall %v4float %sampleIt
// OPAQUE: OpFunctionCall %v4float %shade
// OPAQUE: %shade = OpFunction
// OPAQUE: OpFunctionCall %v4float %plain
// OPAQUE: %plain = OpFunction

// Every helper but `forced` is still called. The preset's other passes ran: the `OpCopyObject` that
// `sampleIt` has at `-O0` is gone.
// NONE: OpEntryPoint
// NONE-NOT: OpName %forced
// NONE: %computeMain = OpFunction
// NONE: OpFunctionCall %v4float %sampleIt
// NONE: OpFunctionCall %v4float %shade
// NONE: %sampleIt = OpFunction
// NONE-NOT: OpCopyObject
// NONE: %shade = OpFunction
// NONE: OpFunctionCall %v4float %plain
// NONE: %plain = OpFunction

// NONE_O0: %sampleIt = OpFunction
// NONE_O0: OpCopyObject

// BAD: unknown value for option '-spirv-inline'
