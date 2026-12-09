//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMain -stage compute
// Validate the emitted WGSL through Tint (ignored where the downstream compiler is absent).
//TEST:SIMPLE(filecheck=SPV): -target wgsl-spirv-asm -entry computeMain -stage compute

// Regression test for #14964. Function-local SSA temporaries must be emitted as WGSL `let`
// (an immutable value with an initializer), not `var`: WebKit counts every `var` declared in a
// function against WGSL's 8192-byte limit on the combined byte-size of function-address-space
// variables in a single function, so `var`-only emission makes moderately large kernels fail
// pipeline creation in Safari even when no temporary is ever reassigned. Only true variables
// (reassigned or loop-carried) may stay `var`.
//
// Two emission shapes cannot be a `let` and must stay `var`: the declare-then-store-element-
// wise SwizzleSet/UpdateElement temporaries, which ordinary source reaches through by-value
// parameter mutation (`a.xy = b`, `a[2] = v`) — pinned by `pick` and `poke` below — and the
// no-initializer declarations of LoadFromUninitializedMemory/Poison/DefaultConstruct. The
// no-initializer trio is not known to be reachable from ordinary source on this path (a
// conditionally-assigned local stays an IRVar; DefaultConstruct decomposes to constants for
// scalar/vector/matrix/array types; function-local data-typed Poison is produced only by
// autodiff passes), so that exclusion is accepted unpinned: its correctness rests on
// the audit of `_emitInstAsDefaultInitializedVar`'s call sites, the only emission path that
// declares a function-local temporary with no initializer.

RWStructuredBuffer<float4> data;

float4 pick(float4 a, float2 b) { a.xy = b; return a; }
uint4 poke(uint4 a, uint v) { a[2] = v; return a; }

[numthreads(64, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    float4 acc = data[id.x];
    for (int k = 0; k < 4; k++)
    {
        float4 t = acc * float(k + 1) + 0.5;
        acc = t * t + acc;
    }
    data[id.x] = pick(acc, float2(1.0, 2.0)) + float4(poke(uint4(0, 1, 2, 3), uint(id.x)));
}

// Mutating the by-value parameter makes the emitter copy it into a temporary and store into
// that temporary after its declaration, so the temporary must stay `var`.
// WGSL: fn pick_{{[0-9]+}}
// WGSL: var [[SS:_S[0-9]+]] : vec4<f32> = a_{{[0-9]+}};
// WGSL-NEXT: [[SS]].x =
// WGSL: fn poke_{{[0-9]+}}
// WGSL: var [[UE:_S[0-9]+]] : vec4<u32> = a_{{[0-9]+}};
// WGSL-NEXT: [[UE]][i32(2)] =
// WGSL: fn computeMain
// No function-local temporary of `computeMain` may remain a `var`; guard every emission
// interval.
// WGSL-NOT: var _S{{[0-9]+}} :
// WGSL-NOT: var t_{{[0-9]+}} :
// The temporaries (`id.x`, the loop-body products) are assigned exactly once, so they are `let`.
// WGSL: let [[IDX:_S[0-9]+]] : u32 = id_0.x;
// WGSL-NOT: var _S{{[0-9]+}} :
// WGSL-NOT: var t_{{[0-9]+}} :
// `acc` and the loop index `k` are reassigned, so they are true variables and stay `var`.
// WGSL: var acc_{{[0-9]+}} : vec4<f32>
// WGSL: var k_{{[0-9]+}} : i32
// WGSL-NOT: var _S{{[0-9]+}} :
// WGSL-NOT: var t_{{[0-9]+}} :
// WGSL: let t_{{[0-9]+}} : vec4<f32> =
// WGSL: let _S{{[0-9]+}} : vec4<f32> =
// WGSL-NOT: var _S{{[0-9]+}} :
// WGSL-NOT: var t_{{[0-9]+}} :

// The same module must survive Tint's validator via wgsl-spirv-asm.
// SPV: OpEntryPoint
