//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// A raw `__ref` parameter addresses memory through a reference, so a read of it in a
// short-circuit operand stays behind the branch rather than becoming an eager read.

RWStructuredBuffer<uint> buf;

// CHECK: %main = OpFunction
// CHECK-NOT: OpLogicalAnd
void helper(bool a, __ref bool x)
{
    if (a && x)
        buf[0] = 1u;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    bool x = buf[1] != 0u;
    helper(buf[0] != 0u, x);
}
