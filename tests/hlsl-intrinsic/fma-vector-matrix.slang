// The HLSL `fma` intrinsic accepts only `double`, so the vector and matrix overloads of `fma`
// must not emit it for `float` and `half`. They lower to `mad` for these types and keep `fma`
// for `double`, as the scalar overload does.
// `slang-test` adds `-validate-with-downstream-compiler` to the HLSL lines, so FXC (`sm_5_1`)
// and DXC (`sm_6_2`) reject the output if `fma` is emitted for these types.

//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_5_1 -DNO_HALF
//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_6_2

RWStructuredBuffer<float> output;

// The wrappers of the `float` and `half` calls come before `computeMain` and call `mad`.
// CHECK-NOT: fma(
// CHECK: void computeMain(
// CHECK: float(fma(
// CHECK: float(fma(

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float v = float(tid.x);
    float4 f4 = float4(v);
    float2x2 f2x2 = float2x2(v, v, v, v);
    output[0] = fma(f4, f4, f4).x;
    output[1] = fma(f2x2, f2x2, f2x2)[0][0];

    double dv = double(tid.x);
    double3 d3 = double3(dv);
    double2x2 d2x2 = double2x2(dv, dv, dv, dv);
    output[2] = float(fma(d3, d3, d3).x);
    output[3] = float(fma(d2x2, d2x2, d2x2)[0][0]);

#ifndef NO_HALF
    half hv = half(tid.x);
    half4 h4 = half4(hv);
    half2x2 h2x2 = half2x2(hv, hv, hv, hv);
    output[4] = float(fma(h4, h4, h4).x);
    output[5] = float(fma(h2x2, h2x2, h2x2)[0][0]);
#endif
}
