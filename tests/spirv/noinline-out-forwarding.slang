//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// Forwarding an `out` parameter to another `[noinline]` function keeps both function
// boundaries, like forwarding an `inout` parameter.

struct S
{
    uint a;
    uint b;
};

RWStructuredBuffer<S> buf;

[noinline]
void callee(out S s)
{
    s.a = 1u;
    s.b = 2u;
}

// CHECK: %caller = OpFunction {{.*}} DontInline
// CHECK: OpFunctionCall %void %callee
// CHECK: %callee = OpFunction {{.*}} DontInline
[noinline]
void caller(out S s)
{
    callee(s);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    S s;
    caller(s);
    buf[0] = s;
}
