//  TODO(#9675): Re-enable once the SPIRV-Tools ADCE pass is restored.
//  DISABLED: SPIRV-Tools ADCE pass is temporarily disabled (see #9675).
//  This test requires ADCE for SPIRV optimization to produce expected output.
//DISABLE_TEST:SIMPLE(filecheck=CHECK_SPIRV): -target spirv -entry entry_mesh
// TODO(#15027): Remove `no-downstream-validation` when #15027 is fixed.
// A helper function writes the mesh indices, and it comes before `layout(triangles) out;`.
//TEST:SIMPLE(filecheck=CHECK_GLSL,no-downstream-validation): -target glsl -entry entry_mesh
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: : error : error X3506: unrecognized compiler target 'ms_5_1'
//TEST:SIMPLE(filecheck=CHECK_HLSL,no-downstream-validation): -target hlsl -entry entry_mesh

// BorrowInOut/E54005 coverage for write-only mesh output reads lives in
// tests/diagnostics/mesh-shader-output-read.slang. This test covers mesh-output
// parameter emission for GLSL/HLSL.

//CHECK_SPIRV: OpEntryPoint
//CHECK_GLSL: perprimitiveEXT
//CHECK_GLSL: void main()
//CHECK_HLSL: void entry_mesh(
//CHECK_HLSL: out indices uint3
//CHECK_HLSL: out vertices
//CHECK_HLSL: out primitives

const static float2 positions[3] = {
    float2(0.0, -0.5),
    float2(0.5, 0.5),
    float2(-0.5, 0.5)
};

interface VertexI
{
    [mutating]
    func set_pos(float4 v);
}

interface PrimitiveI
{
    [mutating]
    func set_tint(float3 v);
}

struct Vertex : VertexI
{
    float4 pos : SV_Position;
    [mutating]
    func set_pos(float4 v) { pos = v; }
};

struct Primitive : PrimitiveI
{
    [[vk::location(0)]] nointerpolation float3 tint;
    [mutating]
    func set_tint(float3 v) { tint = v; }
}

const static uint MAX_VERTS = 3;
const static uint MAX_PRIMS = 1;

void mesh_fn<V : VertexI, P : PrimitiveI>(
    in uint tig,
    OutputIndices<uint3, MAX_PRIMS> triangles,
    OutputVertices<V, MAX_VERTS> verts,
    OutputPrimitives<P, MAX_PRIMS> primitives)
{
    const uint numVertices = 3;
    const uint numPrimitives = 1;
    SetMeshOutputCounts(numVertices, numPrimitives);

    if (tig < numVertices) {
        V v;
        if (V is Vertex)
        {
            Vertex v2 = reinterpret<Vertex>(v);
            v2.pos = float4(positions[tig], 0, 1);
            v = reinterpret<V>(v2);
        }
        verts[tig] = v;
    }

    if (tig < numPrimitives) {
        triangles[tig] = uint3(0, 1, 2);
        P p;
        p.set_tint(float3(1, 0, 0));
        primitives[tig] = p;
    }
}

[outputtopology("triangle")]
[numthreads(3, 1, 1)]
[shader("mesh")]
void entry_mesh(
    in uint tig: SV_GroupIndex,
    OutputIndices<uint3, MAX_PRIMS> triangles,
    OutputVertices<Vertex, MAX_VERTS> verts,
    OutputPrimitives<Primitive, MAX_PRIMS> primitives)
{
    mesh_fn(tig, triangles, verts, primitives);
}

struct FragmentOut
{
    [[vk::location(0)]] float3 color;
};

[shader("fragment")]
FragmentOut entry_fragment(in Vertex vertex, in Primitive prim)
{
    FragmentOut frag_out;
    frag_out.color = prim.tint;
    return frag_out;
}
