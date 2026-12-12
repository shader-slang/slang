// A dispatched requirement returns a tuple that holds an associated type both as an element and
// inside an array. The caller sees the untagged union of the payload type at the element and keeps
// the info of the array element, as for any concrete result.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 1], stride=4):name=inputBuffer
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

interface IFoo
{
    associatedtype Data;
    Tuple<Data[2], Data> make(int k);
    float use(Data d);
}

struct PlainF : IFoo
{
    typealias Data = float;
    Tuple<float[2], float> make(int k)
    {
        float a[2] = { 1.0f, 2.0f };
        return makeTuple(a, 3.0f);
    }
    float use(float d) { return d; }
}

struct PlainI : IFoo
{
    typealias Data = int;
    Tuple<int[2], int> make(int k)
    {
        int a[2] = { 10, 20 };
        return makeTuple(a, 30);
    }
    float use(int d) { return float(d); }
}

IFoo makeFoo(int k)
{
    if (k == 0)
        return PlainF();
    return PlainI();
}

float run<T : IFoo>(T foo, int k)
{
    let t = foo.make(k);
    return foo.use(t._0[1]) + foo.use(t._1);
}

[shader("compute"), numthreads(2, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int k = inputBuffer[tid.x];
    outputBuffer[tid.x] = run(makeFoo(k), k);
}

// CHECK: 5.0
// CHECK-NEXT: 50.0
