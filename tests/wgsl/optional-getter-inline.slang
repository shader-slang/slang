//TEST:SIMPLE(filecheck=WITH_UV): -target wgsl -stage fragment -entry withUVEntry
//TEST:SIMPLE(filecheck=WITHOUT_UV): -target wgsl -stage fragment -entry withoutUVEntry
//TEST:SIMPLE(filecheck=PLAIN_GETTER): -target wgsl -stage fragment -entry plainGetterEntry
//TEST:SIMPLE(filecheck=WITH_UV_HLSL): -target hlsl -stage fragment -entry withUVEntry

// A property getter whose result type is `Optional<T>` is always force-inlined, so the
// constant discriminant of a `Conditional<T, true>` specialization reaches the `if(let)`
// branch site and the branch folds away — otherwise Tint's composite-value uniformity
// analysis taints the whole `Optional` struct from the varying entry parameter and
// rejects `textureSample` under the surviving branch. The `PLAIN_GETTER` entry pins the
// rule's boundary: a getter returning a plain (non-`Optional`) type stays a call.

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

struct PlainFragInput
{
    float3 tint;

    property float3 tintValue
    {
        get { return tint; }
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

[shader("fragment")]
float4 plainGetterEntry(PlainFragInput input) : SV_Target
{
    return float4(input.tintValue, 1);
}

// The `bUv=true` specialization calls `textureSample` with the field directly; anchored at
// the struct definition, the `NOT` checks cover the whole module from there to the end.
// WITH_UV: struct ConditionalFragInput_0
// WITH_UV-NOT: hasValue
// WITH_UV: fn fragmentMain_0( input_0 : ConditionalFragInput_0) -> vec4<f32>
// WITH_UV-NOT: hasValue
// WITH_UV: return (textureSample((texture01_0), (sampler_0), (input_0._uv_0)));
// WITH_UV-NOT: hasValue

// The `bUv=false` specialization has no value to sample with, so the whole module (the
// fragment body is the first thing emitted) carries neither a sample nor a branch.
// WITHOUT_UV: fn fragmentMain_0() -> vec4<f32>
// WITHOUT_UV-NOT: textureSample
// WITHOUT_UV-NOT: hasValue

// A non-`Optional` getter is not decorated, so its call survives: the getter's own
// function is emitted and the entry point calls it instead of reading the field inline.
// PLAIN_GETTER: fn PlainFragInput_tintValue_get_0( this_0 : PlainFragInput_0) -> vec3<f32>
// PLAIN_GETTER: PlainFragInput_tintValue_get_0(

// The auto-inlined getter folds on the HLSL target the same way: the sample reads the
// field directly with no branch around it.
// WITH_UV_HLSL: _uv
// WITH_UV_HLSL: Sample
// WITH_UV_HLSL-NOT: hasValue
