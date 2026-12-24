//TEST:SIMPLE(filecheck=CHECK): -target metal -capability metallib_4_0 -entry meshMain -stage mesh
//TEST:SIMPLE(filecheck=METALLIB): -target metallib -capability metallib_4_0 -entry meshMain -stage mesh

// Mesh entry points take the same required_threads_per_threadgroup path as compute, and
// SV_GroupIndex reads the native thread_index_in_threadgroup.

[vk::constant_id(0)]
const int kSizeX = 3;

struct Vertex
{
    float4 pos : SV_Position;
};

// CHECK-NOT: {{\[\[}}required_threads_per_threadgroup
// CHECK: {{\[\[}}mesh{{\]\]}}
// CHECK-SAME: {{\[\[}}thread_index_in_threadgroup{{\]\]}}
// METALLIB: @meshMain
[outputtopology("triangle")]
[numthreads(kSizeX, 1, 1)]
void meshMain(in uint tig: SV_GroupIndex, OutputVertices<Vertex, 3> verts, OutputIndices<uint3, 1> triangles)
{
    SetMeshOutputCounts(3, 1);
    if (tig < 3)
        verts[tig] = { float4(float(tig), 0.0, 0.0, 1.0) };
    if (tig == 0)
        triangles[0] = uint3(0, 1, 2);
}
