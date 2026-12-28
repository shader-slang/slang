//TEST:COMPARE_COMPUTE(targets=cuda, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE(filecheck=CUDA):-target cuda -entry computeMain -stage compute

// On CUDA, `rint` lowers to the `rint` functions of the CUDA math library, which round halfway
// cases to the nearest even integer, instead of the generic fallback, which calls `round`. The
// vector `rint` applies the scalar one to its elements.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0  0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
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
    outputBuffer[24 + i] = rint(float2(x, -x)).y;
}

// The kernel calls the `rint` function of each type and no `round` function.
// CUDA: void computeMain(
// CUDA-NOT: _round(
// CUDA: F32_rint(
// CUDA-NOT: _round(
// CUDA: F16_rint(
// CUDA-NOT: _round(
// CUDA: F64_rint(
// CUDA-NOT: _round(
// CUDA: F32_rint(
// CUDA-NOT: _round(

// CHECK: type: float

// `float`
// CHECK-NEXT: {{^}}-4.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-0.000000{{$}}
// CHECK-NEXT: {{^}}0.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}4.000000{{$}}

// `half`
// CHECK-NEXT: {{^}}-4.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-0.000000{{$}}
// CHECK-NEXT: {{^}}0.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}4.000000{{$}}

// `double`
// CHECK-NEXT: {{^}}-4.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-0.000000{{$}}
// CHECK-NEXT: {{^}}0.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}4.000000{{$}}

// `float2`, with the halfway cases negated
// CHECK-NEXT: {{^}}4.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}2.000000{{$}}
// CHECK-NEXT: {{^}}0.000000{{$}}
// CHECK-NEXT: {{^}}-0.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-2.000000{{$}}
// CHECK-NEXT: {{^}}-4.000000{{$}}
