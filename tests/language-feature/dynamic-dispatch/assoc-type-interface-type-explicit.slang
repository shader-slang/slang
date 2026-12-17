// Test the pattern from issue #9884: using explicit IProcessor type annotation
// instead of `let`. Every access to the mutable variable `proc` opens the value
// that it holds at that point, so `proc.Handler` and the result of
// `proc.getHandler()` are two types.

//TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

RWStructuredBuffer<int> outputBuffer;

interface IHandler
{
    int handle(int x);
}

struct DoubleHandler : IHandler
{
    int handle(int x) { return x * 2; }
}

struct TripleHandler : IHandler
{
    int handle(int x) { return x * 3; }
}

interface IProcessor
{
    associatedtype Handler : IHandler;
    Handler getHandler();
}

struct ProcessorA : IProcessor
{
    typealias Handler = DoubleHandler;
    DoubleHandler getHandler() { return DoubleHandler(); }
}

struct ProcessorB : IProcessor
{
    typealias Handler = TripleHandler;
    TripleHandler getHandler() { return TripleHandler(); }
}

IProcessor createProcessor(int id)
{
    if (id == 0)
        return ProcessorA();
    else
        return ProcessorB();
}

[numthreads(1, 1, 1)]
void computeMain()
{
    IProcessor proc = createProcessor(0);
    proc.Handler h = proc.getHandler();
//CHECK:                            ^ E30019
//CHECK:                            ^ expected an expression of type
    outputBuffer[0] = h.handle(5);
}
