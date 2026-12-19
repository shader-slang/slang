// Values of an associated type that holds interfaces cross dispatched calls as results and as
// `no_diff` and `inout` arguments. `runInLocalArray` keeps them in a local array. `runNested` adds
// a generic call, so type-flow analyzes the inner calls in a later round. `runPair` gets a tuple
// that also holds the associated type inside an array, which is not a payload.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 1 2 3], stride=4):name=inputBuffer
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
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
    if (k % 2 == 1)
        return B(1.0f);
    return C();
}

IBar flipBar(IBar bar)
{
    if (bar.value() == 1.0f)
        return C();
    return B(1.0f);
}

interface IFoo
{
    associatedtype Data;
    Data make(int k);
    void flip(inout Data d);
    float use(no_diff Data d);
}

struct Plain : IFoo
{
    typealias Data = float;
    float make(int k) { return 7.0f; }
    void flip(inout float d) { d = -d; }
    float use(no_diff float d) { return d; }
}

struct WithInterface : IFoo
{
    typealias Data = IBar;
    IBar make(int k) { return makeBar(k); }
    void flip(inout IBar d) { d = flipBar(d); }
    float use(no_diff IBar d) { return d.value(); }
}

struct WithArray : IFoo
{
    typealias Data = IBar[2];
    IBar[2] make(int k)
    {
        IBar r[2] = { makeBar(k), makeBar(k + 1) };
        return r;
    }
    void flip(inout IBar d[2]) { d[0] = flipBar(d[0]); }
    float use(no_diff IBar d[2]) { return d[0].value() + d[1].value(); }
}

struct WithTuple : IFoo
{
    typealias Data = Tuple<IBar, float>;
    Tuple<IBar, float> make(int k)
    {
        Tuple<IBar, float> t;
        t._0 = makeBar(k);
        t._1 = 0.5f;
        return t;
    }
    void flip(inout Tuple<IBar, float> d) { d._0 = flipBar(d._0); }
    float use(no_diff Tuple<IBar, float> d) { return d._0.value() + d._1; }
}

IFoo makeFoo(int k)
{
    if (k == 0)
        return Plain();
    if (k == 1)
        return WithInterface();
    if (k == 2)
        return WithArray();
    return WithTuple();
}

float run<T : IFoo>(T foo, int k)
{
    var d = foo.make(k);
    foo.flip(d);
    return foo.use(d);
}

float runInLocalArray<T : IFoo>(T foo, int k)
{
    T.Data ds[2];
    for (int i = 0; i < 2; i++)
        ds[i] = foo.make(k + i);
    float sum = 0.0f;
    for (int i = 0; i < 2; i++)
        sum += foo.use(ds[i]);
    return sum;
}

float runNested<T : IFoo>(T foo, int k)
{
    return runInLocalArray(foo, k);
}

interface IPair
{
    associatedtype Data;
    Tuple<Data[2], Data> make();
    float use(Data d);
}

struct FloatPair : IPair
{
    typealias Data = float;
    Tuple<float[2], float> make()
    {
        float a[2] = { 1.0f, 2.0f };
        return makeTuple(a, 3.0f);
    }
    float use(float d) { return d; }
}

struct IntPair : IPair
{
    typealias Data = int;
    Tuple<int[2], int> make()
    {
        int a[2] = { 10, 20 };
        return makeTuple(a, 30);
    }
    float use(int d) { return float(d); }
}

IPair makePair(int k)
{
    if (k == 0)
        return FloatPair();
    return IntPair();
}

float runPair<T : IPair>(T pair)
{
    let t = pair.make();
    return pair.use(t._0[1]) + pair.use(t._1);
}

[shader("compute"), numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int k = inputBuffer[tid.x];
    IFoo foo = makeFoo(k);
    outputBuffer[3 * tid.x] = run(foo, k);
    outputBuffer[3 * tid.x + 1] = runNested(foo, k);
    outputBuffer[3 * tid.x + 2] = runPair(makePair(k));
}

// Thread k uses implementation k. `makeBar` returns a `B` (1) for odd k and a `C` (2) for even k,
// and `flipBar` swaps the two.
// CHECK: -7.0
// CHECK-NEXT: 14.0
// CHECK-NEXT: 5.0
// CHECK-NEXT: 2.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 50.0
// CHECK-NEXT: 2.0
// CHECK-NEXT: 6.0
// CHECK-NEXT: 50.0
// CHECK-NEXT: 2.5
// CHECK-NEXT: 4.0
// CHECK-NEXT: 50.0
