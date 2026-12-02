// Regression for #5892: at `-profile ps_4_0` targeting HLSL, a plain
// (non-multisampled) `Texture2D.Load` used to emit a spurious
// `warning[E41012]: profile implicitly upgraded ... 'sm_4_1'`, even though the
// D3D docs list `Load` (all non-MS texture object types, including `Buffer`) at
// shader model 4.0 (vs_4_0/ps_4_0/gs_4_0).
//
// The readonly non-MS `Load` overloads on `_Texture` and the readonly
// `Buffer<T>.Load`/subscript members in source/slang/hlsl.meta.slang carried a
// static `[require(..., texture_sm_4_1)]`, where `texture_sm_4_1` aliases
// `sm_4_1_version`. For the HLSL target that atom is the `sm_4_1` profile, so
// the entry point's inferred capability set exceeds the requested `ps_4_0` and
// the AST-level check in `ProfileImplicitlyUpgraded` warns E41012. Switching
// those members to `texture_sm_4_0` (= `sm_4_0_version`) lowers only the HLSL
// floor (and the CUDA floor to the same `texture_sm_4_0` used by
// `SampleLevel`/`SampleGrad`); both version atoms contain the same
// `_GLSL_150`, so the GLSL `texelFetch` floor is unchanged.
//
// The multisample `Load(location, sampleIndex)` keeps the 4.1 floor on purpose:
// the same D3D docs table lists the multisample `Load` at SM 4.1, so the
// `MS_LOAD` case below must keep warning at `ps_4_0`.

// Plain Load: no implicit profile upgrade to sm_4_1 anymore, and the
// `.Load` call is still emitted.
//TEST:SIMPLE(filecheck=LOAD): -target hlsl -stage pixel -entry psMain -profile ps_4_0
// LOAD-NOT: warning[E41012]
// LOAD: .Load(int3

// The offset overload takes the same path.
//TEST:SIMPLE(filecheck=LOAD_OFFSET): -target hlsl -stage pixel -entry psMainOffset -profile ps_4_0
// LOAD_OFFSET-NOT: warning[E41012]
// LOAD_OFFSET: .Load(int3

// Typed Buffer Load: also SM 4.0 per the docs (the readonly Buffer members
// forward to `.Load` on every target).
//TEST:SIMPLE(filecheck=BUFFER_LOAD): -target hlsl -stage pixel -entry psBufMain -profile ps_4_0
// BUFFER_LOAD-NOT: warning[E41012]
// BUFFER_LOAD: .Load(int(0

// The readonly Buffer subscript getter forwards to `.Load` on every target
// and shares Load's SM 4.0 floor.
//TEST:SIMPLE(filecheck=BUFFER_SUBSCRIPT): -target hlsl -stage pixel -entry psBufSubMain -profile ps_4_0
// BUFFER_SUBSCRIPT-NOT: warning[E41012]
// BUFFER_SUBSCRIPT: .Load(int(0

// Multisample Load stays SM 4.1: at ps_4_0 the upgrade warning must still fire.
//TEST:SIMPLE(filecheck=MS_LOAD): -target hlsl -stage pixel -entry psMSMain -profile ps_4_0
// MS_LOAD: warning[E41012]

Texture2D<float4> image;
Texture2DMS<float4, 4> msImage;
Buffer<float4> buf;

[shader("pixel")]
float4 psMain(float4 position: SV_Position) : SV_Target
{
    return image.Load(int3(0, 0, 0));
}

[shader("pixel")]
float4 psMainOffset(float4 position: SV_Position) : SV_Target
{
    return image.Load(int3(0, 0, 0), int2(1, 1));
}

[shader("pixel")]
float4 psBufMain(float4 position: SV_Position) : SV_Target
{
    return buf.Load(0);
}

[shader("pixel")]
float4 psBufSubMain(float4 position: SV_Position) : SV_Target
{
    return buf[0];
}

[shader("pixel")]
float4 psMSMain(float4 position: SV_Position) : SV_Target
{
    return msImage.Load(int2(0, 0), 0);
}
