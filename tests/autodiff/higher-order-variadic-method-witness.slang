//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type
//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<float> outputBuffer;

interface IProduct
{
    [Differentiable]
    float product<each T>(float x, expand each T factors) where T == float;
}

struct Product : IProduct
{
    [Differentiable]
    [NoDiffThis]
    float product<each T>(float x, expand each T factors) where T == float
    {
        float result = x * x;
        expand result = result * (each factors);
        return result;
    }
}

[Differentiable]
float square<P : IProduct>(no_diff P p, float x)
{
    return p.product(x);
}

[Differentiable]
float cube<P : IProduct>(no_diff P p, float x)
{
    return p.product(x, x);
}

[Differentiable]
float cubeSlope<P : IProduct>(no_diff P p, float x)
{
    return fwd_diff(cube<P>)(p, diffPair(x, 1.0)).d;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    Product p;
    let x = diffPair(3.0, 1.0);
    let nested = diffPair(x, diffPair(1.0, 0.0));
    // An empty pack still needs a witness for the second derivative of x*x.
    outputBuffer[0] = fwd_diff(fwd_diff(square<Product>))(p, nested).d.d;
    // Check both derivatives of x*x*x at 3 with one pack element.
    outputBuffer[1] = fwd_diff(cube<Product>)(p, x).d;
    outputBuffer[2] = fwd_diff(fwd_diff(cube<Product>))(p, nested).d.d;
    var dx = diffPair(3.0);
    bwd_diff(cubeSlope<Product>)(p, dx, 1.0);
    outputBuffer[3] = dx.d;
    // CHECK: {{^}}2.000000{{$}}
    // CHECK-NEXT: {{^}}27.000000{{$}}
    // CHECK-NEXT: {{^}}18.000000{{$}}
    // CHECK-NEXT: {{^}}18.000000{{$}}
}
