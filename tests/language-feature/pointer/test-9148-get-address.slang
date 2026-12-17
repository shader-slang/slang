// The same address-of-buffer-element rejection as test-9148.slang, entered through
// `__getAddress` instead of the `&` operator: the lowering path is shared, so both forms
// must produce the same clean error instead of an internal compiler error
// (shader-slang/slang#9148).

//TEST:SIMPLE(diag=CHECK): -target spirv -entry main -stage compute

struct Foo
{
    uint64_t vals[64];
};

RWStructuredBuffer<Foo> buf;

uint64_t test(Foo* f)
{
    return f.vals[0];
}

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    test(__getAddress(buf[0]));
//CHECK: error: cannot take the address of a buffer element whose type requires layout conversion
}
