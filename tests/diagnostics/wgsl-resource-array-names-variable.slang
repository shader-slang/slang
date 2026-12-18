// Issue #15282: E56105 (array of resource types not supported in WGSL) names the
// variable it is about, so a shader with several resource arrays, or one whose
// array was split out of a struct and has no source location, says which one.

//TEST:SIMPLE(diag=CHECK):-target wgsl -entry main -stage compute

struct S
{
    StructuredBuffer<float> b;
    float k;
};

struct T
{
    StructuredBuffer<float> c[2];
};

uniform StructuredBuffer<float> bufs[4];
//CHECK:                        ^^^^ array of resource types not supported in WGSL: 'bufs'
//CHECK:                        ^^^^ 'bufs' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
uniform S arr[2];
uniform T t;
//CHECK:  ^ array of resource types not supported in WGSL: 't.c'
//CHECK:  ^ 't.c' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
RWStructuredBuffer<float> o;

[numthreads(1, 1, 1)]
void main(uint3 tid: SV_DispatchThreadID)
{
    o[0] = bufs[0][0] + bufs[3][0] + arr[tid.x].b[0] * arr[0].k + t.c[0][0] + t.c[1][0];
}

//CHECK: array of resource types not supported in WGSL: 'globalParams.arr.b'
//CHECK: 'globalParams.arr.b' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
