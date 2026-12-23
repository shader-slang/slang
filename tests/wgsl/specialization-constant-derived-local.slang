//TEST:SIMPLE(filecheck=WGSL): -target wgsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=NOCONST): -target wgsl -stage compute -entry computeMain
// There is no wgsl-spirv-asm (Tint) row: the slang-tint build that CI fetches (slang-tint-0)
// predates override-expressions and rejects them, which current Tint accepts.

// A specialization constant is emitted as a WGSL `override`, and an expression that reads one is
// an override-expression, which a WGSL `const` initializer cannot hold. A function-scope value
// computed from a specialization constant is therefore bound with `var`. Each of the four locals
// below spells that differently: `asfloat(kBits)` is an IR bit cast, `uint2(kBits, 1u)` a
// MakeVector over the override, `float((1u << kBits) - 1u)` a conversion of the hoisted
// spec-const-rate chain `(1u << kBits) - 1u`, and `float(kGrid)` a scalar conversion. Each value is
// read twice so that it is bound to a name instead of being folded into a single use; the name's
// declaration is what NOCONST and the `var` checks inspect.

// NOCONST: result code = 0
// NOCONST-NOT: const {{.*}}kBits
// NOCONST-NOT: const {{.*}}kGrid

[vk::constant_id(0)]
// 0x3F800000 makes `asfloat(kBits)` exactly 1.0f. The lanes here are compile-only (TEST:SIMPLE),
// so the `1u << kBits` in the shift-derived shape is never executed with this default, which
// would overflow the shift count.
const uint kBits = 0x3F800000u;

[vk::constant_id(1)]
const uint kGrid = 3u;

RWStructuredBuffer<float> outputBuffer;
RWStructuredBuffer<uint2> vectorBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float b = asfloat(kBits);
    outputBuffer[tid.x] = b;
    outputBuffer[tid.x + 1] = b * 2.0;

    uint2 v = uint2(kBits, 1u);
    vectorBuffer[tid.x] = v;
    vectorBuffer[tid.x + 1] = v + tid.xy;

    float levels = float((1u << kBits) - 1u);
    outputBuffer[tid.x + 2] = levels;
    outputBuffer[tid.x + 3] = levels + 1.0;

    float f = float(kGrid);
    outputBuffer[tid.x + 4] = f * float(tid.x + 1u);
    outputBuffer[tid.x + 5] = f + float(tid.x + 1u);
}

// WGSL: override kBits_{{[0-9]+}} : u32
// WGSL: override kGrid_{{[0-9]+}} : u32
// WGSL: var {{.*}} : f32 = {{.*}}bitcast<f32>({{.*}}kBits
// WGSL: var {{.*}} : vec2<u32> = vec2<u32>(kBits
// WGSL: var levels_{{[0-9]+}} : f32 = {{.*}}kBits_{{[0-9]+}}
// WGSL: var f_{{[0-9]+}} : f32 = f32(kGrid_{{[0-9]+}});
