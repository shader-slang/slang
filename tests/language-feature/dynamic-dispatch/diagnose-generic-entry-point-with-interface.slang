// In Slang 2026, `-specialize IFoo` supplies `dyn IFoo` as the type argument for
// `computeMain<I : IFoo>`. The box itself cannot satisfy the constraint, so semantic checking
// rejects the argument before the linker can specialize the entry point.

//TEST:SIMPLE(diag=CHECK): -std 2026 -target spirv -stage compute -entry computeMain -specialize IFoo
//TEST:SIMPLE(diag=CHECK): -std 2026 -target hlsl -stage compute -entry computeMain -specialize IFoo
//TEST:SIMPLE(diag=CHECK): -std 2026 -target cpp -stage compute -entry computeMain -specialize IFoo

//CHECK: type argument doesn't conform to interface
//CHECK: type argument 'dyn IFoo' does not conform to the required interface 'IFoo'

interface IFoo
{
    float get();
}

struct A : IFoo
{
    float v;
    float get() { return v; }
}

RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain<I : IFoo>(uint3 tid: SV_DispatchThreadID, uniform I foo)
{
    outputBuffer[0] = foo.get();
}
