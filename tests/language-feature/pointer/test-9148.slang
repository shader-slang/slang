// Passing the address of a structured-buffer element to a pointer parameter is rejected when
// the element's type requires layout conversion in the buffer: the array member gets a
// different storage layout inside the buffer than the natural layout the pointer context
// expects, so the compiler cannot lower the access. The compiler used to abort with an
// internal-error assertion here (shader-slang/slang#9148); it must report a proper error that
// points at the user code instead.
//
// The error points at the access expression inside the callee, not at `&buf[0]` in main:
// the mismatch is only detectable after the call-site cast has been pushed into the
// specialized callee, so the access is the expression that cannot be lowered and the
// address-of location is no longer available.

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
    test(&buf[0]);
}
