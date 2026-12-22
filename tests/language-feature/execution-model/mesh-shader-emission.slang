// Mesh shader entry point emission.
//
// Mesh shaders write to two output arrays — one for vertices, one for
// primitives — and call SetMeshOutputCounts(numVertices, numPrimitives)
// to declare the produced topology. Each per-vertex / per-primitive
// output array must be `out` and sized at compile time per the diagnostic
// tests in tests/diagnostics/execution-model/mesh-output-*.

// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: : error : error X3506: unrecognized compiler target 'ms_5_1'
//TEST:SIMPLE(filecheck=CHECK_HLSL,no-downstream-validation): -target hlsl -stage mesh -entry meshMain
//TEST:SIMPLE(filecheck=CHECK_SPIRV): -target spirv-asm -stage mesh -entry meshMain -emit-spirv-directly
// Compile the emitted HLSL through DXC: the pre-fix doubled `out` is invalid HLSL
// that DXC rejects, so a successful dxil compile is itself a regression check.
//TEST:SIMPLE(filecheck=CHECK_DXIL): -target dxil-assembly -stage mesh -entry meshMain -profile sm_6_6

struct MeshVertex
{
    float4 pos : SV_Position;
    float3 color : COLOR;
};

struct MeshPrim
{
    uint primId : SV_PrimitiveID;
};

[shader("mesh")]
[OutputTopology("triangle")]
[numthreads(3, 1, 1)]
void meshMain(
    uint tid : SV_DispatchThreadID,
    out indices uint3 triangles[1],
    out vertices MeshVertex verts[3],
    out primitives MeshPrim prims[1])
{
    SetMeshOutputCounts(3, 1);
    if (tid < 3)
    {
        verts[tid].pos = float4(float(tid), 0.0, 0.0, 1.0);
        verts[tid].color = float3(float(tid), 1.0, 0.0);
    }
    if (tid == 0)
    {
        triangles[0] = uint3(0, 1, 2);
        prims[0].primId = 42;
    }
}

// HLSL: keeps the explicit attributes and output declarations. Each mesh-output
// qualifier must be emitted exactly once — never dropped, never doubled as
// `out indices out` (regression for shader-slang/slang#11543).
// CHECK_HLSL-DAG: outputtopology("triangle")
// CHECK_HLSL-DAG: numthreads(3, 1, 1)
// CHECK_HLSL-DAG: out indices {{[A-Za-z_0-9]+}} triangles
// CHECK_HLSL-DAG: out vertices {{[A-Za-z_0-9]+}} verts
// CHECK_HLSL-DAG: out primitives {{[A-Za-z_0-9]+}} prims
// CHECK_HLSL-NOT: indices out
// CHECK_HLSL-NOT: vertices out
// CHECK_HLSL-NOT: primitives out
// CHECK_HLSL-DAG: SetMeshOutputCounts

// SPIRV: emits MeshEXT execution mode + the per-vertex / per-primitive
// BuiltIn decorations. Slang lowers the output arrays through the
// VK_EXT_mesh_shader extension.
// CHECK_SPIRV-DAG: MeshEXT
// CHECK_SPIRV-DAG: ExecutionMode {{.*}} OutputVertices
// CHECK_SPIRV-DAG: ExecutionMode {{.*}} OutputPrimitivesEXT
// CHECK_SPIRV-DAG: ExecutionMode {{.*}} OutputTrianglesEXT
// CHECK_SPIRV-DAG: BuiltIn Position
// CHECK_SPIRV-DAG: BuiltIn PrimitiveTriangleIndicesEXT
// CHECK_SPIRV-DAG: OpSetMeshOutputsEXT

// DXIL: DXC accepts the emitted HLSL (the mesh entry compiles to DXIL).
// CHECK_DXIL: call void @dx.op.setMeshOutputCounts
// CHECK_DXIL: @dx.op.emitIndices
