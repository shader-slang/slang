// TODO(#14557): Remove `no-downstream-validation` when #14557 is fixed.
// NVRTC enables OptiX only for ray-tracing stages, so for this compute shader `OptixCoopVec` is undefined.
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target cuda -capability optix_coopvec -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=PTX): -target ptx -capability optix_coopvec -entry computeMain -stage compute
// PTX output requires NVRTC to find the OptiX headers for a compute stage (issue #14557).
// PTX: .entry computeMain
// CHECK: optixCoopVecOuterProductAccumulate({{.*}}, {{.*}}, (CUdeviceptr)(&({{.*}})), int(0), 32U)
// CHECK: optixCoopVecReduceSumAccumulate({{.*}}, (CUdeviceptr)(&({{.*}})), int(0))

RWByteAddressBuffer outerProductOutput;
RWByteAddressBuffer reduceSumOutput;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    CoopVec<half, 4> vecA;
    CoopVec<half, 8> vecB;

    for (int i = 0; i < vecA.getCount(); ++i)
        vecA[i] = half(i + 1);

    for (int i = 0; i < vecB.getCount(); ++i)
        vecB[i] = half(i + 1);

    coopVecOuterProductAccumulate(
        vecA,
        vecB,
        outerProductOutput,
        0,
        32,
        CoopVecMatrixLayout::TrainingOptimal,
        CoopVecComponentType::Float16,
    );

    coopVecReduceSumAccumulate(
        vecA,
        reduceSumOutput,
        0,
    );
}
