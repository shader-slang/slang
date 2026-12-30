// Both registrations refer to a primal in core and a derivative in the supplement.
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    let forwardResult = fwd_diff(radians)(diffPair(0.0, 1.0));
    outputBuffer[0] = forwardResult.d; // CHECK: 0.017453

    var backwardInput = diffPair(0.0, 0.0);
    bwd_diff(radians)(backwardInput, 1.0);
    outputBuffer[1] = backwardInput.d; // CHECK: 0.017453
}
