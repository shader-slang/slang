//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly
//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly -O3

// Test that forwarding an `inout` parameter to another `[noinline]` function keeps both
// function boundaries in direct SPIR-V. The SPIR-V legalization used to force-inline the
// callee only because the argument is a by-reference parameter, silently dropping `[noinline]`.

// A two-field aggregate forwarded by `inout` through two consecutive `[noinline]` calls.
struct S
{
    uint a;
    uint b;
};

// CHECK: %caller = OpFunction {{.*}} DontInline
// CHECK: OpFunctionCall %void %callee
// CHECK: %callee = OpFunction {{.*}} DontInline
[noinline]
void callee(inout S s)
{
    s.a = s.a + s.b;
}

[noinline]
void caller(inout S s)
{
    callee(s);
}

RWStructuredBuffer<uint> buf;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    S s;
    s.a = buf[0];
    s.b = buf[1];
    caller(s);
    buf[2] = s.a;
}
