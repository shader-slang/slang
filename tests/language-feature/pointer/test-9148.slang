// Passing the address of a structured-buffer element to a pointer parameter is rejected when
// the element's type requires layout conversion in the buffer: the array member gets a
// different storage layout inside the buffer than the natural layout the pointer context
// expects, so the compiler cannot lower the access. The compiler used to abort with an
// internal-error assertion here (shader-slang/slang#9148); the pass-level diagnostic reports
// it for the __getAddress entry path (pinned by test-9148-get-address.slang).
//
// The `&` entry path now errors earlier still: the unary `&` operator is removed from the
// language and reports its own error before lowering runs, at the address-of expression
// rather than at the callee's access. The reported location here is the operator's own
// token because the failure is in taking the address, not in using it.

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
//CHECK: ^ the address-of operator '&' is not supported
//CHECK: ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead (function-local addresses are supported on CPU/CUDA targets only).
}
