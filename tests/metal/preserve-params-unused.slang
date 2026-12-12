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
