//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// A value of a differentiable struct viewed through an interface that does not inherit
// IDifferentiable has no derivative. Reverse mode must accept that view even when the
// existential value stays live, here because a no_diff call or an array also uses it.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

interface IParams
{
    [BackwardDifferentiable]
    float getVal(float y);
}

struct DiffParams : IDifferentiable, IParams
{
    float x;

    [BackwardDifferentiable]
    float getVal(float y)
    {
        return x * x + y * y;
    }
}

// The call keeps `p` live. Backward-mode functions ignore its side effect, so the test does
// not check the value it writes.
[noinline]
void touch(IParams p)
{
    outputBuffer[4] = 1.0f;
}

[BackwardDifferentiable]
float fNoDiffUse(DiffParams params, float y)
{
    IParams p = params;
    no_diff touch(p);
    return p.getVal(y);
}

[BackwardDifferentiable]
float fArray(DiffParams params, float y)
{
    IParams p = params;
    IParams views[2] = { p, p };
    return views[int(y) & 1].getVal(y);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    DiffParams params;
    params.x = 2.0f;

    var dpParams = diffPair(params);
    var dpy = diffPair(3.0f);
    bwd_diff(fNoDiffUse)(dpParams, dpy, 1.0f);
    // CHECK: 6.0
    outputBuffer[0] = dpy.d;
    // CHECK: 0.0
    outputBuffer[1] = dpParams.d.x;

    dpParams = diffPair(params);
    dpy = diffPair(3.0f);
    bwd_diff(fArray)(dpParams, dpy, 1.0f);
    // CHECK: 6.0
    outputBuffer[2] = dpy.d;
    // CHECK: 0.0
    outputBuffer[3] = dpParams.d.x;
}
