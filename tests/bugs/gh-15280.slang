//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type
//TEST:COMPARE_COMPUTE(targets=vk+cuda, filecheck-buffer=CHECK):-output-using-type -render-features half

// Regression test for shader-slang/slang#15280: the C++ target needs a unary `-` for the software
// `half` type and arithmetic, unary and comparison operators for `Vector<half, N>`.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    // With `tid.x == 0`: h == 2, a == (2, 2, 2, 2), b == (3, 3, 3, 3).
    half h = half(tid.x + 2);
    half4 a = half4(tid.x + 2);
    half4 b = half4(tid.x + 3);

    // CHECK: -2.0
    outputBuffer[0] = float(-h);
    // CHECK-NEXT: 5.0
    outputBuffer[1] = float((a + b * a - b).x);
    // CHECK-NEXT: -2.0
    outputBuffer[2] = float((-a).x);
    // CHECK-NEXT: 1.5
    outputBuffer[3] = float((b / a).x);
    // CHECK-NEXT: 1.0
    outputBuffer[4] = (a < b).x ? 1.0f : 0.0f;
    // CHECK-NEXT: 0.0
    outputBuffer[5] = (a == b).x ? 1.0f : 0.0f;
}
