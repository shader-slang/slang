//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMain -stage compute

// Regression test for #14964. A function-local SSA temporary must be emitted as WGSL `let`
// (an immutable value with an initializer), not `var`: WebKit counts every `var` declared in a
// function against WGSL's 8192-byte limit on the combined byte-size of function-address-space
// variables in a single function, so `var`-only emission makes moderately large kernels fail
// pipeline creation in Safari even when no temporary is ever reassigned. Only true variables
// (reassigned or loop-carried) may stay `var`.

RWStructuredBuffer<float4> data;

[numthreads(64, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    float4 acc = data[id.x];
    for (int k = 0; k < 4; k++)
    {
        float4 t = acc * float(k + 1) + 0.5;
        acc = t * t + acc;
    }
    data[id.x] = acc;
}

// The temporaries (`id.x`, the loop-body products) are assigned exactly once, so they are `let`.
// WGSL: let [[IDX:_S[0-9]+]] : u32 = id_0.x;
// `acc` and the loop index `k` are reassigned, so they are true variables and stay `var`.
// WGSL: var acc_{{[0-9]+}} : vec4<f32>
// WGSL: var k_{{[0-9]+}} : i32
// No function-local temporary may remain a `var`.
// WGSL-NOT: var _S{{[0-9]+}} :
// WGSL-NOT: var t_{{[0-9]+}} :
// WGSL: let t_{{[0-9]+}} : vec4<f32> =
// WGSL: let _S{{[0-9]+}} : vec4<f32> =
// WGSL-NOT: var _S{{[0-9]+}} :
// WGSL-NOT: var t_{{[0-9]+}} :
