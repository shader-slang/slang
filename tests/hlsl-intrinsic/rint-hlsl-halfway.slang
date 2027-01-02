//TEST:COMPARE_COMPUTE(targets=dx12, filecheck-buffer=CHECK):-profile sm_6_2 -render-feature half,double -output-using-type

// On HLSL, `rint` of `float` and `half` lowers to `round`, and `rint` of `double` takes the
// fallback, which also calls `round`. This test runs the halfway cases, which all three must round
// to the nearest even integer.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[numthreads(8, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    // The halfway cases -3.5, -2.5, ..., 3.5, which all three types represent exactly
    uint i = dispatchThreadID.x;
    float x = float(int(i)) - 3.5;
    outputBuffer[i] = rint(x);
    outputBuffer[8 + i] = float(rint(half(x)));
    outputBuffer[16 + i] = float(rint(double(x)));
}

// CHECK: type: float

// `float`
// CHECK-NEXT: {{^}}-4.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^-?}}0.000000
// CHECK-NEXT: {{^}}0.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}4.000000

// `half`
// CHECK-NEXT: {{^}}-4.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^-?}}0.000000
// CHECK-NEXT: {{^}}0.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}4.000000

// `double`
// CHECK-NEXT: {{^}}-4.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^}}-2.000000
// CHECK-NEXT: {{^-?}}0.000000
// CHECK-NEXT: {{^}}0.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}2.000000
// CHECK-NEXT: {{^}}4.000000
