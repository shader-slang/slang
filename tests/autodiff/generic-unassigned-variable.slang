//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// A generic function can read a variable of a type parameter on a path that does not assign it,
// which is an error only for a type argument that holds a class reference. Until the type
// arguments are known, the body of such a function carries a `DeferredClassReferenceCheck` in
// front of the read, and forward- and reverse-mode differentiation pass it through.

[Differentiable]
T blend<T : IDifferentiable>(bool flag, T a)
{
    T result;
    if (flag)
        result = a;
    return result;
}

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 2.0
    outputBuffer[0] = blend<float>(true, 2.0);

    // CHECK-NEXT: 1.0
    outputBuffer[1] = fwd_diff(blend<float>)(true, diffPair(2.0, 1.0)).d;

    // CHECK-NEXT: 4.0
    var pair = diffPair(3.0, 0.0);
    bwd_diff(blend<float>)(true, pair, 4.0);
    outputBuffer[2] = pair.d;
}
