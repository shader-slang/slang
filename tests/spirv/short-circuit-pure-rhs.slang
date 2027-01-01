//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// A short-circuit operator whose right operand is a pure scalar value computation lowers to a
// single logical `and`/`or`, and a scalar `?:` with pure arms lowers to `select`, even at -O0.
// Then no branch diamonds are emitted for them. An operand that reads memory or can trap
// (division here) must stay guarded behind the branch.

RWStructuredBuffer<uint> buf;

// CHECK: OpLogicalAnd
// CHECK: OpLogicalOr
// CHECK: OpSelect
// CHECK: OpUDiv
// CHECK-NOT: OpLogicalAnd
[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    uint a = buf[0];
    uint b = buf[1];
    uint r = 0;

    if (a > 0u && b > 0u)
        r = 1u;

    if ((a + b) > 0u && (a < b || a == b))
        r += 4u;

    r += (a > b) ? a : b;

    if (b != 0u && a / b > 1u)
        r += 2u;

    buf[2] = r;
}
