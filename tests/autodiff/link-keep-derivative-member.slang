//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// This is the only request for a derivative in the program. Looking up the
// derivative as a member must keep the witnesses used to differentiate sin,
// even though there is no higher-order invocation of the form fwd_diff(f).
[Differentiable]
float wave(float x)
{
    return sin(x);
}

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = wave.fwd_diff(diffPair(0.0, 1.0)).d;
    // CHECK: 1.0
}
