// An implementation binds an associated type to an interface, and values of that type are kept in a
// local array between dispatched calls.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 1 2], stride=4):name=inputBuffer
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

interface IBar
{
    float value();
}

struct B : IBar
{
    float v;
    float value() { return v; }
}

struct C : IBar
{
    float value() { return 2.0f; }
}

IBar makeBar(int k)
{
    if (k == 1)
        return B(1.0f);
    return C();
}

interface IFoo
{
    associatedtype Data;
    Data make(int k);
    float use(Data d);
}

struct WithInterface : IFoo
{
    typealias Data = IBar;
    IBar make(int k) { return makeBar(k); }
    float use(IBar d) { return d.value(); }
}

struct Plain : IFoo
{
    typealias Data = float;
    float make(int k) { return 7.0f; }
    float use(float d) { return d; }
}

IFoo makeFoo(int k)
{
    if (k == 0)
        return Plain();
    return WithInterface();
}

float run<T : IFoo>(T foo, int k)
{
    T.Data ds[2];
    for (int i = 0; i < 2; i++)
        ds[i] = foo.make(k + i);
    float sum = 0.0f;
    for (int i = 0; i < 2; i++)
        sum += foo.use(ds[i]);
    return sum;
}

[shader("compute"), numthreads(3, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int k = inputBuffer[tid.x];
    outputBuffer[tid.x] = run(makeFoo(k), k);
}

// CHECK: 14.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 4.0
