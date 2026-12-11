//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// `IDifferentiableFunc.call(expand each TP p)` is a variadic requirement. A functor's
// `operator()` satisfies it through a synthesized method that packs its parameters into a value
// pack, and reverse-mode differentiation of a generic caller differentiates that method.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

/// Computes `x * x`.
struct Square : IDifferentiableFunc<float, float>
{
    [Differentiable]
    float operator()(float x) { return x * x; }
}

/// Computes `x * factor`. Differentiation treats `factor` as a constant.
struct Scale : IDifferentiableFunc<float, float>
{
    float factor;

    [Differentiable]
    [NoDiffThis]
    float operator()(float x) { return x * factor; }
}

/// Computes `weight * x * y`. Differentiation treats `weight` as a constant.
struct WeightedProduct : IDifferentiableFunc<float, float, float>
{
    float weight;

    [Differentiable]
    [NoDiffThis]
    float operator()(float x, float y) { return weight * x * y; }
}

[Differentiable]
float apply<F : IDifferentiableFunc<float, float>>(F f, float x)
{
    return f(x);
}

[Differentiable]
float applyBinary<F : IDifferentiableFunc<float, float, float>>(F f, float x, float y)
{
    return f(x, y);
}

/// Returns the sum of `f(xs[i])` over the 10 elements, so differentiation goes through a call to
/// `f` in every iteration of a loop.
[Differentiable]
float sum<F : IDifferentiableFunc<float, float>>(F f, float[10] xs)
{
    float result = 0;
    for (int i = 0; i < 10; i++)
        result += f(xs[i]);
    return result;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    {
        var x = diffPair(3.0);
        bwd_diff(apply<Square>)(Square(), x, 1.0);
        // CHECK: 6.0
        outputBuffer[0] = x.d;
    }

    {
        Scale scale = { 5.0 };
        var x = diffPair(3.0);
        bwd_diff(apply<Scale>)(scale, x, 2.0);
        // CHECK-NEXT: 10.0
        outputBuffer[1] = x.d;
    }

    {
        WeightedProduct product = { 2.0 };
        var x = diffPair(3.0);
        var y = diffPair(4.0);
        bwd_diff(applyBinary<WeightedProduct>)(product, x, y, 1.0);
        // CHECK-NEXT: 8.0
        outputBuffer[2] = x.d;
        // CHECK-NEXT: 6.0
        outputBuffer[3] = y.d;
    }

    {
        // Both arguments are the same value, so the two elements of the pack accumulate into
        // one gradient.
        WeightedProduct product = { 2.0 };
        var x = diffPair(3.0);
        bwd_diff(squareWith<WeightedProduct>)(product, x, 1.0);
        // CHECK-NEXT: 12.0
        outputBuffer[4] = x.d;
    }

    {
        float[10] xs;
        for (int i = 0; i < 10; i++)
            xs[i] = float(i);
        var dxs = diffPair(xs);
        bwd_diff(sum<Square>)(Square(), dxs, 1.0);
        // CHECK-NEXT: 2.0
        outputBuffer[5] = dxs.d[1];
        // CHECK-NEXT: 18.0
        outputBuffer[6] = dxs.d[9];
    }

    {
        // Forward mode differentiates the same synthesized method.
        // CHECK-NEXT: 6.0
        outputBuffer[7] = fwd_diff(apply<Square>)(Square(), diffPair(3.0, 1.0)).d;
    }
}

[Differentiable]
float squareWith<F : IDifferentiableFunc<float, float, float>>(F f, float x)
{
    return f(x, x);
}
