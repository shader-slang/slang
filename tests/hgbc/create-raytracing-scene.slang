//TEST:SIMPLE(filecheck=CHECK): -target hgbc -entry main

// Host code builds a triangle acceleration structure from vertex and index buffers.

import slang.pipeline_rt;

[noinline]
[host]
void keepScene(RaytracingAccelerationStructure scene)
{}

[host]
void main(StructuredBuffer<float3> vertices, StructuredBuffer<uint> indices)
{
    RaytracingAccelerationStructure scene = createRaytracingScene(3, vertices, 3, indices);
    keepScene(scene);
}

// CHECK-DAG: OpRaytracingAccelerationStructureType
// CHECK-DAG: OpCreateRaytracingScene IndexedTriangles Float3 UInt32
