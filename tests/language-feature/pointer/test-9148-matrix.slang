// A matrix member is the same unsupported construct as an array member
// (shader-slang/slang#9148): the callee's own rewriting round decomposes `f.m[0][0]`
// addressing into wrapper field addresses, so pushing the call-site cast into the
// specialized callee reports the same clean error instead of the internal compiler
// error this shape used to hit (an assertion in IRBuilder::emitFieldAddress). The
// synthesized wrapper field addresses carry the user's location, so the error points
// at the matrix access. The address is taken with `__getAddress` because the unary `&`
// operator is removed from the language and reports its own error before lowering.

//TEST:SIMPLE(diag=CHECK): -target spirv -entry main -stage compute

struct Foo
{
    float4x4 m;
};

RWStructuredBuffer<Foo> buf;

float test(Foo* f)
{
    return f.m[0][0];
//CHECK:      ^ cannot take the address of a buffer element whose storage layout differs from its natural layout
//CHECK:      ^ The storage layout of this buffer element's type differs from its natural layout (for example because it contains an array or matrix member), so the element cannot be accessed through a pointer. Access the element by indexing the buffer directly instead. The reported location is the access that cannot be lowered, not the address-of that produced the pointer.
}

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    test(__getAddress(buf[0]));
}
