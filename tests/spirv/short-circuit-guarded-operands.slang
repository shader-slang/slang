//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// Operands with side effects or that can trap keep the short-circuit branch: a buffer load,
// modulo, a shift, and a conditional whose arm can trap must not become `OpLogical*` or
// `OpSelect`.

RWStructuredBuffer<uint> buf;

static uint moduleCounter;

// CHECK: %main = OpFunction
// CHECK-NOT: OpLogicalAnd
// CHECK-NOT: OpLogicalOr
// CHECK-NOT: = OpSelect %
[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    uint a = buf[0];
    uint b = buf[1];
    float x = float(a);
    uint r = 0u;

    if (a > 0u && buf[2] != 0u)
        r = 1u;
    if (b != 0u && a % b > 0u)
        r = 2u;
    if (b < 32u && (a << b) > 0u)
        r = 3u;
    if (b != 0u && moduleCounter > 0u)
        r = 4u;
    if (b != 0u && x)
        r = 5u;
    moduleCounter = b;

    uint t = (b != 0u) ? (a / b) : 0u;
    uint cast = (b != 0u) ? 1u : uint(float(a));
    buf[3] = r + t + cast;
}
