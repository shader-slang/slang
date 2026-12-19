//TEST:SIMPLE(filecheck=CHECK): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CHECK_CALLABLE): -target cuda -entry callableMain -stage callable -line-directive-mode none
//TEST:SIMPLE(filecheck=CHECK_CALLABLE_NOT): -target cuda -entry callableMain -stage callable -line-directive-mode none
//TEST:SIMPLE(filecheck=CHECK_NOCONFLICT): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CHECK_PTX): -target ptx -entry computeMain -stage compute

// Edge cases for `[noinline]` on the CUDA target. The decoration must survive the shapes an
// ordinary `__device__` function can take (generic specializations, struct methods, interface
// requirement implementations) and must stay off functions the emitter classifies as something
// other than an ordinary device function (call-graph roots). The rest of the classification
// matrix is pinned by the sibling tests: `noinline.slang` covers `[CudaKernel]`, entry points
// and `[CudaDeviceExport]`; `noinline-cuda-host.slang` covers `[CudaHost]`. Every helper below
// is called more than once, matching `noinline.slang`'s deliberate pattern (the sibling
// documents single-call-site inlining dropping its ptx witness); for this file's ptx witness
// the load-bearing constraint is the runtime arguments documented at genHelper below.

RWStructuredBuffer<int> outputBuffer;

// Every specialization of a generic function carries its own copy of the decorations, so each
// instantiated body must keep the specifier. The call sites use runtime (non-constant)
// arguments because with constant arguments this generic's specializations disappear from the
// PTX — the downstream NVVM path folds them away, so the ptx arm's .func witness would fail
// even though the emitted CUDA still carries the specifiers.
[noinline]
T genHelper<T:IFloat>(T x)
{
    return x + T(1);
}
// CHECK-DAG: {{^}}static __device__ __noinline__ float genHelper
// CHECK-DAG: {{^}}static __device__ __noinline__ double genHelper

// A struct method takes the same ordinary-device path as a free function, so the specifier
// must appear on it too, while the attribute-less method next to it stays unmarked.
struct Helper
{
    [noinline]
    int method(int x) { return x + 2; }

    int plainMethod(int x) { return x * 2; }
};
// CHECK-DAG: {{^}}static __device__ __noinline__ int Helper_method
// CHECK-DAG: {{^}}static __device__ int Helper_plainMethod

// An interface requirement implementation is reached through a witness table at its call site,
// but the lowered body is still an ordinary device function and must keep the specifier.
interface IHelper
{
    int help(int x);
}

struct Impl : IHelper
{
    [noinline]
    int help(int x) { return x + 11; }
};
// CHECK-DAG: {{^}}static __device__ __noinline__ int Impl_help

// `[ForceInline]` wins over `[noinline]`: the body is inlined into both call sites below, so the
// `[noinline]` request never becomes observable. What the CHECK_NOCONFLICT arm pins is the
// attribute contract — that no `__noinline__` specifier lands on this function — and
// deliberately not the body's fate, since whether the inliner keeps or drops a force-inlined
// body is an implementation detail this test should not pin.
[noinline]
[ForceInline]
int conflicting(int x)
{
    return x + 3;
}

// A callable-stage entry point is a call-graph root while it is compiled as the entry point,
// so the CHECK_CALLABLE arm must see it without the specifier; the same function compiled as an
// ordinary function (the CHECK arm selects the compute entry point) must gain it. The two arms
// together pin that the classification, not the attribute, decides.
[noinline]
[shader("callable")]
void callableMain(inout int payload)
{
    payload = payload + 1;
}
// CHECK-DAG: {{^}}static __device__ __noinline__ void callableMain

[numthreads(1, 1, 1)]
[shader("compute")]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float f = float(tid.x);
    double d = double(tid.y);
    Helper h;
    Impl i;
    IHelper ih = i;
    outputBuffer[0] =
        int(genHelper(f)) + int(genHelper(d)) + h.method(1) + h.plainMethod(2) + ih.help(3);
    outputBuffer[1] =
        int(genHelper(f)) + int(genHelper(d)) + h.method(4) + h.plainMethod(5) + ih.help(6);
    outputBuffer[2] = conflicting(int(tid.x)) + conflicting(int(tid.y));
    int p = int(tid.x);
    callableMain(p);
    callableMain(p);
    outputBuffer[3] = p;
}
// CHECK: {{^}}extern "C" __global__ void computeMain

// CHECK_CALLABLE: {{^}}extern "C" __device__ void __direct_callable__callableMain

// CHECK_CALLABLE_NOT-NOT: __noinline__

// CHECK_NOCONFLICT-NOT: __noinline__ {{.*}}conflicting

// The ptx arm compiles the emitted CUDA through NVRTC, so an invalid specifier sequence fails
// here rather than being silently accepted, and the `.func` witnesses the specifier taking
// effect: without `__noinline__` the helper is inlined and no `.func` is emitted at all.
// CHECK_PTX: {{^}}.func{{.*}}genHelper
// CHECK_PTX: {{^}}.visible .entry computeMain
