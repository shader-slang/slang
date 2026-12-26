// Verifies that explicit coverage binding applies to function and
// branch coverage on HLSL targets, not just SPIR-V descriptor targets.

// Both TEST lines pin `-trace-coverage-counter-width 32` because
// cs_5_0 does not support the default uint64 path (no `uint64_t`
// type, no SM 6.6 `InterlockedAdd(uint64_t*, ...)` overload). The
// binding-steer being tested here is independent of the counter
// width.
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3721: space is only supported for shader targets 5.1 and higher
//TEST:SIMPLE(filecheck=FUNC,no-downstream-validation):-target hlsl -stage compute -entry computeMain -profile cs_5_0 -trace-function-coverage -trace-coverage-binding 7 3 -trace-coverage-counter-width 32
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3721: space is only supported for shader targets 5.1 and higher
//TEST:SIMPLE(filecheck=BRANCH,no-downstream-validation):-target hlsl -stage compute -entry computeMain -profile cs_5_0 -trace-branch-coverage -trace-coverage-binding 7 3 -trace-coverage-counter-width 32

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    uint value = tid.x;
    if (tid.x == 0)
    {
        value += 1;
    }
}

//FUNC: RWStructuredBuffer{{.*}}_slang_coverage{{.*}}register(u7, space3)
//FUNC: InterlockedAdd

//BRANCH: RWStructuredBuffer{{.*}}_slang_coverage{{.*}}register(u7, space3)
//BRANCH: InterlockedAdd
