// Passing the address of a structured-buffer element to a pointer parameter is rejected when
// the element's type requires layout conversion in the buffer: the array member gets a
// different storage layout inside the buffer than the natural layout the pointer context
// expects, so the compiler cannot lower the access. The compiler used to abort with an
// internal-error assertion here (shader-slang/slang#9148); it must report a proper error that
// points at the user code instead.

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
    test(&buf[0]);
//CHECK: error: cannot take the address of a buffer element whose type requires layout conversion
}
