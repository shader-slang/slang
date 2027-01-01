//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// An implicit builtin scalar conversion (here `uint` to `bool`) has no side effects, so a
// short-circuit operator over converted scalar variables still lowers to one logical op.

RWStructuredBuffer<uint> buf;

// CHECK: OpLogicalAnd
// CHECK: OpLogicalOr
[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    uint a = buf[0];
    uint b = buf[1];
    uint r = 0u;

    if (a && b)
        r = 1u;
    if (a == 0u || b)
        r = 2u;

    buf[2] = r;
}
