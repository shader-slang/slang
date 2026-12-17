// full-name.slang
//
// Type objects in the JSON reflection output carry a "fullName" field, taken from
// `TypeReflection::getFullName()`, so generic instantiations and resource types are
// distinguishable: `Wrapper<float3x3>` and `Wrapper<uint>` no longer both reflect as
// `"name": "Wrapper"`, and a `Texture2D<float4>` parameter gets a type name at all.
// The struct base `name` field stays, for consumers of the older output shape.

//TEST:REFLECTION(filecheck=CHECK):-target hlsl -profile sm_5_0 -entry main -stage compute -no-codegen

struct Wrapper<T> { T value; };

[shader("compute")]
[numthreads(1, 1, 1)]
void main(
    RWStructuredBuffer<Wrapper<float3x3>> p_wrapped,
    Texture2D<float4> p_sampled,
    uniform Wrapper<uint> p_data)
{
    p_wrapped[0].value = float3x3(p_sampled.Load(int3(0)).x + p_data.value);
}

//CHECK: "version": "1.2"

//CHECK: "name": "p_wrapped"
//CHECK: "fullName": "RWStructuredBuffer<Wrapper<matrix<float,3,3>>, DefaultDataLayout>"
//CHECK: "fullName": "Wrapper<matrix<float,3,3>>"
//CHECK: "name": "Wrapper"
//CHECK: "name": "p_sampled"
//CHECK: "fullName": "Texture2D<vector<float,4>>"
//CHECK: "name": "p_data"
//CHECK: "fullName": "Wrapper<uint>"
//CHECK: "name": "Wrapper"
