// An unsized array of resources cannot be packed into the fixed-size AnyValue byte buffer used
// for dynamic dispatch, in the same way as the unsized array of numbers in
// `diagnose-unsized-array-in-impl.slang`.
//
// The test compiles for C++, where a resource is ordinary data that has a packing, so that the
// compiler reports the array for its missing size and not for the resources in it.

//TEST:SIMPLE(diag=CHECK): -target cpp -stage compute -entry computeMain -conformance "Impl:IFoo=0" -conformance "GoodImpl:IFoo=1"

interface IFoo
{
    int get();
}

export struct Impl : IFoo
//CHECK:      ^^^^ type cannot be packed for dynamic dispatch
//CHECK:      ^^^^ type 'Impl' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
{
    int base;
    Texture2D<float> textures[];
    int get() { return base; }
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
