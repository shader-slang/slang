// The HLSL `fma` intrinsic accepts only `double` operands. The scalar `fma` emits a wrapper
// function that calls `mad` for `half` and `float`, and the `fma` intrinsic itself for `double`.

//TEST:SIMPLE(filecheck=CHECK): -stage compute -entry computeMain -target hlsl -profile sm_6_2
//TEST:SIMPLE(filecheck=CHECK-MAD): -stage compute -entry computeMain -target hlsl -profile sm_6_2

RWStructuredBuffer<half> outputHalf;
RWStructuredBuffer<float> outputFloat;
RWStructuredBuffer<double> outputDouble;

// CHECK-NOT: double fma_
// CHECK-DAG: half [[FMA_HALF:fma_[0-9]+]](half
// CHECK-DAG: float [[FMA_FLOAT:fma_[0-9]+]](float
// CHECK-NOT: double fma_

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    // CHECK: outputHalf_0[int(0)] = [[FMA_HALF]](
    half h = half(tid.x);
    outputHalf[0] = fma(h, h, h);

    // CHECK: outputFloat_0[int(0)] = [[FMA_FLOAT]](
    float f = float(tid.x);
    outputFloat[0] = fma(f, f, f);

    // CHECK: outputDouble_0[int(0)] = (fma(
    double d = double(tid.x);
    outputDouble[0] = fma(d, d, d);
}

// The wrapper functions for `half` and `float` are the only callers of `mad`.
// CHECK-MAD-COUNT-2: return mad(
