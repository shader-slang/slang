// Test that rint rounds halfway cases to the nearest even integer on targets that use the generic
// fallback (CPU and CUDA). See https://github.com/shader-slang/slang/issues/15268.

//TEST:COMPARE_COMPUTE(targets=cpu+cuda, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

static const float kInputs[16] = {
    0.5f, 1.5f, 2.5f, 3.5f, -0.5f, -1.5f, -2.5f, -3.5f,
    // 2^22 + 0.5, 2^23 - 1.5, 2^23 - 0.5 and its negation are the largest float halfway cases.
    4194304.5f, 8388606.5f, 8388607.5f, -8388607.5f,
    // Not halfway cases.
    2.4f, 2.6f, -2.6f, 8388609.0f,
};

[numthreads(16, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint i = dispatchThreadID.x;
    outputBuffer[i] = rint(kInputs[i]);
}

// CHECK: type: float
// CHECK-NEXT: {{^}}0.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}4.000000
// CHECK-NEXT: {{^}}-0.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-4.000000
// CHECK-NEXT: {{^}}4194304.000000
// CHECK-NEXT: {{^}}8388606.000000
// CHECK-NEXT: {{^}}8388608.000000
// CHECK-NEXT: {{^}}-8388608.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}3.000000
// CHECK-NEXT: {{^}}-3.000000
// CHECK-NEXT: {{^}}8388609.000000
