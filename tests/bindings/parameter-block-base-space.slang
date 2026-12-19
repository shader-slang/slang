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

// Config E (base 1 with an unbounded array wrapped in a struct): whole spaces
// from unbounded arrays are not floored — they are the declarations the
// reserved range exists for — so the struct keeps its legacy space while the
// blocks move above the base. No default space is needed here, so the
// informational warning must not fire either.
//TEST:SIMPLE(filecheck=CHECK_UNBOUNDED): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 1 -DWITH_UNBOUNDED

// Config F (explicit `-parameter-block-base-space 0`): an explicit zero must
// reproduce the legacy layout exactly, like omitting the option.
//TEST:SIMPLE(filecheck=CHECK_EXPLICIT0): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 0

// Config G (base 1, globals but no ParameterBlock): the informational warning
// fires only when a floored ParameterBlock allocation actually exists, so this
// layout — the option's no-op case — must stay silent.
//TEST:SIMPLE(filecheck=CHECK_NOBLOCK): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 1 -DNO_BLOCKS -DWITH_GLOBALS

// Config H (base 1 with a direct global unbounded array): the direct spelling
// is not floored either — it keeps exactly the spaces it occupies without the
// option (here space 3, after the default space its infinite count demands
// and the two blocks). The informational warning fires here: the array's
// infinite count demands a default space (a pre-existing quirk), and blocks
// are floored, so both sides of the interaction exist.
//TEST:SIMPLE(filecheck=CHECK_DIRECT): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 1 -DWITH_DIRECT_UNBOUNDED

// Config I (base 2, nested blocks): a struct holding two ParameterBlocks
// consumes a contiguous two-space run, and the floored allocation keeps it
// contiguous above the base (2 and 3) with the top-level block after it.
//TEST:SIMPLE(filecheck=CHECK_NESTED): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 2 -DWITH_NESTED

// Config J (base 2, block inside a constant buffer's struct element): the
// parameter-group recursion classifies it block-shaped, so its whole space
// floors too.
//TEST:SIMPLE(filecheck=CHECK_CB_STRUCT): -target hlsl -profile ps_6_0 -entry main -parameter-block-base-space 2 -DWITH_CB_STRUCT

// Space 0 is the default in HLSL emission, so a space-0 register carries no `, spaceN`.
// CHECK: pb0_t_0 : register(t0);
// CHECK: pb0_s_0 : register(s0);
// CHECK: pb1_t_0 : register(t0, space1);
// CHECK: pb1_s_0 : register(s0, space1);

// CHECK_EXPLICIT0: pb0_t_0 : register(t0);
// CHECK_EXPLICIT0: pb0_s_0 : register(s0);
// CHECK_EXPLICIT0: pb1_t_0 : register(t0, space1);
// CHECK_EXPLICIT0: pb1_s_0 : register(s0, space1);

// A CHECK-NOT ahead of the first positive CHECK guards from the start of the
// output; diagnostics print before the emitted code, so these NOTs pin the
// warning's absence.
// CHECK_BASE-NOT: warning{{.*}}39038
// CHECK_BASE: pb0_t_0 : register(t0, space1);
// CHECK_BASE: pb0_s_0 : register(s0, space1);
// CHECK_BASE: pb1_t_0 : register(t0, space2);
// CHECK_BASE: pb1_s_0 : register(s0, space2);

// CHECK_BASE2-NOT: warning{{.*}}39038
// CHECK_BASE2: pb0_t_0 : register(t0, space2);
// CHECK_BASE2: pb0_s_0 : register(s0, space2);
// CHECK_BASE2: pb1_t_0 : register(t0, space3);
// CHECK_BASE2: pb1_s_0 : register(s0, space3);

// CHECK_GLOBALS: warning{{.*}}39038
// The register lines use -DAG because their emission order relative to the
// synthesized `$Globals` cbuffer is not part of this option's contract.
// CHECK_GLOBALS-DAG: pb0_t_0 : register(t0, space1);
// CHECK_GLOBALS-DAG: pb0_s_0 : register(s0, space1);
// CHECK_GLOBALS-DAG: pb1_t_0 : register(t0, space2);
// CHECK_GLOBALS-DAG: pb1_s_0 : register(s0, space2);
// CHECK_GLOBALS-DAG: cbuffer{{.*}}: register(b0)

// CHECK_UNBOUNDED-NOT: warning{{.*}}39038
// The register lines use -DAG: their emission order relative to each other is
// not part of this option's contract.
// CHECK_UNBOUNDED-DAG: gMats_tex_0{{.*}}: register(t0);
// CHECK_UNBOUNDED-DAG: pb0_t_0 : register(t0, space1);
// CHECK_UNBOUNDED-DAG: pb0_s_0 : register(s0, space1);
// CHECK_UNBOUNDED-DAG: pb1_t_0 : register(t0, space2);
// CHECK_UNBOUNDED-DAG: pb1_s_0 : register(s0, space2);

// CHECK_NOBLOCK-NOT: warning{{.*}}39038
// CHECK_NOBLOCK: cbuffer{{.*}}: register(b0)

// CHECK_DIRECT: warning{{.*}}39038
// CHECK_DIRECT-DAG: gTex{{.*}}: register(t0, space3);
// CHECK_DIRECT-DAG: pb0_t_0 : register(t0, space1);
// CHECK_DIRECT-DAG: pb0_s_0 : register(s0, space1);
// CHECK_DIRECT-DAG: pb1_t_0 : register(t0, space2);
// CHECK_DIRECT-DAG: pb1_s_0 : register(s0, space2);

// CHECK_NESTED-NOT: warning{{.*}}39038
// CHECK_NESTED: pb0_t_0 : register(t0, space2);
// CHECK_NESTED: pb1_t_0 : register(t0, space3);
// CHECK_NESTED: gOuter_pb1_a_0 : register(t0, space4);
// CHECK_NESTED: gOuter_pb2_a_0 : register(t0, space5);
// CHECK_NESTED: pbTop_a_0 : register(t0, space6);

// CHECK_CB_STRUCT-NOT: warning{{.*}}39038
// CHECK_CB_STRUCT: pb0_t_0 : register(t0, space2);
// CHECK_CB_STRUCT: pb1_t_0 : register(t0, space3);
// CHECK_CB_STRUCT: gCBStruct_pb_a_0 : register(t0, space4);

struct S
{
    Texture2D t;
    SamplerState s;
};

struct Inner
{
    Texture2D a;
};

#ifndef NO_BLOCKS
ParameterBlock<S> pb0;
ParameterBlock<S> pb1;
#endif

#ifdef WITH_GLOBALS
uniform float4 gTint;
#endif

#ifdef WITH_UNBOUNDED
struct Material
{
    Texture2D tex[];
};
Material gMats;
#endif

#ifdef WITH_DIRECT_UNBOUNDED
Texture2D gTex[];
#endif

#ifdef WITH_NESTED
struct Outer
{
    ParameterBlock<Inner> pb1;
    ParameterBlock<Inner> pb2;
};
Outer gOuter;
ParameterBlock<Inner> pbTop;
#endif

#ifdef WITH_CB_STRUCT
struct StructWithPB
{
    ParameterBlock<Inner> pb;
};
ConstantBuffer<StructWithPB> gCBStruct;
#endif

float4 main(float v : V) : SV_Target
{
    float4 result = 0;
#ifndef NO_BLOCKS
    result += pb0.t.Sample(pb0.s, float2(0.5)) + pb1.t.Sample(pb1.s, float2(0.5));
#endif
#ifdef WITH_GLOBALS
    result += gTint;
#endif
#ifdef WITH_UNBOUNDED
    result += gMats.tex[0].Load(int3(0, 0, 0));
#endif
#ifdef WITH_DIRECT_UNBOUNDED
    result += gTex[0].Load(int3(0, 0, 0));
#endif
#ifdef WITH_NESTED
    result += gOuter.pb1.a.Load(int3(0, 0, 0)) + gOuter.pb2.a.Load(int3(0, 0, 0)) +
              pbTop.a.Load(int3(0, 0, 0));
#endif
#ifdef WITH_CB_STRUCT
    result += gCBStruct.pb.a.Load(int3(0, 0, 0));
#endif
    return result;
}
