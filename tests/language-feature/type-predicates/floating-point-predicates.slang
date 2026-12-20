// `__isHalf`, `__isFloat` and `__isDouble` are each true for exactly one floating-point type, and
// `__isFloatingPoint` is true for all three. Each predicate looks through a vector or a matrix and
// classifies the element type.

//TEST:COMPARE_COMPUTE(targets=cpp, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// Returns one bit for each predicate that is true for `T`:
// 1 = `__isHalf`, 2 = `__isFloat`, 4 = `__isDouble`, 8 = `__isFloatingPoint`.
int classify<T>()
{
    int mask = 0;
    if (__isHalf<T>())
        mask |= 1;
    if (__isFloat<T>())
        mask |= 2;
    if (__isDouble<T>())
        mask |= 4;
    if (__isFloatingPoint<T>())
        mask |= 8;
    return mask;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 9
    outputBuffer[0] = classify<half>();
    // CHECK-NEXT: 10
    outputBuffer[1] = classify<float>();
    // CHECK-NEXT: 12
    outputBuffer[2] = classify<double>();
    // CHECK-NEXT: 0
    outputBuffer[3] = classify<int>();
    // CHECK-NEXT: 9
    outputBuffer[4] = classify<vector<half, 3>>();
    // CHECK-NEXT: 10
    outputBuffer[5] = classify<float3x3>();
    // CHECK-NEXT: 12
    outputBuffer[6] = classify<vector<double, 2>>();
    // CHECK-NEXT: 0
    outputBuffer[7] = classify<bool>();
}
