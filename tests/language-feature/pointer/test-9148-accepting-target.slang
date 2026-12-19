// Targets whose buffer layout rule matches the natural layout accept the same
// address-of that SPIR-V rejects (shader-slang/slang#9148): the lowering pass sees one
// config for both the buffer element and the pointer pointee, so no wrapper keys
// diverge and nothing requires layout conversion. Pin the accepting side so a guard
// that misfires beyond the Khronos policies is caught; the SPIR-V tests pin the
// rejecting side. The address is taken with `__getAddress` because the unary `&`
// operator is removed from the language and reports its own error before lowering.

//TEST:SIMPLE(filecheck=CHECK): -target cpp -entry computeMain -stage compute

//CHECK-NOT: error:
//CHECK: struct Foo_0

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
void computeMain()
{
    test(__getAddress(buf[0]));
}
