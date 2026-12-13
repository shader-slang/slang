//TEST:SIMPLE(diag=CHECK):-target spirv

// Checks that a value of the associated type of an interface-typed variable is not accepted
// by that variable where the variable may hold another value than the one the associated
// type was taken from: after an `out` argument has written the variable, and in a loop that
// assigns the variable. The new value can have another concrete type, whose associated type
// is another type.

interface IContainer
{
    associatedtype Element;
    Element get();
    [mutating]
    void set(Element element);
}

struct IntContainer : IContainer
{
    typealias Element = int;
    int stored;
    int get() { return stored; }
    [mutating]
    void set(int element) { stored = element; }
}

struct FloatContainer : IContainer
{
    typealias Element = float;
    float stored;
    float get() { return stored; }
    [mutating]
    void set(float element) { stored = element; }
}

IContainer makeContainer(int k)
{
    if (k == 1)
    {
        IntContainer result;
        result.stored = 1;
        return result;
    }
    FloatContainer result;
    result.stored = 2.0;
    return result;
}

void refill(int k, out IContainer container)
{
    container = makeContainer(k);
}

void afterOutArgument()
{
    IContainer container = makeContainer(1);
    container.Element x = container.get();
    container.set(x);
    refill(2, container);
    container.set(x);
//CHECK:          ^ E30019
//CHECK:          ^ expected an expression of type
}

// The second iteration passes `x` to the container that the first iteration assigned.
void inLoopThatAssigns()
{
    IContainer container = makeContainer(1);
    container.Element x = container.get();
    for (int i = 0; i < 2; i++)
    {
        container.set(x);
//CHECK:              ^ E30019
//CHECK:              ^ expected an expression of type
        container = makeContainer(2);
    }
}
