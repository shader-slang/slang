// Test for issue #14757: a fragment derivative (ddx/ddy/fwidth) must not raise the module to
// SPIR-V 1.4 when `-profile spirv_1_3` is requested. The `fragmentprocessing` requirement lists
// one alternative per stage; its NV-compute-derivatives alternative spans the
// raytracing/compute/mesh stages, and the raytracing and mesh members imply `_spirv_1_4`, so an
// entry point must take its version only from its own stage's alternatives, not from stages it
// is not compiled for.

// A fragment entry point that uses ddx/ddy/fwidth stays at the requested SPIR-V 1.3.
//TEST:SIMPLE(filecheck=SPIRV13): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMain
//SPIRV13: ; Version: 1.3
//SPIRV13-NOT: ; Version: 1.4

// The same shader as a binary SPIR-V module, so CI's SLANG_RUN_SPIRV_VALIDATION=1 runs spirv-val
// against the real 1.3 module.
//TEST:SIMPLE(filecheck=SPIRV13): -target spirv -emit-spirv-directly -profile spirv_1_3 -entry fsMain

// ddx_fine still warns that the profile is implicitly upgraded (derivative control is an
// extension, not part of spirv_1_3) ...
//TEST:SIMPLE(filecheck=FINEWARN): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainFine
//FINEWARN: E41012

// ... but the upgrade stays an extension requirement: the module version must remain 1.3.
//TEST:SIMPLE(filecheck=FINE13): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainFine
//FINE13: ; Version: 1.3

// ddx_coarse behaves like ddx_fine.
//TEST:SIMPLE(filecheck=COARSEWARN): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainCoarse
//COARSEWARN: E41012
//TEST:SIMPLE(filecheck=COARSE13): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainCoarse
//COARSE13: ; Version: 1.3

// A fragment entry point without derivatives stays at the requested version.
//TEST:SIMPLE(filecheck=NONE13): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainNone
//NONE13: ; Version: 1.3

// Without an explicit -profile, derivatives must not hold the default version back: the module
// stays at the default 1.5.
//TEST:SIMPLE(filecheck=DEFAULT15): -target spirv-asm -emit-spirv-directly -entry fsMain
//DEFAULT15: ; Version: 1.5

// A callee that explicitly requires spirv_1_5 is a stage-agnostic raise: it still warns that the
// profile is implicitly upgraded and still emits a 1.5 module.
//TEST:SIMPLE(filecheck=REQ15WARN): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainReq15
//REQ15WARN: E41012
//TEST:SIMPLE(filecheck=REQ15): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry fsMainReq15
//REQ15: ; Version: 1.5

// A compute entry point using ddx takes its version only from its own stage's alternative: with
// the NV compute-derivatives capability enabled, the module stays at the requested 1.3 — the
// raytracing/mesh alternatives of the same requirement must not raise it.
//TEST:SIMPLE(filecheck=COMP13): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry csMain -stage compute -capability GL_NV_compute_shader_derivatives
//COMP13: ; Version: 1.3
//COMP13-NOT: ; Version: 1.4

// A mesh entry point using derivatives legitimately needs 1.4 from its own stage's alternative
// (mesh implies SPV_EXT_mesh_shader): the stage projection must not lower it back to the
// requested 1.3 — and the raise must be reported, not silent.
//TEST:SIMPLE(filecheck=MESH14WARN): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry meshMain -stage mesh
//MESH14WARN: E41012
//TEST:SIMPLE(filecheck=MESH14): -target spirv-asm -emit-spirv-directly -profile spirv_1_3 -entry meshMain -stage mesh
//MESH14: ; Version: 1.4

[shader("fragment")]
float4 fsMain(float4 pos : SV_Position) : SV_Target
{
    float d = pos.x - 3.0;
    return float4(ddx(d), ddy(d), fwidth(d), 1);
}

[shader("fragment")]
float4 fsMainFine(float4 pos : SV_Position) : SV_Target
{
    float d = pos.x - 3.0;
    return float4(ddx_fine(d), 0, 0, 1);
}

[shader("fragment")]
float4 fsMainCoarse(float4 pos : SV_Position) : SV_Target
{
    float d = pos.x - 3.0;
    return float4(ddx_coarse(d), 0, 0, 1);
}

[shader("fragment")]
float4 fsMainNone(float4 pos : SV_Position) : SV_Target
{
    return float4(pos.x, 0, 0, 1);
}

[require(spirv, spirv_1_5)]
float needsSpirv15(float x)
{
    return x * 2.0;
}

[shader("fragment")]
float4 fsMainReq15(float4 pos : SV_Position) : SV_Target
{
    return float4(needsSpirv15(pos.x), 0, 0, 1);
}

RWStructuredBuffer<float> outBuf;

[shader("compute")]
[numthreads(8, 8, 1)]
void csMain(uint3 tid : SV_DispatchThreadID)
{
    outBuf[0] = ddx(float(tid.x));
}

struct Vertex
{
    float4 pos : SV_Position;
};

[outputtopology("triangle")]
[numthreads(4, 1, 1)]
[shader("mesh")]
void meshMain(
    uint3 tid : SV_DispatchThreadID,
    OutputVertices<Vertex, 3> verts,
    OutputIndices<uint3, 1> triangles)
{
    float d = ddx(float(tid.x));
    SetMeshOutputCounts(3, 1);
    verts[tid.x % 3] = { float4(d, 0, 0, 1) };
    triangles[0] = uint3(0, 1, 2);
}
