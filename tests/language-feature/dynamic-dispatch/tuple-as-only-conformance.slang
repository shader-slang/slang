// A tuple that is the only implementation of an interface is returned from a function and stored in
// a global variable.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[1 2], stride=4):name=inputBuffer
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

interface IFoo
{
    float get();
}

extension Tuple<int, float> : IFoo
{
    float get() { return float(this._0) + this._1; }
}

static IFoo gFoo;

IFoo makeFoo(int k)
{
    return makeTuple(k, 0.5f);
}

[shader("compute"), numthreads(2, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int k = inputBuffer[tid.x];
    outputBuffer[2 * tid.x] = makeFoo(k).get();
    gFoo = makeFoo(2 * k);
    outputBuffer[2 * tid.x + 1] = gFoo.get();
}

// CHECK: 1.5
// CHECK-NEXT: 2.5
// CHECK-NEXT: 2.5
// CHECK-NEXT: 4.5
