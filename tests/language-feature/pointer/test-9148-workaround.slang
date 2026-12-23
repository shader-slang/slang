// The error reported for test-9148.slang tells users to access the element by
// indexing the buffer directly. Pin that the suggested form compiles cleanly for the
// same element type whose address cannot be taken.
//
// A precision test that a scalar-only field read through the pointer parameter stays
// legal is deliberately absent: that shape trips a pre-existing debug-only
// address-space assertion in the SPIR-V emitter that already exists on master, tracked
// in shader-slang/slang#15301; restoring this companion test belongs with that fix.

//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute

//CHECK-NOT: error:
//CHECK: OpEntryPoint

struct Foo
{
    uint64_t vals[64];
};

RWStructuredBuffer<Foo> buf;

[numthreads(1, 1, 1)]
[shader("compute")]
void main()
{
    buf[0].vals[0] = 1;
}
