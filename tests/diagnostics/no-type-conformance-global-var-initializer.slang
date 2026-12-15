//TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute

// A dynamic dispatch on an interface without conformances must report E50100 when the only
// code that reaches it is the initializer of a global variable. No entry point calls
// `makeAndUse`, so a search for unresolved dispatches that starts only from the entry points
// misses the one in `useDyn`, and the compiler then stops with an internal error instead.

interface IFoo
{
    int get();
}

int useDyn(IFoo f)
{
    return f.get();
//CHECK:        ^ E50100
//CHECK:        ^ No type conformances are found for interface 'IFoo'. Code generation for current target requires at least one implementation type present in the linkage.
}

int makeAndUse()
{
    IFoo f = {};
//CHECK:     ^ E30521
//CHECK:     ^ initializing an interface variable with defaults is deprecated and may cause unexpected behavior. Please provide a compatible initializer or leave the variable uninitialized
    return useDyn(f);
}

static int gValue = makeAndUse();

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = gValue;
}
