// Two independent unsupported address-of sites must each produce their own error:
// the per-location deduplication in the lowering pass exists to collapse repeated
// reports of one access expression reached through several cast-push-through steps,
// not to merge distinct failure sites (shader-slang/slang#9148). The addresses are
// taken with `__getAddress` because the unary `&` operator is removed from the
// language and reports its own error before lowering.

//TEST:SIMPLE(diag=CHECK): -target spirv -entry main -stage compute

struct Foo
{
    uint64_t vals[64];
};

struct Bar
{
    uint32_t vals[8];
};

RWStructuredBuffer<Foo> buf1;
RWStructuredBuffer<Bar> buf2;

uint64_t readFoo(Foo* f)
{
    return f.vals[0];
//CHECK:         ^ cannot take the address of a buffer element whose storage layout differs from its natural layout
//CHECK:         ^ The storage layout of this buffer element's type differs from its natural layout (for example because it contains an array or matrix member), so the element cannot be accessed through a pointer. Access the element by indexing the buffer directly instead. The reported location is the access that cannot be lowered, not the address-of that produced the pointer.
}

uint32_t readBar(Bar* b)
{
    return b.vals[0];
//CHECK:         ^ cannot take the address of a buffer element whose storage layout differs from its natural layout
//CHECK:         ^ The storage layout of this buffer element's type differs from its natural layout (for example because it contains an array or matrix member), so the element cannot be accessed through a pointer. Access the element by indexing the buffer directly instead. The reported location is the access that cannot be lowered, not the address-of that produced the pointer.
}

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    readFoo(__getAddress(buf1[0]));
    readBar(__getAddress(buf2[0]));
}
