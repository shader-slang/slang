//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK):-cpu -xslang -std -xslang legacy -output-using-type
//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK):-cpu -xslang -std -xslang 2025 -output-using-type
//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK):-cpu -xslang -std -xslang 2026 -output-using-type
//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK):-cpu -xslang -std -xslang 202c -output-using-type

// Accessing `.fwd_diff` uses the callable's differentiability information for boxed parameters
// and results. The output checks the primal value, a tangent through both boxed calls, and
// the reverse derivative of the function that combines them.

// The compiler uses this refinement of `IDifferentiable` when building derivative signatures
// that use `dyn IValue`. The test reads the boxed float through the differentiable `get`
// requirement.
interface IValue : IDifferentiable
{
    [Differentiable]
    float get();
}

// This implementation passes the float through unchanged, so both derivative checks expect 1.
struct Value : IValue
{
    float value;

    [Differentiable]
    __init(float value)
    {
        this.value = value;
    }

    [Differentiable]
    float get()
    {
        return value;
    }
}

[Differentiable]
dyn IValue makeBox(float value)
{
    return Value(value);
}

[Differentiable]
float readBox(dyn IValue value)
{
    return value.get();
}

[Differentiable]
float evaluate(float value)
{
    dyn IValue boxed = makeBox(value);
    return readBox(boxed);
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0], stride=4)
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = makeBox.fwd_diff(diffPair(3.0, 1.0)).p.get();
    outputBuffer[1] = readBox.fwd_diff(makeBox.fwd_diff(diffPair(3.0, 1.0))).d;
    var pair = diffPair(3.0, 0.0);
    bwd_diff(evaluate)(pair, 1.0);
    outputBuffer[2] = pair.d;
}

// CHECK: type: float
// CHECK-NEXT: {{^3\.000000$}}
// CHECK-NEXT: {{^1\.000000$}}
// CHECK-NEXT: {{^1\.000000$}}
