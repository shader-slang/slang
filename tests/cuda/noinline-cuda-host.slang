//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CHECK_ABSENT,no-downstream-validation): -target cuda -entry computeMain -stage compute -line-directive-mode none

// `no-downstream-validation`: the emitted source contains a `[CudaHost]` function, and NVRTC
// rejects `__host__` outright ("not allowed in JIT mode"), so the arms check the emitted text
// without compiling it downstream. For the same reason the kernel-to-host calls below never
// actually run anywhere: Slang accepts a kernel calling a `[CudaHost]` function, but the emitted
// CUDA — a `__global__` entry point calling a `__host__` function — would be rejected by any
// CUDA compiler. The calls exist only to keep `hostFunc` reachable, since a function nothing
// calls is not emitted at all.
//
// This file pins how `[noinline]` interacts with the host branch of the CUDA function
// classification. `emitFunctionPreambleImpl` handles `__host__` before it looks for the
// noinline decoration, so a `[CudaHost]` function is emitted without `__noinline__` today,
// while an ordinary device function in the same translation unit keeps it. Whether `__host__
// __noinline__` should be honored is an open question on issue #12620; the rest of the
// classification matrix is pinned by the sibling `noinline.slang` ([CudaKernel], entry points,
// `[CudaDeviceExport]`) and `noinline-edge-cases.slang` (the remaining ordinary-device shapes).
// When the open question is decided, this test changes in the same commit as the emitter.

RWStructuredBuffer<int> outputBuffer;

// CHECK-DAG: {{^}}__host__ int hostFunc
[CudaHost]
[noinline]
int hostFunc(int x)
{
    return x + 7;
}

// CHECK-DAG: {{^}}static __device__ __noinline__ int deviceFunc
[noinline]
int deviceFunc(int x)
{
    return x + 3;
}

[numthreads(1, 1, 1)]
[shader("compute")]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    outputBuffer[0] = deviceFunc(int(tid.x)) + deviceFunc(int(tid.y));
    outputBuffer[1] = hostFunc(int(tid.x)) + hostFunc(int(tid.y));
}
// CHECK: {{^}}extern "C" __global__ void computeMain

// CHECK_ABSENT-NOT: __noinline__ {{.*}}hostFunc
