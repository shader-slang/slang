// An explicit conversion `Celsius(count)` lets the initializer `__init(float)` convert its
// `int` argument. An implicit conversion requires an initializer that takes the value as the
// type it has, so `Celsius converted = count;` is an error.
//
// The compiler caches which initializer converts a value of one type to another type, and the
// two kinds of conversion have separate entries in the cache: the implicit conversion is an
// error whether an explicit conversion of the same types is checked before it
// (`explicitFirst`) or after it (`implicitFirst`). The type and its initializer are `public`
// because only a conversion through a public initializer is cached.

//TEST:SIMPLE(diag=CHECK): -target hlsl -entry computeMain -stage compute

public struct Celsius
{
    public float degrees;

    __implicit_conversion(1)
    public __init(float value) { degrees = value; }
}

// Each function converts to a type of its own, so that it starts with no cached conversion.
public struct Kelvin
{
    public float degrees;

    __implicit_conversion(1)
    public __init(float value) { degrees = value; }
}

float explicitFirst(int count)
{
    Celsius named = Celsius(count);
    Celsius converted = count;
//CHECK:                ^^^^^ type mismatch in expression
//CHECK:                ^^^^^ expected an expression of type 'Celsius', got 'int'
    return named.degrees + converted.degrees;
}

float implicitFirst(int count)
{
    Kelvin converted = count;
//CHECK:               ^^^^^ type mismatch in expression
//CHECK:               ^^^^^ expected an expression of type 'Kelvin', got 'int'
    Kelvin named = Kelvin(count);
    return named.degrees + converted.degrees;
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int count = int(dispatchThreadID.x);
    outputBuffer[0] = explicitFirst(count) + implicitFirst(count);

    // A `float` converts implicitly, because the initializer takes it as it is.
    Celsius exact = 1.5f;
    outputBuffer[1] = exact.degrees;
}
