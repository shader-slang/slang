//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type
//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<float> outputBuffer;

interface ITransform
{
    [MaybeDifferentiable]
    float apply(float x);
}

struct Square : ITransform
{
    [NoDiffThis]
    float apply(float x) { return x * x; }
}

[Differentiable]
float transform<T : ITransform>(no_diff T t, float x)
{
    return t.apply(x) + x;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    Square square;
    let result = fwd_diff(transform<Square>)(square, diffPair(3.0, 1.0));
    // The primal uses the square, but only the addition contributes to the tangent.
    outputBuffer[0] = result.p;
    outputBuffer[1] = result.d;
    // CHECK: {{^}}12.000000{{$}}
    // CHECK-NEXT: {{^}}1.000000{{$}}
}
