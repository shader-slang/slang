// Issue #15282: E56105 (array of resource types not supported in WGSL) names the
// variable it is about and points at it, including an array that type
// legalization split out of a struct held in the global uniform buffer.

//TEST:SIMPLE(diag=CHECK):-target wgsl -entry main -stage compute

// A resource next to uniform data: `arr` lands in the global uniform buffer, so its
// split-out buffer array is named through `globalParams`.
struct S
{
    StructuredBuffer<float> b;
    float k;
};

// Only a resource array: `t` needs no uniform buffer, so its split-out array keeps
// the plain `t.c` name.
struct T
{
    StructuredBuffer<float> c[2];
};

// Two resource arrays: both split-out arrays point at `u`, so only their names tell the two
// diagnostics apart, and both must be reported.
struct U
{
    StructuredBuffer<float> d[2];
    StructuredBuffer<float> e[2];
};

// A resource array two struct levels down: the caret stays on the outermost declaration `w`.
struct V
{
    StructuredBuffer<float> f[2];
};
struct W
{
    V v;
};

uniform StructuredBuffer<float> bufs[4];
//CHECK:                        ^^^^ array of resource types not supported in WGSL: 'bufs'
//CHECK:                        ^^^^ 'bufs' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
uniform S arr[2];
//CHECK:  ^^^ array of resource types not supported in WGSL: 'globalParams.arr.b'
//CHECK:  ^^^ 'globalParams.arr.b' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
uniform T t;
//CHECK:  ^ array of resource types not supported in WGSL: 't.c'
//CHECK:  ^ 't.c' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
uniform U u;
//CHECK:  ^ array of resource types not supported in WGSL: 'u.d'
//CHECK:  ^ 'u.d' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
//CHECK:  ^ array of resource types not supported in WGSL: 'u.e'
//CHECK:  ^ 'u.e' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
uniform W w;
//CHECK:  ^ array of resource types not supported in WGSL: 'w.v.f'
//CHECK:  ^ 'w.v.f' is an array of resource types (e.g., 'StructuredBuffer', 'RWStructuredBuffer', 'ByteAddressBuffer'), which WGSL does not support.
RWStructuredBuffer<float> o;

[numthreads(1, 1, 1)]
void main(uint3 tid: SV_DispatchThreadID)
{
    o[0] = bufs[0][0] + bufs[3][0] + arr[tid.x].b[0] * arr[0].k + t.c[0][0] + t.c[1][0]
           + u.d[0][0] + u.e[1][0] + w.v.f[1][0];
}
