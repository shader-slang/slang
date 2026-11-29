// A plain struct that only a helper function takes by value must not carry any
// entry-interface attribute: WGSL allows `@interpolate` only together with `@location`.
// Here the struct is the fragment entry parameter, so legalization hoists its fields
// out to the entry point, leaving the original struct as a plain helper-argument type.
//TEST:SIMPLE(filecheck=FS): -target wgsl -stage fragment -entry fsMain
// Validate the emitted WGSL through Tint (ignored where the downstream compiler is absent).
//TEST:SIMPLE(filecheck=SPV): -target wgsl-spirv-asm -stage fragment -entry fsMain

struct V
{
    float4 pos : SV_Position;
    nointerpolation uint id : ID;
};

float4 shade(V v) { return float4(float(v.id), 0, 0, 1); }

[shader("fragment")]
float4 fsMain(V v) : SV_Target { return shade(v); }

// SPV: OpEntryPoint

// The hoisted-from struct is a plain struct now: no attributes on any member.
// FS: struct V_0
// FS-NOT: @
// FS: pos_{{[0-9]+}} : vec4<f32>,
// FS-NOT: @
// FS: id_{{[0-9]+}} : u32,
// The entry point's synthesized input struct keeps the interpolation mode and location.
// FS: @interpolate(flat) @location(0) id_{{[0-9]+}} : u32
