//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// An element that an initializer list leaves out takes the default value of its type on every
// target: `none` for `Optional<T>`, a zero pair for `DifferentialPair<T>`, and the default of `T`
// for a `Conditional<T, true>`.

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

int show(Optional<int> value)
{
    return value.hasValue ? value.value : -1;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int seed = outputBuffer[0] + 1;

    Optional<int> partial[3] = { Optional<int>(seed) };
    // CHECK: 1
    outputBuffer[0] = show(partial[0]);
    // CHECK-NEXT: -1
    outputBuffer[1] = show(partial[1]);
    // CHECK-NEXT: -1
    outputBuffer[2] = show(partial[2]);

    Optional<int> empty[2] = {};
    // CHECK-NEXT: -1
    outputBuffer[3] = show(empty[1]);

    DifferentialPair<float> pairs[2] = { diffPair(float(seed), 2.0) };
    // CHECK-NEXT: 3
    outputBuffer[4] = int(pairs[0].p + pairs[0].d);
    // CHECK-NEXT: 0
    outputBuffer[5] = int(pairs[1].p + pairs[1].d);

    Conditional<float, true> conditionals[2] = { Conditional<float, true>(float(seed) + 4.0) };
    // CHECK-NEXT: 5
    outputBuffer[6] = int(conditionals[0].get().value);
    // CHECK-NEXT: 0
    outputBuffer[7] = int(conditionals[1].get().value);
}
