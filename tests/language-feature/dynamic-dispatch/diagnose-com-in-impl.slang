// A field of a COM interface type is a counted reference to an object. Copying the bits of the
// reference into the fixed-size AnyValue byte buffer used for dynamic dispatch would copy the
// reference without counting it, so the compiler reports a type that holds one.
//
// Host C++ code holds the reference in a `ComPtr`, and the other targets keep the interface type
// of the field, so the test compiles for one target of each kind.

//TEST:SIMPLE(diag=CHECK): -target host-cpp -stage compute -entry computeMain -conformance "Impl:IFoo=0" -conformance "GoodImpl:IFoo=1"
//TEST:SIMPLE(diag=CHECK): -target hlsl -stage compute -entry computeMain -conformance "Impl:IFoo=0" -conformance "GoodImpl:IFoo=1"

[COM("A4D07E52-6B19-4C3F-8E7A-1D5B9F02C6E8")]
interface ICounter
{
    int getValue();
}

interface IFoo
{
    int get();
}

export struct Impl : IFoo
//CHECK:      ^^^^ type cannot be packed for dynamic dispatch
//CHECK:      ^^^^ type 'Impl' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
{
    ICounter counter;
    int get() { return counter.getValue(); }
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
