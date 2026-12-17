// The scalar `fma` emits the HLSL `fma` intrinsic for `double`. `__isFloat` is true for every
// floating-point type, so a `__isFloat` test would send `double` to `mad` instead.
// `slang-test` adds `-validate-with-downstream-compiler` to the HLSL lines.

//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_5_1
//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_6_2

RWStructuredBuffer<double> output;

// CHECK: output_0[int(0)] = (fma(
// CHECK-NOT: mad(

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    double d = double(tid.x);
    output[0] = fma(d, d, d);
}
