//TEST:SIMPLE(filecheck=CHECK):-target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=NOCOPY):-target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CPP):-target cpp -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=PTX):-target ptx -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SNAPSHOT):-target cuda -entry snapshotMain -stage compute -line-directive-mode none

// Regression test for shader-slang/slang#14872: a struct read through a ConstantBuffer
// and passed by value to a [noinline] callee must reach the callee by address, with no
// per-thread copy of the whole struct into local memory.
//
// The ConstantBuffer here is created through a reinterpret-cast intrinsic so it cannot be
// forwarded as an entry-point uniform. That is what makes the shape non-forwardable: a plain
// `ConstantBuffer<Params> gParams;` global gets forwarded by the compiler and would not
// exercise this path (see the `cuda-forward-uniform-*` family for the forwardable side).
//
// Buffer lowering materializes the whole-struct immutable load into a temp var that the
// by-value-to-borrow pass no longer recognizes as a load from an immutable address, and
// `undoParameterCopy` has already run by the time the temp exists. The callee then receives
// `&temp` — an NVRTC local-memory copy of the struct — instead of the buffer pointer.
//
// Three shapes from the report, each pinned to pass the buffer pointer (or a field address
// inside it) directly:
//   - `distanceToPlanes_0`: struct passed by value as an ordinary parameter,
//   - `Params_method_0`: [noinline] member method called on the buffer struct (`this`),
//   - `arraySum_0`: an array field of the buffer struct passed by value.
// The `NOCOPY` arm asserts no whole-struct immutable-load temp anywhere; its positive anchor
// makes the `NOCOPY-NOT` directives cover anchor-to-end even under FileCheck builds that
// treat a NOT-only prefix differently.
//
// The `CPP` arm pins the same three shapes for the CPU target, which shares the re-run's
// gate. The CPU pipeline routes buffer access through bit-casts and kernel-context
// specialization rather than storage casts, so it does not reproduce the copy; the arm
// guards the CPU side against regressing to one. It is GPU-free like the CUDA arms.
//
// The `METAL` arm pins the same three shapes for the Metal target, which shares the re-run's
// gate and materializes the same temps for these shapes; like the CUDA arms it is a
// compile-only filecheck, GPU-free.
//
// The `PTX` arm pins the PTX target, whose codegen is the direct surface the reporter
// measured (the copy shows up as `st.local` spilling): the callee must take the buffer
// pointer and no struct may spill to local memory.
//
// The `SNAPSHOT` arm pins the other side of the re-run's placement: a local struct is not an
// immutable location, so the by-value-to-borrow pass must keep passing a snapshot copy of it.
// The re-run dissolves load-initialized temp call-arg vars (both the `[TempCallArgImmutableVar]`
// and `[TempCallArgVar]` decorations match; only the former still exists at this point in the
// pipeline), so if it ever moves after the borrow pass, this arm's snapshot temp is dissolved
// too and the check fails.

struct LaunchParams
{
    uint64_t slots[32];
};

uniform LaunchParams gLaunch;

__target_intrinsic(cuda, "reinterpret_cast<$TR>($0)")
__target_intrinsic(cpp, "reinterpret_cast<$TR>($0)")
ConstantBuffer<T> bufferAt<T>(uint64_t address);

struct Params
{
    float4x4 transform;
    float4 planes[4];
    float2 scale;
    uint planeCount;

    [noinline]
    float method(float3 p)
    {
        return scale.x + p.x;
    }
};

property ConstantBuffer<Params> gParams
{
    [ForceInline]
    get
    {
        return bufferAt<Params>(gLaunch.slots[3]);
    }
}

[noinline]
float distanceToPlanes(const Params params, float3 p)
{
    float d = 1e30f;
    for (uint i = 0; i < params.planeCount; ++i)
    {
        d = min(d, dot(params.planes[i].xyz, p) + params.planes[i].w);
    }
    return d;
}

[noinline]
float arraySum(float4 planes[4])
{
    float s = 0;
    for (uint i = 0; i < 4; ++i)
    {
        s += planes[i].x;
    }
    return s;
}

[noinline]
float readLocal(const Params params)
{
    return params.planeCount;
}

RWStructuredBuffer<float> gOut;

// CHECK: distanceToPlanes_0((reinterpret_cast<Params_natural_0*>(
// CHECK-SAME: ((&globalParams_0->gLaunch_0)->slots_0[int(3)]
// CHECK: Params_method_0((reinterpret_cast<Params_natural_0*>(
// CHECK: arraySum_0(&(reinterpret_cast<Params_natural_0*>(
//NOCOPY: __global__ void computeMain
//NOCOPY-NOT: Params_natural_0 {{.*}}= slang_ldg
//NOCOPY-NOT: distanceToPlanes_0(&_S
//NOCOPY-NOT: Params_method_0(&_S
//CPP: distanceToPlanes_0((reinterpret_cast<Params_natural_0*>(
//CPP: Params_method_0((reinterpret_cast<Params_natural_0*>(
//CPP: arraySum_0(&(reinterpret_cast<Params_natural_0*>(
//METAL-NOT: thread Params_natural_0
//METAL: distanceToPlanes_0(bufferAt_0
//METAL: Params_method_0(bufferAt_0
//METAL: arraySum_0(&bufferAt_0
//PTX: distanceToPlanes_0
//PTX-NOT: st.local
//SNAPSHOT: readLocal_0(&_S

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float3 p = mul(gParams.transform, float4(float2(tid.xy) * gParams.scale, 1, 1)).xyz;
    float d = distanceToPlanes(gParams, p);
    float m = gParams.method(p);
    float a = arraySum(gParams.planes);
    gOut[tid.x] = d + m + a;
}

[shader("compute")]
[numthreads(4, 1, 1)]
void snapshotMain(uint3 tid : SV_DispatchThreadID)
{
    Params localParams;
    localParams.transform = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);
    localParams.planeCount = tid.x;
    gOut[tid.x] = readLocal(localParams);
}
