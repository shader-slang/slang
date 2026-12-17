// The HLSL `fma` intrinsic accepts only `double`, so the vector and matrix overloads of `fma`
// must not emit it for `float` and `half`. They lower to `mad` for these types and keep `fma`
// for `double`, as the scalar overload does.
// `slang-test` adds `-validate-with-downstream-compiler` to the HLSL lines, so FXC (`sm_5_1`)
// and DXC (`sm_6_2`) reject the output if `fma` is emitted for `float` or `half`.
// The runtime tests check the results. The `double` and `half` runs name their render features.
// Metal and WGSL have no `double`, so the `float` and `double` run skips them. The CPU targets have
// no render features, so they have their own line.

//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_5_1
//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_6_2 -DUSE_HALF

//TEST:COMPARE_COMPUTE(targets=all-metal-wgpu-cpu-llvm, filecheck-buffer=BUF):-output-using-type -render-feature double
//TEST:COMPARE_COMPUTE(targets=cpu+llvm, filecheck-buffer=BUF):-output-using-type
//TEST:COMPARE_COMPUTE(targets=vk+dx12+cuda, filecheck-buffer=BUF_HALF):-output-using-type -profile cs_6_2 -render-features half,double -Xslang -DUSE_HALF

//TEST_INPUT:ubuffer(data=[1.0 2.0 3.0 4.0], stride=4):name=input
RWStructuredBuffer<float> input;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=output
RWStructuredBuffer<float> output;

// The wrappers of the `float` and `half` calls come before `computeMain` and call `mad`. The FXC
// run has the two `float` wrappers, and the DXC run also has the two `half` wrappers.
// CHECK-NOT: fma(
// CHECK: mad(
// CHECK: mad(
// CHECK-NOT: fma(
// CHECK: void computeMain(
// CHECK: fma(
// CHECK: fma(

// Every call computes `v * v + v` for the inputs 1, 2, 3 and 4, so the results are 2, 6, 12
// and 20. The `float4`, `float2x2`, `double3` and `double2x2` results come first.
// BUF: type: float
// BUF-NEXT: 2.0
// BUF-NEXT: 6.0
// BUF-NEXT: 12.0
// BUF-NEXT: 20.0
// BUF-NEXT: 2.0
// BUF-NEXT: 6.0
// BUF-NEXT: 12.0
// BUF-NEXT: 20.0
// BUF-NEXT: 2.0
// BUF-NEXT: 6.0
// BUF-NEXT: 12.0
// BUF-NEXT: 2.0
// BUF-NEXT: 6.0
// BUF-NEXT: 12.0
// BUF-NEXT: 20.0

// The `half4` and `half2x2` results follow.
// BUF_HALF: type: float
// BUF_HALF-COUNT-15: {{^}}{{[0-9.]+}}{{$}}
// BUF_HALF-NEXT: 2.0
// BUF_HALF-NEXT: 6.0
// BUF_HALF-NEXT: 12.0
// BUF_HALF-NEXT: 20.0
// BUF_HALF-NEXT: 2.0
// BUF_HALF-NEXT: 6.0
// BUF_HALF-NEXT: 12.0
// BUF_HALF-NEXT: 20.0

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float4 f4 = float4(input[0], input[1], input[2], input[3]);
    float2x2 f2x2 = float2x2(input[0], input[1], input[2], input[3]);
    double3 d3 = double3(double(input[0]), double(input[1]), double(input[2]));
    double2x2 d2x2 = double2x2(double(input[0]), double(input[1]), double(input[2]), double(input[3]));

    float4 rf4 = fma(f4, f4, f4);
    float2x2 rf2x2 = fma(f2x2, f2x2, f2x2);
    double3 rd3 = fma(d3, d3, d3);
    double2x2 rd2x2 = fma(d2x2, d2x2, d2x2);

    for (int i = 0; i < 4; i++)
    {
        output[i] = rf4[i];
        output[4 + i] = rf2x2[i / 2][i % 2];
        output[11 + i] = float(rd2x2[i / 2][i % 2]);
    }
    for (int i = 0; i < 3; i++)
        output[8 + i] = float(rd3[i]);

#if defined(USE_HALF)
    half4 h4 = half4(half(input[0]), half(input[1]), half(input[2]), half(input[3]));
    half2x2 h2x2 = half2x2(half(input[0]), half(input[1]), half(input[2]), half(input[3]));
    half4 rh4 = fma(h4, h4, h4);
    half2x2 rh2x2 = fma(h2x2, h2x2, h2x2);
    for (int i = 0; i < 4; i++)
    {
        output[15 + i] = float(rh4[i]);
        output[19 + i] = float(rh2x2[i / 2][i % 2]);
    }
#endif
}
