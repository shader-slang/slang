// A default argument value can open an existential, which needs a temporary for the
// interface-typed value. The temporary is local to the default-value expression, which is
// evaluated at each call site that omits the argument.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF): -output-using-type

interface IFoo
{
    int f();
}

struct FooImpl : IFoo
{
    int v;
    int f() { return v + 1; }
}

IFoo makeFoo(int v)
{
    FooImpl r;
    r.v = v;
    return r;
}

int withDefault(int p = makeFoo(10).f())
{
    return p;
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // BUF: 11
    outputBuffer[0] = withDefault();
    // BUF-NEXT: 7
    outputBuffer[1] = withDefault(7);
    // BUF-NEXT: 22
    outputBuffer[2] = withDefault() + withDefault();
}
