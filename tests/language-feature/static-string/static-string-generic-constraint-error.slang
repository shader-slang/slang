//TEST:SIMPLE(diag=CHECK): -target hlsl -entry computeMain -stage compute

// A string literal that is passed for a generic type parameter is inferred as `String` when
// `StaticString` does not satisfy the constraint of the parameter and `String` does
// (static-string-generic-constraint.slang). When neither type satisfies the constraint, the
// call is an error that names `StaticString`, the type of the literal.

interface ICounted
{
    int count();
}
extension int : ICounted
{
    int count() { return this; }
}

int countOf<T : ICounted>(T value)
//CHECK: see declaration of func countOf<T> -> int
{
    return value.count();
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    outputBuffer[0] = countOf("north");
//CHECK:                     ^ type argument doesn't conform to interface
//CHECK:                     ^ type argument 'StaticString' does not conform to the required interface 'ICounted'
}
