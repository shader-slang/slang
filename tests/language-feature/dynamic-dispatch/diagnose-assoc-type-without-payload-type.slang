// A value of an associated type cannot cross a dispatched call if the type has no payload type.
// The compiler reports E41014 for `Optional<IFoo>`, and E50100 once for an interface without
// conformances: where its value comes from if it has an origin, and otherwise at the call.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target hlsl -stage compute -entry computeMain

RWStructuredBuffer<uint> inputBuffer;
RWStructuredBuffer<float> outputBuffer;

[anyValueSize(16)]
dyn interface IFoo
{
    float get();
}

struct A : IFoo
{
    float v;
    float get() { return v; }
}

struct B : IFoo
{
    float v;
    float get() { return 2.0f * v; }
}

IFoo makeFoo(uint id)
{
    if (inputBuffer[id] == 0)
        return A(1.0f);
    return B(1.0f);
}

// Neither interface has a conformance.
interface IUninitialized
{
    float get();
}

interface ILoaded
{
    float get();
}

StructuredBuffer<ILoaded> loadedBuffer;

[anyValueSize(64)]
dyn interface IMaker
{
    associatedtype Ctx;
    Ctx make(uint id);
    float use(Ctx c);
}

struct Maybe : IMaker
{
    typealias Ctx = Optional<IFoo>;
    Ctx make(uint id)
    {
        Optional<IFoo> result = makeFoo(id);
        return result;
    }
    float use(Ctx c)
    {
        if (let foo = c)
            return foo.get();
        return -1.0f;
    }
}

struct Uninitialized : IMaker
{
    typealias Ctx = IUninitialized;
    Ctx make(uint id)
    {
        IUninitialized result;
        return result;
    }
    float use(Ctx c) { return 3.0f; }
}

struct Loaded : IMaker
{
    typealias Ctx = ILoaded;
    Ctx make(uint id)
    {
        return loadedBuffer[id];
//CHECK:                   ^ no type conformances found
//CHECK:                   ^ No type conformances are found for interface 'ILoaded'. Code generation for current target requires at least one implementation type present in the linkage.
    }
    float use(Ctx c) { return c.get(); }
}

struct Plain : IMaker
{
    typealias Ctx = float;
    Ctx make(uint id) { return 5.0f; }
    float use(Ctx c) { return c; }
}

IMaker makeMaker(uint id)
{
    if (inputBuffer[id] == 0)
        return Maybe();
    if (inputBuffer[id] == 1)
        return Uninitialized();
    if (inputBuffer[id] == 2)
        return Loaded();
    return Plain();
}

float run<T : IMaker>(T maker, uint id)
{
    let c = maker.make(id);
//CHECK:              ^ type cannot be packed for dynamic dispatch
//CHECK:              ^ type 'Optional<IFoo>' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
//CHECK:              ^ no type conformances found
//CHECK:              ^ No type conformances are found for interface 'IUninitialized'. Code generation for current target requires at least one implementation type present in the linkage.
    return maker.use(c);
}

[shader("compute"), numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    IMaker maker = makeMaker(tid.x);
    outputBuffer[tid.x] = run(maker, tid.x);
}
