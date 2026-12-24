//TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

//
// Associated types of a mutable variable: `[mutating]` methods
//
// A `[mutating]` method needs a mutable variable, and every access to a mutable variable of
// interface type opens the value that the variable holds at that point. A value that
// `obj.get()` returned therefore does not have the type that `obj.set` expects: `obj` can
// hold a container with another element type by the time `set` runs.
//

interface IContainer
{
    associatedtype Element;
    Element get();
    [mutating] void set(Element e);
    float toFloat();
}

struct IntContainer : IContainer
{
    typealias Element = int;
    int val;

    __init(int v) { val = v; }

    int get() { return val; }
    [mutating] void set(int e) { val = e; }
    float toFloat() { return float(val); }
}

struct FloatContainer : IContainer
{
    typealias Element = float;
    float val;

    __init(float v) { val = v; }

    float get() { return val; }
    [mutating] void set(float e) { val = e; }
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
    var obj = makeContainer(0);
    let x = obj.get();
    obj.set(x);
//CHECK:    ^ E30019
//CHECK:    ^ expected an expression of type

    obj.set(obj.get());
//CHECK:           ^ E30019
//CHECK:           ^ expected an expression of type

    outputBuffer[0] = obj.toFloat();
}
