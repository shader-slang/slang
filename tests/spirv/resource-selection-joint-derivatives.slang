//TEST:SIMPLE(filecheck=WARNING): -target spirv-asm -stage fragment -entry directSample -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=WARNING): -target spirv-asm -stage fragment -entry throughCall -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=SILENT): -target spirv-asm -stage fragment -entry directSample -Wno-56020 -validate-ir -validate-ir-detailed

// Branching around an implicit-derivative operation is reported once per original operation,
// whether the resources it uses were chosen separately or together. `directSample` samples a texture
// and a sampler that one `if` assigned; `throughCall` passes two such pairs to one call whose body
// samples with implicit derivatives. Each has one operation that moves into the two arms of one
// branch, and each must produce exactly one warning. The count does not depend on how many
// copies the operation gets, so these checks also pass before resources could share a choice.
// WARNING-NOT: warning[E56021]
// WARNING: warning[E56020]: resource selection introduces conditional execution
// WARNING-NOT: warning[E56020]
// WARNING-NOT: warning[E56021]
// SILENT-NOT: warning[E56020]
// SILENT-NOT: warning[E56021]

Texture2D<float4> mossColor;
Texture2D<float4> sandColor;
SamplerState mossSampler;
SamplerState sandSampler;
cbuffer Settings
{
    uint variant;
};

float4 sampleTwoPairs(
    Texture2D<float4> first,
    SamplerState firstSampler,
    Texture2D<float4> second,
    SamplerState secondSampler,
    float2 uv)
{
    return first.Sample(firstSampler, uv) + second.Sample(secondSampler, uv * 2);
}

float4 directSample(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    if (variant != 0)
    {
        color = mossColor;
        sampler = mossSampler;
    }
    else
    {
        color = sandColor;
        sampler = sandSampler;
    }
    return color.Sample(sampler, uv);
}

float4 throughCall(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> first;
    SamplerState firstSampler;
    Texture2D<float4> second;
    SamplerState secondSampler;
    if (variant != 0)
    {
        first = mossColor;
        firstSampler = mossSampler;
        second = sandColor;
        secondSampler = sandSampler;
    }
    else
    {
        first = sandColor;
        firstSampler = sandSampler;
        second = mossColor;
        secondSampler = mossSampler;
    }
    return sampleTwoPairs(first, firstSampler, second, secondSampler, uv);
}
