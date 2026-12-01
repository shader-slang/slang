//TEST:SIMPLE(filecheck=WITH_UV): -target wgsl -stage fragment -entry withUVEntry
//TEST:SIMPLE(filecheck=WITHOUT_UV): -target wgsl -stage fragment -entry withoutUVEntry

// A property getter returning `Optional<T>` is the source of the boolean
// discriminant that `if(let)` branches on, so it is force-inlined like a
// setter; the specialized constant `hasValue` must reach the branch site for
// the branch to fold away. If it survives, Tint's composite-value uniformity
// analysis taints the whole `Optional` struct from the varying entry
// parameter and rejects `textureSample` under the branch.

interface IOptionalInterface
{
    property Optional<float2> uv;
};

struct ConditionalFragInput<bool bUv> : IOptionalInterface
{
    Conditional<float2, bUv> _uv;

    property Optional<float2> uv
    {
        get { return _uv; }
    }
}

Texture2D texture01;
SamplerState sampler;

[shader("fragment")]
float4 fragmentMain<T : IOptionalInterface>(T input) : SV_Target
{
    if (let uv = input.uv)
    {
        return texture01.Sample(sampler, uv);
    }
    return float4(0);
}

[shader("fragment")]
float4 withUVEntry(ConditionalFragInput<true> input) : SV_Target
{
    return fragmentMain<ConditionalFragInput<true>>(input);
}

[shader("fragment")]
float4 withoutUVEntry(ConditionalFragInput<false> input) : SV_Target
{
    return fragmentMain<ConditionalFragInput<false>>(input);
}

// The `bUv=true` specialization calls `textureSample` with the field
// directly, with no `hasValue` branch left around it.
// WITH_UV: fn fragmentMain_0( input_0 : ConditionalFragInput_0) -> vec4<f32>
// WITH_UV-NOT: hasValue
// WITH_UV: return (textureSample((texture01_0), (sampler_0), (input_0._uv_0)));
// WITH_UV-NOT: hasValue

// The `bUv=false` specialization has no value to sample with, so no
// `textureSample` and no branch are emitted at all.
// WITHOUT_UV: fn fragmentMain_0() -> vec4<f32>
// WITHOUT_UV-NOT: textureSample
// WITHOUT_UV-NOT: hasValue
