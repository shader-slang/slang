// The scalar `fma` emits the HLSL `fma` intrinsic for `double`. `__isFloat` is true for every
// floating-point type, so a `__isFloat` test would send `double` to `mad` instead. The runtime
// tests check the result of `fma` on every target that supports `double`.
// `slang-test` adds `-validate-with-downstream-compiler` to the HLSL lines.

//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_5_1
//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_6_2

// Metal and WGSL have no `double`. The CPU targets have no render features, so they have their own line.
//TEST:COMPARE_COMPUTE(targets=all-metal-wgpu-cpu-llvm, filecheck-buffer=BUF):-output-using-type -render-feature double
//TEST:COMPARE_COMPUTE(targets=cpu+llvm, filecheck-buffer=BUF):-output-using-type

//TEST_INPUT:ubuffer(data=[2.0 3.0 0.5], stride=4):name=input
RWStructuredBuffer<float> input;

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=8):out,name=output
RWStructuredBuffer<double> output;

// CHECK: output_0[int(0)] = (fma(
// CHECK-NOT: mad(

// The result is 2.0 * 3.0 + 0.5.
// BUF: type: double
// BUF-NEXT: 6.5

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    double a = double(input[0]);
    double b = double(input[1]);
    double c = double(input[2]);
    output[0] = fma(a, b, c);
}
