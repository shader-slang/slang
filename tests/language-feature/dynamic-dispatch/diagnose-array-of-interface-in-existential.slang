// An array of interfaces that conforms to an interface through an extension can be stored in an
// existential, but its elements are themselves existentials, so the array cannot be packed into
// the existential's payload. The compiler reports error 41014 at the array.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -stage compute -entry computeMain
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target hlsl -stage compute -entry computeMain

RWStructuredBuffer<int> inputBuffer;
RWStructuredBuffer<float> outputBuffer;

interface IBar
{
    float value();
}

struct B : IBar
{
    float value() { return 1.0f; }
}

struct C : IBar
{
    float value() { return 2.0f; }
}

interface IFoo
{
    float get();
}

extension Array<IBar, 2> : IFoo
{
    float get() { return this[0].value() + this[1].value(); }
}

struct D : IFoo
{
    float get() { return 3.0f; }
}

IBar makeBar(int k)
{
    if (k == 1)
        return B();
    return C();
}

IFoo makeFoo(int k)
{
    if (k == 0)
        return D();
    IBar bars[2] = { makeBar(k), makeBar(k + 1) };
//CHECK: ^^^^ type cannot be packed for dynamic dispatch
//CHECK: ^^^^ type 'array<IBar,2>' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
    return bars;
}

[shader("compute"), numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = makeFoo(inputBuffer[0]).get();
}
