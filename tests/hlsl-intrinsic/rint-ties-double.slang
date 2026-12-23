// Test that rint rounds halfway cases of double values to the nearest even integer on targets
// that use the generic fallback (CPU and CUDA). See https://github.com/shader-slang/slang/issues/15268.

//TEST:COMPARE_COMPUTE(targets=cpu+cuda, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=8):out,name=outputBuffer
RWStructuredBuffer<double> outputBuffer;

static const double kInputs[16] = {
    0.5l, 1.5l, 2.5l, 3.5l, -0.5l, -1.5l, -2.5l, -3.5l,
    // 2^51 + 0.5, 2^52 - 1.5, 2^52 - 0.5 and its negation are the largest double halfway cases.
    2251799813685248.5l, 4503599627370494.5l, 4503599627370495.5l, -4503599627370495.5l,
    // Not halfway cases.
    2.4l, 2.6l, -2.6l, 4503599627370497.0l,
};

[numthreads(16, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint i = dispatchThreadID.x;
    outputBuffer[i] = rint(kInputs[i]);
}

// CHECK: type: double
// CHECK-NEXT: {{^}}0.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}4.000000
// CHECK-NEXT: {{^}}-0.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-4.000000
// CHECK-NEXT: {{^}}2251799813685248.000000
// CHECK-NEXT: {{^}}4503599627370494.000000
// CHECK-NEXT: {{^}}4503599627370496.000000
// CHECK-NEXT: {{^}}-4503599627370496.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}3.000000
// CHECK-NEXT: {{^}}-3.000000
// CHECK-NEXT: {{^}}4503599627370497.000000
