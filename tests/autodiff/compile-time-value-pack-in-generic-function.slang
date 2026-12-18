//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// A differentiable generic function names a type whose pack of generic arguments has a `countof`
// element. `countof` lowers to an ordinary instruction, so the compile-time pack of
// `Dims<countof(E), 2>` sits in the body of `cube` until the function is specialized. The
// autodiff passes have no case for a compile-time pack, so the function can be differentiated
// only if specialization has moved the pack out of its body.

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

// A value with a compile-time pack of dimensions `D`. `data` has one element for each
// dimension, so the layout of the struct depends on `D`.
struct Dims<let each D : int> : IDifferentiable
{
    float data[countof(D)];

    // Returns the sum of the dimensions.
    int sum()
    {
        int s = 0;
        expand (s += each D);
        return s;
    }
}

// Returns `x * x * x` plus the sum of the dimensions `(countof(E), 2)`.
[Differentiable]
float cube<let each E : int>(float x)
{
    Dims<countof(E), 2> d;
    d.data[0] = x;
    d.data[1] = x * x;
    return d.data[0] * d.data[1] + float(d.sum());
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    // 2^3 + (3 + 2)
    // CHECK: 13.0
    outputBuffer[0] = cube<4, 5, 6>(2.0);

    // 3 * 2^2
    // CHECK-NEXT: 12.0
    outputBuffer[1] = fwd_diff(cube<4, 5, 6>)(diffPair(2.0, 1.0)).d;

    var x = diffPair(2.0);
    bwd_diff(cube<4, 5, 6>)(x, 1.0);
    // CHECK-NEXT: 12.0
    outputBuffer[2] = x.d;
}
