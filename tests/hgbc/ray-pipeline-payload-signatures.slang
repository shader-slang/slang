//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target hgbc

// Closest-hit shaders take the ray payload and the triangle's hit attributes, and miss shaders take
// the payload; registering a shader with a different native signature is rejected.

import slang.pipeline_rt;

[raypayload]
struct Payload
{
    float4 color : read(caller) : write(caller, closesthit, miss);
};

[shader("closesthit")]
void hitWithoutAttributes(inout Payload payload)
{}

[shader("miss")]
void missWithoutPayload()
{}

[shader("miss")]
float4 missReturningValue(inout Payload payload)
{
    return payload.color;
}

[host]
void main()
{
    let pipeline = makeRaytracingPipeline(1);
    __setRayHitShader(pipeline, 0, 0, hitWithoutAttributes)();
    __setRayMiss(pipeline, 0, missWithoutPayload)();
    __setRayMiss(pipeline, 0, missReturningValue)();
}

// CHECK: closest-hit shader entry point is missing its native payload or attributes
// CHECK: miss shader entry point is missing its native payload or attributes
// CHECK: miss shader entry point must return void
