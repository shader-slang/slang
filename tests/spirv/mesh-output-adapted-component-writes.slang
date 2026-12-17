//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry meshMain -stage mesh
//TEST:SIMPLE(filecheck=GLSL): -target glsl -entry meshMain -stage mesh

// A float3 mesh SV_Position maps to the float4 gl_Position built-in. Check which lanes
// change for scalar, swizzled, and dynamically indexed writes.

struct Vertex
{
    float3 position : SV_Position;
    float3 color : COLOR;
};

// CHECK: OpEntryPoint MeshEXT
// CHECK: [[X:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_float {{%[A-Za-z0-9_]+}} %{{u?int}}_0
// CHECK-NEXT: OpStore [[X]] %float_5
// CHECK: [[P1:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_v4float %gl_Position
// CHECK-NEXT: [[Y:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_float [[P1]] %{{u?int}}_1
// CHECK-NEXT: OpStore [[Y]] %float_6
// CHECK-NEXT: [[X1:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_float [[P1]] %{{u?int}}_0
// CHECK-NEXT: OpStore [[X1]] %float_7
// CHECK: [[C:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_v3float %vertices_color
// CHECK-NEXT: [[CY:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_float [[C]] %{{u?int}}_1
// CHECK-NEXT: OpStore [[CY]] %float_8

// GLSL-DAG: gl_MeshVerticesEXT[{{.*}}].gl_Position[0] = 5.0;
// GLSL-DAG: gl_MeshVerticesEXT[{{.*}}].gl_Position[1] = 6.0;
// GLSL-DAG: gl_MeshVerticesEXT[{{.*}}].gl_Position[0] = 7.0;
// GLSL-DAG: vertices_color{{.*}}[1] = 8.0;
// GLSL-DAG: gl_MeshVerticesEXT[{{.*}}].gl_Position[{{.*}} % 3U] = 9.0;

// CHECK: [[INDEX:%[A-Za-z0-9_]+]] = OpUMod %uint {{%[A-Za-z0-9_]+}} %uint_3
// CHECK: [[P2:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_v4float %gl_Position
// CHECK-NEXT: [[DYNAMIC:%[A-Za-z0-9_]+]] = OpAccessChain %_ptr_Output_float [[P2]] [[INDEX]]
// CHECK-NEXT: OpStore [[DYNAMIC]] %float_9

[shader("mesh")]
[outputtopology("triangle")]
[numthreads(3, 1, 1)]
void meshMain(
    uint vertexIndex : SV_GroupThreadID,
    out OutputVertices<Vertex, 3> vertices,
    out OutputIndices<uint3, 1> triangles)
{
    SetMeshOutputCounts(3, 1);
    vertices[vertexIndex].position = float3(float(vertexIndex), 0, 0);
    vertices[vertexIndex].color = float3(1, 2, 3);
    vertices[vertexIndex].position.x = 5;
    vertices[vertexIndex].position.yx = float2(6, 7);
    vertices[vertexIndex].color.y = 8;
    vertices[vertexIndex].position[vertexIndex % 3] = 9;
    if (vertexIndex == 0)
        triangles[0] = uint3(0, 1, 2);
}
