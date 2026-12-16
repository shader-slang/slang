// `[vk::invariant]` on a position output must emit the SPIR-V `Invariant` decoration
// on the `BuiltIn Position` variable.
//TEST:SIMPLE(filecheck=FIELD): -target spirv-asm -entry fieldMain -stage vertex
//TEST:SIMPLE(filecheck=PARAM): -target spirv-asm -entry paramMain -stage vertex
//TEST:SIMPLE(filecheck=NESTED): -target spirv-asm -entry nestedMain -stage vertex -O2 -fvk-use-scalar-layout
//TEST:SIMPLE(filecheck=NONE): -target spirv-asm -entry plainMain -stage vertex

struct VOut
{
    [vk::invariant] float4 pos : SV_Position;
};

struct VPlain
{
    float4 pos : SV_Position;
};

//FIELD: OpDecorate %[[POS:[A-Za-z0-9_]+]] BuiltIn Position
//FIELD: OpDecorate %[[POS]] Invariant
[shader("vertex")]
VOut fieldMain(float3 p : POSITION)
{
    VOut o;
    o.pos = float4(p, 1);
    return o;
}

//PARAM: Invariant
[shader("vertex")]
void paramMain(float3 p : POSITION, [vk::invariant] out float4 pos : SV_Position)
{
    pos = float4(p, 1);
}

//NONE-NOT: Invariant
[shader("vertex")]
VPlain plainMain(float3 p : POSITION)
{
    VPlain o;
    o.pos = float4(p, 1);
    return o;
}

// The decoration must survive type legalization of a nested output struct, and buffer
// legalization of the resources that feed the position.
struct Inner
{
    [vk::invariant] float4 pos : SV_Position;
    [vk::invariant] float3 color : COLOR0;
}
struct Outer
{
    float3 normal : NORMAL;
    Inner inner;
}

cbuffer Params { float4x4 viewProj; }
StructuredBuffer<float4> offsets;

//NESTED-DAG: OpDecorate %gl_Position Invariant
//NESTED-DAG: OpDecorate %entryPointParam_nestedMain_inner_color Invariant
[shader("vertex")]
Outer nestedMain(float3 p : POSITION, uint id : SV_VertexID)
{
    Outer o;
    o.normal = p;
    o.inner.pos = mul(viewProj, float4(p, 1)) + offsets[id];
    o.inner.color = p;
    return o;
}
