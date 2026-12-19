// This file pins the front-end half of the #9148 story: the unary `&` operator is
// removed from the language, so the former `&buf[0]` entry path reports the
// operator error (E30026) at the address-of expression, before any lowering runs.
// The pass-level half — the storage-layout diagnostic for taking a buffer
// element's address through `__getAddress` — is pinned by the sibling
// test-9148-get-address.slang; the buffer element and callee body below mirror that
// sibling's scenario, so the two files stay structurally parallel.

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
//CHECK: ^ The '&' operator for taking addresses is not supported; use __getAddress() to take an address instead. Taking the address of function-local storage is supported on CPU/CUDA targets only; addresses of globals and mutable buffer elements work on all pointer-capable targets.
}
