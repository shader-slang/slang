// Feature test for #14732: `-parameter-block-base-space <N>` reserves [0, N) for
// non-ParameterBlock use and floors the whole register spaces that are
// auto-allocated for `ParameterBlock` parameters at N.
//
// Config A (no flag) pins the legacy layout: the two blocks take the first
// free spaces (0 and 1).
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -profile ps_6_0 -entry main

// Config B (base 1, standalone): the blocks move to spaces 1 and 2; space 0
// stays free for the host to use (e.g. for a bindless descriptor heap).
//TEST:SIMPLE(filecheck=CHECK_BASE): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 1

// Config C (base 2, standalone): a contiguous [0, 2) reservation moves the
// blocks to spaces 2 and 3.
//TEST:SIMPLE(filecheck=CHECK_BASE2): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 2

// Config D (base 1 with `$Globals` present): `$Globals` keeps its default
// allocation (b0 in space 0) per the option's design, and the compiler emits
// an informational warning to say so; the blocks are floored at space 1.
//TEST:SIMPLE(filecheck=CHECK_GLOBALS): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 1 -DWITH_GLOBALS

// Space 0 is the default in HLSL emission, so a space-0 register carries no `, spaceN`.
// CHECK: pb0_t_0 : register(t0);
// CHECK: pb0_s_0 : register(s0);
// CHECK: pb1_t_0 : register(t0, space1);
// CHECK: pb1_s_0 : register(s0, space1);

// CHECK_BASE: pb0_t_0 : register(t0, space1);
// CHECK_BASE: pb0_s_0 : register(s0, space1);
// CHECK_BASE: pb1_t_0 : register(t0, space2);
// CHECK_BASE: pb1_s_0 : register(s0, space2);

// CHECK_BASE2: pb0_t_0 : register(t0, space2);
// CHECK_BASE2: pb0_s_0 : register(s0, space2);
// CHECK_BASE2: pb1_t_0 : register(t0, space3);
// CHECK_BASE2: pb1_s_0 : register(s0, space3);

// CHECK_GLOBALS: warning{{.*}}39034
// CHECK_GLOBALS: pb0_t_0 : register(t0, space1);
// CHECK_GLOBALS: pb0_s_0 : register(s0, space1);
// CHECK_GLOBALS: pb1_t_0 : register(t0, space2);
// CHECK_GLOBALS: pb1_s_0 : register(s0, space2);
// CHECK_GLOBALS: cbuffer{{.*}}: register(b0)

struct S
{
    Texture2D t;
    SamplerState s;
};

ParameterBlock<S> pb0;
ParameterBlock<S> pb1;

#ifdef WITH_GLOBALS
uniform float4 gTint;
#endif

float4 main(float v : V) : SV_Target
{
    float4 result = pb0.t.Sample(pb0.s, float2(0.5)) + pb1.t.Sample(pb1.s, float2(0.5));
#ifdef WITH_GLOBALS
    result += gTint;
#endif
    return result;
}
