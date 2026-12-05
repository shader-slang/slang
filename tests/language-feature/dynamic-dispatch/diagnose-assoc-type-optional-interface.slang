// An associated type that holds an `Optional` of an interface has no payload type, so a value of
// it cannot cross a dispatched call. The compiler reports error 41014 at the call.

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

struct Plain : IMaker
{
    typealias Ctx = float;
    Ctx make(uint id) { return 5.0f; }
    float use(Ctx c) { return c; }
}

IMaker makeMaker(uint id)
{
    if (inputBuffer[id] > 5)
        return Plain();
    return Maybe();
}

float run<T : IMaker>(T maker, uint id)
{
    let c = maker.make(id);
//CHECK:              ^ type cannot be packed for dynamic dispatch
//CHECK:              ^ type 'Optional<IFoo>' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
    return maker.use(c);
}

[shader("compute"), numthreads(2, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    IMaker maker = makeMaker(tid.x);
    outputBuffer[tid.x] = run(maker, tid.x);
}
