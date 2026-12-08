// An implementation binds an associated type to a tuple that holds an interface, and a value of
// that type crosses dispatched calls.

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
    typealias Data = Tuple<IBar, float>;
    Tuple<IBar, float> make(int k)
    {
        Tuple<IBar, float> t;
        t._0 = makeBar(k);
        t._1 = 0.5f;
        return t;
    }
    float use(Tuple<IBar, float> d) { return d._0.value() + d._1; }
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
    let d = foo.make(k);
    return foo.use(d);
}

[shader("compute"), numthreads(3, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int k = inputBuffer[tid.x];
    outputBuffer[tid.x] = run(makeFoo(k), k);
}

// CHECK: 7.0
// CHECK-NEXT: 1.5
// CHECK-NEXT: 2.5
