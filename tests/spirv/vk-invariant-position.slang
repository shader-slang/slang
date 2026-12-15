// `[vk::invariant]` on a position output must emit the SPIR-V `Invariant` decoration
// on the `BuiltIn Position` variable.
//TEST:SIMPLE(filecheck=FIELD): -target spirv-asm -entry fieldMain -stage vertex
//TEST:SIMPLE(filecheck=PARAM): -target spirv-asm -entry paramMain -stage vertex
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
