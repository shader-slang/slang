//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// An atomic through a forwarded groupshared struct must stay on the original destination. An
// atomic on a field of the forwarded parameter keeps the old inlining rule (the field address
// would otherwise be copied into a Function temporary), while a whole forwarded parameter keeps
// its `[noinline]` boundary and still validates.

struct S
{
    uint a;
    uint b;
};

groupshared S g;

[noinline]
void addField(inout uint x)
{
    InterlockedAdd(x, 1);
}

[noinline]
void addWhole(inout S s)
{
    InterlockedAdd(s.a, 1);
}

[noinline]
void outer(inout S s)
{
    addField(s.a);
    addWhole(s);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    outer(g);
}

// CHECK: %outer = OpFunction {{.*}} DontInline
// CHECK: OpAtomicIAdd
// CHECK: OpFunctionCall %void %addWhole
// CHECK: %addWhole = OpFunction {{.*}} DontInline
// CHECK: OpAtomicIAdd
