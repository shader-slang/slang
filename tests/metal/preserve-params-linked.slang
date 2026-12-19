//TEST:SIMPLE(filecheck=LINKED): -target metal -preserve-params -no-mangle -entry pixelMain -stage fragment -entry vertexMain -stage vertex -O2
//TEST:SIMPLE(filecheck=VERTEX): -target metal -preserve-params -no-mangle -entry vertexMain -stage vertex -O2
//TEST:SIMPLE(filecheck=PIXEL): -target metal -preserve-params -no-mangle -entry pixelMain -stage fragment -O2

// Both entry points must retain the constant-buffer binding.
// LINKED: buffer(0)
// LINKED: buffer(0)
// VERTEX: vertexMain(
// VERTEX: buffer(0)
// PIXEL: pixelMain(
// PIXEL: buffer(0)

cbuffer ShaderParams : register(b0)
{
    float4 tint;
};

struct Varyings
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

Varyings vertexMain(float4 pos : POSITION)
{
    Varyings result;
    result.position = pos;
    result.uv = pos.xy * tint.xy;
    return result;
}

float4 pixelMain(Varyings input) : SV_TARGET
{
    return float4(input.uv, tint.zw);
}
