//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// Reading an `out` parameter before the callee writes it is uninitialized. A short-circuit
// operator or conditional whose unevaluated operand reads one must keep its branch instead of
// evaluating the read eagerly, which would pass an undefined value to the operation.

RWStructuredBuffer<uint> buf;

// CHECK: %helper = OpFunction
// CHECK: OpBranchConditional
// CHECK-NOT: OpLogicalOr
// CHECK-NOT: = OpSelect %
[noinline]
void helper(bool a, out bool x, out bool r)
{
    if (!a)
        x = false;
    bool fromOr = a || x;
    bool fromSelect = a ? true : x;
    r = fromOr && fromSelect;
    x = true;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    bool a = buf[0] != 0u;
    bool x;
    bool r;
    helper(a, x, r);
    buf[1] = 0u;
    if (r)
        buf[1] = 1u;
}
