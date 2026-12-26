// A field of a function type holds the address of a function on a host target. The compiler has
// no packing for such a value into the fixed-size AnyValue byte buffer used for dynamic
// dispatch, so it reports a type that holds one.

//TEST:SIMPLE(diag=CHECK): -target host-cpp -stage compute -entry computeMain -conformance "Impl:IFoo=0" -conformance "GoodImpl:IFoo=1"

int applyTo(functype(int) -> int f, int x)
{
    return f(x);
}

interface IFoo
{
    int get();
}

export struct Impl : IFoo
//CHECK:      ^^^^ type cannot be packed for dynamic dispatch
//CHECK:      ^^^^ type 'Impl' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
{
    functype(int) -> int f;
    int get() { return applyTo(f, 1); }
}

export struct GoodImpl : IFoo
{
    int v;
    int get() { return v; }
}

uniform int dynId;
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    IFoo f = createDynamicObject<IFoo>(dynId, 0);
    outputBuffer[0] = f.get();
}
