//TEST:SIMPLE(filecheck=CUDA): -target cuda -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=CPP): -target cpp -entry computeMain -stage compute -line-directive-mode none
//TEST:SIMPLE(filecheck=METAL): -target metal -entry computeMain -stage compute -line-directive-mode none

// A struct that is read through a `ConstantBuffer` and passed by value to a `[noinline]`
// function must be passed as the buffer address, without a copy into a local variable.
// See shader-slang/slang#14872.
//
// `bufferAt` makes a `ConstantBuffer` from an address. The compiler cannot forward such a
// buffer into the callees, as it does for a global `ConstantBuffer`, so the call sites keep the
// load from the buffer.

struct LaunchParams
{
    uint64_t slots[4];
};
uniform LaunchParams gLaunch;

__target_intrinsic(cuda, "reinterpret_cast<$TR>($0)")
__target_intrinsic(cpp, "reinterpret_cast<$TR>($0)")
__target_intrinsic(metal, "reinterpret_cast<$TR>($0)")
ConstantBuffer<T> bufferAt<T>(uint64_t address);

// The matrix member makes the storage type of `Params` different from its logical type, so
// `lowerBufferElementTypeToStorageType` rewrites the loads of `Params` from the buffer.
struct Params
{
    float4x4 transform;
    float4 planes[16];
    uint planeCount;

    [noinline]
    float sumPlanes()
    {
        float s = 0;
        for (uint i = 0; i < planeCount; ++i)
            s += planes[i].w;
        return s;
    }
};

property ConstantBuffer<Params> gParams
{
    [ForceInline]
    get { return bufferAt<Params>(gLaunch.slots[3]); }
}

[noinline]
float byValue(const Params params, uint i)
{
    return params.planes[i].x;
}

[noinline]
float byArray(const float4 planes[16], uint i)
{
    return planes[i].y;
}

RWStructuredBuffer<float> gOut;

// The callees take the address of the struct or of the array.
// CUDA-DAG: float byValue_0(Params_natural_0 * params_{{[0-9]+}}, uint i_{{[0-9]+}})
// CUDA-DAG: float Params_sumPlanes_0(Params_natural_0 * this_{{[0-9]+}})
// CUDA-DAG: float byArray_0(FixedArray<float4 , 16>  * planes_{{[0-9]+}}, uint i_{{[0-9]+}})
// CPP-DAG: float byValue_0(Params_natural_0 * params_{{[0-9]+}}, uint32_t i_{{[0-9]+}})
// CPP-DAG: float Params_sumPlanes_0(Params_natural_0 * this_{{[0-9]+}})
// CPP-DAG: float byArray_0(FixedArray<Vector<float, 4> , 16>  * planes_{{[0-9]+}}, uint32_t i_{{[0-9]+}})
// METAL-DAG: float byValue_0(const Params_natural_0 constant* params_{{[0-9]+}}, uint i_{{[0-9]+}})
// METAL-DAG: float Params_sumPlanes_0(const Params_natural_0 constant* this_{{[0-9]+}})
// METAL-DAG: float byArray_0(const array<float4, int(16)> constant* planes_{{[0-9]+}}, uint i_{{[0-9]+}})

// The entry point passes the buffer address to each callee. It does not copy the struct or the
// array into a local variable, and on CUDA it does not load them with `__ldg`.
// CUDA-LABEL: void computeMain()
// CUDA-NOT: {{slang_ldg|Params_natural_0 _S|FixedArray<.*> +_S}}
// CUDA: byValue_0((reinterpret_cast<Params_natural_0*>(
// CUDA-NOT: {{slang_ldg|Params_natural_0 _S|FixedArray<.*> +_S}}
// CUDA: Params_sumPlanes_0((reinterpret_cast<Params_natural_0*>(
// CUDA-NOT: {{slang_ldg|Params_natural_0 _S|FixedArray<.*> +_S}}
// CUDA: byArray_0(&(reinterpret_cast<Params_natural_0*>(
// CUDA-NOT: {{slang_ldg|Params_natural_0 _S|FixedArray<.*> +_S}}
// CUDA: return;

// CPP-LABEL: void _computeMain(
// CPP-NOT: {{Params_natural_0 _S|FixedArray<.*> +_S}}
// CPP: byValue_0((reinterpret_cast<Params_natural_0*>(
// CPP-NOT: {{Params_natural_0 _S|FixedArray<.*> +_S}}
// CPP: Params_sumPlanes_0((reinterpret_cast<Params_natural_0*>(
// CPP-NOT: {{Params_natural_0 _S|FixedArray<.*> +_S}}
// CPP: byArray_0(&(reinterpret_cast<Params_natural_0*>(
// CPP-NOT: {{Params_natural_0 _S|FixedArray<.*> +_S}}
// CPP: return;

// METAL-LABEL: void computeMain(
// METAL-NOT: {{Params_natural_0 _S|array<.*> +_S}}
// METAL: byValue_0((reinterpret_cast<Params_natural_0 constant*>(
// METAL-NOT: {{Params_natural_0 _S|array<.*> +_S}}
// METAL: Params_sumPlanes_0((reinterpret_cast<Params_natural_0 constant*>(
// METAL-NOT: {{Params_natural_0 _S|array<.*> +_S}}
// METAL: byArray_0(&(reinterpret_cast<Params_natural_0 constant*>(
// METAL-NOT: {{Params_natural_0 _S|array<.*> +_S}}
// METAL: return;

[shader("compute")]
[numthreads(64, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    gOut[tid.x] = byValue(gParams, tid.x) + gParams.sumPlanes() + byArray(gParams.planes, tid.y);
}
