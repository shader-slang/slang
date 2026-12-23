//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type
//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<float> outputBuffer;

interface ICurve : IDifferentiable
{
    [Differentiable]
    float eval(float x);
}

struct Cubic<let K : int> : ICurve
{
    float scale;

    [Differentiable]
    float eval(float x) { return scale * K * x * x * x; }
}

struct SubstitutedCurve : ICurve
{
    // The original body's second derivative is zero. Both modes must use the substitute.
    [PrimalSubstitute(cubic)]
    [NoDiffThis]
    float eval(float x) { return x; }

    [Differentiable]
    [NoDiffThis]
    float cubic(float x) { return x * x * x; }
}

[Differentiable]
float evaluate<C : ICurve>(no_diff C curve, float x)
{
    return curve.eval(x);
}

[Differentiable]
float slope<C : ICurve>(no_diff C curve, float x)
{
    return fwd_diff(evaluate<C>)(curve, diffPair(x, 1.0)).d;
}

// Calling through C requires both higher-order witnesses on the forward derivative of eval.
float2 secondDerivatives<C : ICurve>(C curve, float x)
{
    float forward = fwd_diff(slope<C>)(curve, diffPair(x, 1.0)).d;
    var dx = diffPair(x);
    bwd_diff(slope<C>)(curve, dx, 2.0);
    return float2(forward, dx.d);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    // The second derivatives are 6*scale*K*x and 6*x. The reverse seed doubles each.
    Cubic<2> scaled = { 2.0 };
    SubstitutedCurve substituted;
    float2 a = secondDerivatives(scaled, 3.0);
    float2 b = secondDerivatives(substituted, 5.0);
    outputBuffer[0] = a.x;
    outputBuffer[1] = a.y;
    outputBuffer[2] = b.x;
    outputBuffer[3] = b.y;
    // CHECK: {{^}}72.000000{{$}}
    // CHECK-NEXT: {{^}}144.000000{{$}}
    // CHECK-NEXT: {{^}}30.000000{{$}}
    // CHECK-NEXT: {{^}}60.000000{{$}}
}
