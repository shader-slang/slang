//TEST:SIMPLE(filecheck=BUFFER): -target metal -preserve-params -entry main -stage fragment -O2
//TEST:SIMPLE(filecheck=TEXTURE): -target metal -preserve-params -entry main -stage fragment -O2
//TEST:SIMPLE(filecheck=SAMPLER): -target metal -preserve-params -entry main -stage fragment -O2

// A parameter need not be referenced by the body to retain its binding.
// BUFFER: buffer(0)
// TEXTURE: texture(0)
// SAMPLER: sampler(0)

cbuffer UnusedParams : register(b0)
{
    float4 unusedTint;
};
Texture2D<float4> unusedTexture : register(t0);
SamplerState unusedSampler : register(s0);

float4 main() : SV_TARGET
{
    return float4(1.0, 0.0, 0.0, 1.0);
}
