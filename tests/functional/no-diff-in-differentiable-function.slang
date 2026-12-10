// Verify that a differentiable function can call `map` and `generate` under `no_diff`. The
// array operations are not differentiable functions, so the arrays they produce contribute the
// value of the function and nothing to its derivative.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -Xslang -experimental-feature

// CHECK: type: float
// CHECK-NEXT: 126.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 126.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 3.0
// CHECK-NEXT: 12.0
// CHECK-NEXT: 1.0
// CHECK-NEXT: 1.0

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer

import slang.functional;

RWStructuredBuffer<float> outputBuffer;

float square(float value)
{
    return value * value;
}

// Computes `3 * x + 30 * x * x`. The squares come from `map`, so only `3 * x` is differentiated.
[Differentiable]
float sumWithMappedByFunction(float x)
{
    Array<float, 4> values = { x, 2 * x, 3 * x, 4 * x };
    let squares = no_diff values.map(square);
    return 3 * x + squares[0] + squares[1] + squares[2] + squares[3];
}

// Computes the same value as `sumWithMappedByFunction`, with the squares coming from a lambda,
// so again only `3 * x` is differentiated.
[Differentiable]
float sumWithMappedByLambda(float x)
{
    Array<float, 4> values = { x, 2 * x, 3 * x, 4 * x };
    let squares = no_diff values.map((float value) => value * value);
    return 3 * x + squares[0] + squares[1] + squares[2] + squares[3];
}

// Computes `x + 0 + 2 + 4 + 6`.
[Differentiable]
float sumWithGenerated(float x)
{
    let generated = no_diff Array<float, 4>.generate((int index) => float(index * 2));
    return x + generated[0] + generated[1] + generated[2] + generated[3];
}

// Writes three values for each function above, in order: its value, its forward derivative,
// and its reverse derivative.
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    let byFunction = fwd_diff(sumWithMappedByFunction)(diffPair(2.0f, 1.0f));
    outputBuffer[0] = byFunction.p;
    outputBuffer[1] = byFunction.d;
    var byFunctionPair = diffPair(2.0f);
    bwd_diff(sumWithMappedByFunction)(byFunctionPair, 1.0f);
    outputBuffer[2] = byFunctionPair.d;

    let byLambda = fwd_diff(sumWithMappedByLambda)(diffPair(2.0f, 1.0f));
    outputBuffer[3] = byLambda.p;
    outputBuffer[4] = byLambda.d;
    var byLambdaPair = diffPair(2.0f);
    bwd_diff(sumWithMappedByLambda)(byLambdaPair, 1.0f);
    outputBuffer[5] = byLambdaPair.d;

    let generated = fwd_diff(sumWithGenerated)(diffPair(0.0f, 1.0f));
    outputBuffer[6] = generated.p;
    outputBuffer[7] = generated.d;
    var generatedPair = diffPair(0.0f);
    bwd_diff(sumWithGenerated)(generatedPair, 1.0f);
    outputBuffer[8] = generatedPair.d;
}
