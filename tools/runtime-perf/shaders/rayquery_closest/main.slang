// Scene v1: 32x32 cells, opaque triangles at z=2 then z=1.
RaytracingAccelerationStructure scene;
StructuredBuffer<float4> rayOrigins;
RWStructuredBuffer<float4> outputData;
uniform uint count;
uniform uint dispatchWidth;

RayDesc makeRay(uint i)
{
    RayDesc ray;
    ray.Origin = rayOrigins[i].xyz;
    ray.Direction = float3(0, 0, 1);
    ray.TMin = 0.001;
    ray.TMax = rayOrigins[i].w;
    return ray;
}

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    RayQuery<RAY_FLAG_FORCE_OPAQUE> query;
    query.TraceRayInline(scene, RAY_FLAG_NONE, 255, makeRay(i));
    while (query.Proceed()) {}
    outputData[i] = query.CommittedStatus() == COMMITTED_TRIANGLE_HIT ? float4(query.CommittedRayT(), float(query.CommittedPrimitiveIndex()), query.CommittedTriangleBarycentrics()) : float4(-1);
}
