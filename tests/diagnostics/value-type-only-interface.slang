//TEST:SIMPLE(diag=CHECK):

// Checks the attribute `[ValueTypeOnly]`: a class cannot declare a conformance to an interface
// that is marked with it, or to an interface that inherits from such an interface, in its
// declaration or in an extension. A struct can, and a class can declare a conformance to an
// interface without the attribute.

// The class comes before the interface, so the check does not depend on their order.
class Early : IValue
//CHECK:      ^^^^^^ a class type cannot declare a conformance to 'IValue'
//CHECK:      ^^^^^^ 'IValue' is marked '[ValueTypeOnly]', so a class type cannot declare a conformance to it or to an interface that inherits from it
{
    int get() { return 0; }
}

[ValueTypeOnly]
interface IValue
{
    int get();
}

interface IDerived : IValue
{
}

interface IPlain
{
    int get();
}

struct Accepted : IValue
{
    int get() { return 1; }
}

struct AcceptedDerived : IDerived
{
    int get() { return 2; }
}

class AcceptedClass : IPlain
{
    int get() { return 3; }
}

// The error names the interface that is marked, which `IDerived` inherits from.
class Indirect : IDerived
//CHECK:         ^^^^^^^^ a class type cannot declare a conformance to 'IValue'
//CHECK:         ^^^^^^^^ 'IValue' is marked '[ValueTypeOnly]', so a class type cannot declare a conformance to it or to an interface that inherits from it
{
    int get() { return 4; }
}

class Extended
{
    int get() { return 5; }
}

extension Extended : IValue
//CHECK:             ^^^^^^ a class type cannot declare a conformance to 'IValue'
//CHECK:             ^^^^^^ 'IValue' is marked '[ValueTypeOnly]', so a class type cannot declare a conformance to it or to an interface that inherits from it
{
}

int use<T : IValue>(T value)
{
    return value.get();
}

int accepted(Accepted first, AcceptedDerived second)
{
    return use(first) + use(second);
}
