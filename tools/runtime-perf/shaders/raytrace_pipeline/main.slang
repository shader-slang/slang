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

struct Payload { float4 result; };
[shader("raygeneration")]
void rayGenMain()
{
    uint3 tid = DispatchRaysIndex();
    uint i = tid.x + tid.y * dispatchWidth;
    if (i >= count) return;
    Payload payload;
    payload.result = float4(-99);
    TraceRay(scene, RAY_FLAG_FORCE_OPAQUE, 255, 0, 1, 0, makeRay(i), payload);
    outputData[i] = payload.result;
}
[shader("closesthit")]
void closestHitMain(inout Payload payload, BuiltInTriangleIntersectionAttributes attributes)
{
    payload.result = float4(RayTCurrent(), float(PrimitiveIndex()), attributes.barycentrics);
}
[shader("miss")]
void missMain(inout Payload payload)
{
    payload.result = float4(-1);
}
