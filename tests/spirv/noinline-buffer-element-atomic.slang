//TEST:SIMPLE(filecheck=CHECK): -target spirv -entry main -stage compute -emit-spirv-directly

// A `[noinline]` helper that performs an atomic operation through an `inout` parameter is
// still called with a structured-buffer element. The element argument must stay a proper
// atomic destination whether the call is inlined or specialized.

struct C
{
    uint n;

    [noinline]
    [mutating]
    void increment()
    {
        InterlockedAdd(n, 1);
    }
};

RWStructuredBuffer<C> buf;

[noinline]
void add(inout uint x)
{
    InterlockedAdd(x, 1);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    add(buf[0].n);
    buf[1].increment();
}

// CHECK: OpAtomicIAdd
