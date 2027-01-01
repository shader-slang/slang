//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// A field read on an initialized struct value is a pure scalar value computation. A short-circuit
// operator with such a read on its right lowers to a single logical and at -O0 instead of a
// branch diamond, both for a local struct initialized by its declaration and for a struct passed
// by reference with `inout`.

// Holds the initialized Boolean field used to test ordinary struct-field reads.
struct Flags
{
    bool enabled;
};

// CHECK: %main = OpFunction
// CHECK: OpLogicalAnd
// CHECK: %helper = OpFunction
// CHECK: OpLogicalAnd
RWStructuredBuffer<uint> buf;

[noinline]
void helper(bool a, inout Flags f)
{
    if (a && f.enabled)
        buf[2] = 1u;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    bool a = buf[0] != 0u;
    Flags f = { buf[1] != 0u };
    if (a && f.enabled)
        buf[2] = 1u;
    helper(a, f);
}
