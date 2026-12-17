// A matrix member is the same unsupported construct as an array member
// (shader-slang/slang#9148): the callee's own rewriting round decomposes `f.m[0][0]`
// addressing into wrapper field addresses, so pushing the call-site cast into the
// specialized callee reports the same clean error instead of the internal compiler
// error this shape used to hit (an assertion at slang-ir.cpp:6044). The diagnostic
// carries no source location for this shape: the matrix decomposition is synthesized
// by the pass, so only the message is checked.

//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target spirv -entry main -stage compute

struct Foo
{
    float4x4 m;
};

RWStructuredBuffer<Foo> buf;

float test(Foo* f)
{
    return f.m[0][0];
}

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    test(&buf[0]);
}
//CHECK: cannot take the address of a buffer element whose type requires layout conversion
