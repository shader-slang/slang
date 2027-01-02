//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// A groupshared variable can be written by other invocations, so reading it or a field of a
// groupshared struct in a short-circuit operand must keep the branch rather than add a data race
// through eager evaluation.

// Provides a struct field in `groupshared` storage to check that field reads from shared memory
// stay guarded.
struct SharedFlags
{
    bool enabled;
    bool padding;
};

groupshared uint sharedValue;
groupshared SharedFlags sharedFlags;

RWStructuredBuffer<uint> buf;

// CHECK: %main = OpFunction
// CHECK-NOT: OpLogicalOr
// CHECK-NOT: OpLogicalAnd
[shader("compute")]
[numthreads(2, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    if (tid.x == 1u)
        sharedValue = 1u;

    bool fromScalar = tid.x == 0u || sharedValue != 0u;
    bool fromField = tid.x == 0u || sharedFlags.enabled;

    buf[0] = 0u;
    if (fromScalar)
        buf[0] += 1u;
    if (fromField)
        buf[0] += 2u;
}
