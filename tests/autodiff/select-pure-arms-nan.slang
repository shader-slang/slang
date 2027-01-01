//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// A scalar conditional in a differentiable function must keep per-arm control flow. When the
// unselected arm overflows to infinity (x*x*x at x = 1e30), an eager `select` lets reverse-mode
// autodiff multiply the zero gradient of that arm by its non-finite primal values, producing NaN
// instead of the selected arm's derivative.

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[Differentiable]
float f(float x)
{
    return x > 0.0 ? x : x * x * x;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    {
        DifferentialPair<float> dpa = diffPair(1.0);
        __bwd_diff(f)(dpa, 1.0);
        outputBuffer[0] = dpa.d;
    }
    {
        DifferentialPair<float> dpa = diffPair(1e30);
        __bwd_diff(f)(dpa, 1.0);
        outputBuffer[1] = dpa.d;
    }
    {
        DifferentialPair<float> dpa = diffPair(-2.0);
        __bwd_diff(f)(dpa, 1.0);
        outputBuffer[2] = dpa.d;
    }

    // CHECK: type: float
    // CHECK-NEXT: 1
    // CHECK-NEXT: 1
    // CHECK-NEXT: 12
}
