// generic-ref-param-opaque-type.slang

// Test that generic functions can take `inout` and `out` parameters whose type is specialized to
// an opaque type, whether the calls are inlined or not. With debug information, the debug variable
// of a reference parameter is declared at the storage the parameter refers to, and that
// declaration is created on the generic body before `T` is known to be a resource.

//TEST:COMPARE_COMPUTE(targets=all):

//TEST_INPUT:set gX = ubuffer(data=[16 17 18 19], stride=4)
RWStructuredBuffer<int> gX;

//TEST_INPUT:set gY = ubuffer(data=[3 6 9 12], stride=4)
RWStructuredBuffer<int> gY;

void swapGeneric<T>(inout T a, inout T b)
{
    T t = a;
    a = b;
    b = t;
}

void assignGeneric<T>(out T dst, T src)
{
    dst = src;
}

[noinline]
void swapGenericNoInline<T>(inout T a, inout T b)
{
    T t = a;
    a = b;
    b = t;
}

[noinline]
void assignGenericNoInline<T>(out T dst, T src)
{
    dst = src;
}

int test(int val)
{
    RWStructuredBuffer<int> f = gX;
    RWStructuredBuffer<int> g;
    assignGeneric(g, gY);

    swapGeneric(f, g);

    return f[val] * 256 + g[val];
}

int testNoInline(int val)
{
    RWStructuredBuffer<int> f = gX;
    RWStructuredBuffer<int> g;
    assignGenericNoInline(g, gY);

    swapGenericNoInline(f, g);

    return f[val] * 256 + g[val];
}

//TEST_INPUT:set gOutput = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> gOutput;

[numthreads(4, 1, 1)]
void computeMain(int3 dispatchThreadID : SV_DispatchThreadID)
{
    int tid = dispatchThreadID.x;
    int inVal = tid;
    int outVal = test(inVal);
    // A mismatch between the inlined and the non-inlined calls produces -1.
    if (testNoInline(inVal) != outVal)
        outVal = -1;
    gOutput[tid] = outVal;
}
