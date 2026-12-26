//TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

//
// Associated types of a mutable variable
//
// Every access to a mutable variable of interface type opens the value that the variable
// holds at that point, because the variable can hold a value of another concrete type by
// then. `obj.Element` and the result of `obj.get()` are therefore two types for
// `IContainer obj`, and one type for `let obj`.
//

interface IContainer
{
    associatedtype Element;
    Element get();
    float toFloat();
}

struct IntContainer : IContainer
{
    typealias Element = int;
    int val;

    __init(int v) { val = v; }

    int get() { return val; }
    float toFloat() { return float(val); }
}

struct FloatContainer : IContainer
{
    typealias Element = float;
    float val;

    __init(float v) { val = v; }

    float get() { return val; }
    float toFloat() { return val; }
}

IContainer makeContainer(int id)
{
    if (id == 0)
        return IntContainer(42);
    else
        return FloatContainer(3.5);
}

RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 threadId: SV_DispatchThreadID)
{
    // An immutable variable holds one value, so every access opens the same existential.
    {
        let obj = makeContainer(0);
        obj.Element x = obj.get();
        outputBuffer[0] = obj.toFloat();
    }

    // A mutable variable is opened anew at every access.
    {
        IContainer obj = makeContainer(0);
        obj.Element x = obj.get();
//CHECK:                       ^ E30019
//CHECK:                       ^ expected an expression of type
        outputBuffer[1] = obj.toFloat();
    }
}
