// Verify that `Array.map` with a differentiable function object propagates derivatives from the
// elements of the source array to the elements of the result, in forward and reverse mode. An
// array of at most 8 elements is built with one statement per element and a larger one with a
// loop, so the test differentiates both kinds of code.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -Xslang -experimental-feature

// CHECK: type: float
// CHECK-NEXT: 650.0
// CHECK-NEXT: 2.0
// CHECK-NEXT: 8.0
// CHECK-NEXT: 20.0
// CHECK-NEXT: 2.0
// CHECK-NEXT: 24.0
// CHECK-NEXT: 156.0
// CHECK-NEXT: 6.0
// CHECK-NEXT: 18.0
// CHECK-NEXT: 4.0
// CHECK-NEXT: 6.0
// CHECK-NEXT: 0.5
// CHECK-NEXT: 6.0
// CHECK-NEXT: 6.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 432.0

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer

import slang.functional;

RWStructuredBuffer<float> outputBuffer;

/// Computes `x * x`.
struct Square : IDifferentiableFunc<float, float>
{
    [Differentiable]
    float operator()(float x) { return x * x; }
}

/// Computes `factor * x`. Differentiation treats `factor` as a constant.
struct Scale : IDifferentiableFunc<float, float>
{
    float factor;

    [Differentiable]
    [NoDiffThis]
    float operator()(float x) { return factor * x; }
}

/// Computes `x * x * x`. `[PreferCheckpoint]` makes reverse mode store the values of each call
/// instead of computing them again, so a call in a loop needs storage for every iteration.
struct Cube : IDifferentiableFunc<float, float>
{
    [Differentiable]
    [PreferCheckpoint]
    float operator()(float x) { return x * x * x; }
}

/// Computes the squared length of a vector, so the element type of the result differs from the
/// element type of the source.
struct LengthSquared : IDifferentiableFunc<float, float2>
{
    [Differentiable]
    float operator()(float2 v) { return dot(v, v); }
}

/// Returns the sum of the squares of 4 elements. The mapped array is built without a loop.
[Differentiable]
float sumOfSquares4(float[4] xs)
{
    let ys = xs.map(Square());
    return ys[0] + ys[1] + ys[2] + ys[3];
}

/// Returns the sum of the squares of 12 elements. The mapped array is built with a loop.
[Differentiable]
float sumOfSquares12(float[12] xs)
{
    let ys = xs.map(Square());
    float sum = 0;
    for (int i = 0; i < 12; i++)
        sum += ys[i];
    return sum;
}

/// Returns the sum of the cubes of 12 elements. Reverse mode stores the values of the 12 calls.
[Differentiable]
float sumOfCubes12(float[12] xs)
{
    let ys = xs.map(Cube());
    float sum = 0;
    for (int i = 0; i < 12; i++)
        sum += ys[i];
    return sum;
}

/// Returns `factor` times the sum of the squares, computed with two chained `map` calls.
[Differentiable]
float sumOfScaledSquares(float[3] xs, no_diff float factor)
{
    let ys = xs.map(Square()).map(Scale(factor));
    return ys[0] + ys[1] + ys[2];
}

/// Returns the sum of the squared lengths of the vectors.
[Differentiable]
float sumOfSquaredLengths(float2[2] vs)
{
    let lengths = vs.map(LengthSquared());
    return lengths[0] + lengths[1];
}

/// Returns the sum of the squares of 4 elements. The call names the generic arguments of `map`,
/// which both the differentiable `map` and the one that does not propagate derivatives accept.
[Differentiable]
float sumOfSquaresExplicit(float[4] xs)
{
    let ys = xs.map<float, Square>(Square());
    return ys[0] + ys[1] + ys[2] + ys[3];
}

/// Returns the sum of `function` applied to every element. The function object is a generic
/// parameter, so `map` is resolved before the type of the function object is known.
[Differentiable]
float sumOfMapped<F : IDifferentiableFunc<float, float>>(float[12] xs, F function)
{
    let ys = xs.map(function);
    float sum = 0;
    for (int i = 0; i < 12; i++)
        sum += ys[i];
    return sum;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    float[4] four = { 1.0, 2.0, 3.0, 4.0 };
    float[4] fourOnes = { 1.0, 1.0, 1.0, 1.0 };
    float[12] twelve;
    float[12] twelveOnes;
    for (int i = 0; i < 12; i++)
    {
        twelve[i] = float(i + 1);
        twelveOnes[i] = 1.0;
    }

    outputBuffer[0] = sumOfSquares12(twelve);

    {
        var pair = diffPair(four);
        bwd_diff(sumOfSquares4)(pair, 1.0);
        outputBuffer[1] = pair.d[0];
        outputBuffer[2] = pair.d[3];
        outputBuffer[3] = fwd_diff(sumOfSquares4)(diffPair(four, fourOnes)).d;
    }

    {
        var pair = diffPair(twelve);
        bwd_diff(sumOfSquares12)(pair, 1.0);
        outputBuffer[4] = pair.d[0];
        outputBuffer[5] = pair.d[11];
        outputBuffer[6] = fwd_diff(sumOfSquares12)(diffPair(twelve, twelveOnes)).d;
    }

    {
        float[3] three = { 1.0, 2.0, 3.0 };
        var pair = diffPair(three);
        bwd_diff(sumOfScaledSquares)(pair, 3.0, 1.0);
        outputBuffer[7] = pair.d[0];
        outputBuffer[8] = pair.d[2];
    }

    {
        float2[2] vectors = { float2(1.0, 2.0), float2(3.0, 4.0) };
        var pair = diffPair(vectors);
        bwd_diff(sumOfSquaredLengths)(pair, 1.0);
        outputBuffer[9] = pair.d[0].y;
        outputBuffer[10] = pair.d[1].x;
    }

    {
        var pair = diffPair(twelve);
        bwd_diff(sumOfMapped)(pair, Scale(0.5), 1.0);
        outputBuffer[11] = pair.d[11];
        outputBuffer[12] = fwd_diff(sumOfMapped)(diffPair(twelve, twelveOnes), Scale(0.5)).d;
    }

    {
        var pair = diffPair(four);
        bwd_diff(sumOfSquaresExplicit)(pair, 1.0);
        outputBuffer[13] = pair.d[2];
    }

    {
        var pair = diffPair(twelve);
        bwd_diff(sumOfCubes12)(pair, 1.0);
        outputBuffer[14] = pair.d[0];
        outputBuffer[15] = pair.d[11];
    }
}
