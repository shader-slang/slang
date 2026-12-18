// The same address-of-buffer-element rejection as test-9148.slang, entered through
// `__getAddress` instead of the `&` operator: the lowering path is shared, so both forms
// must produce the same clean error instead of an internal compiler error
// (shader-slang/slang#9148).
//
// Like test-9148.slang, the error points at the access expression inside the callee: the
// call-site cast is consumed by specialization, so the access is the expression that cannot
// be lowered and the address-of location is no longer available.

//TEST:SIMPLE(diag=CHECK): -target spirv -entry main -stage compute

struct Foo
{
    uint64_t vals[64];
};

RWStructuredBuffer<Foo> buf;

uint64_t test(Foo* f)
{
    return f.vals[0];
//CHECK:         ^ cannot take the address of a buffer element whose storage layout differs from its natural layout
//CHECK:         ^ The storage layout of this buffer element's type differs from its natural layout (for example because it contains an array or matrix member), so the element cannot be accessed through a pointer. Access the element by indexing the buffer directly instead. The reported location is the access that cannot be lowered, not the address-of that produced the pointer.
}

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    test(__getAddress(buf[0]));
}
