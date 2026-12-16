//TEST:SIMPLE(filecheck=CHECK): -target wgsl -whole-program -validate-ir
//TEST:SIMPLE(filecheck=NOCTX): -target wgsl -whole-program

// When a module with several entry points is compiled into one output (`-whole-program`),
// `translateGlobalVaryingVar` links the lane-count shadow to the parameter of only the first entry
// point that reads it (shader-slang/slang#13687), so `mainB` never stores its parameter into the
// shadow, whether the shadow stays a `var<private>` or moves into a context. Keeping the
// `var<private>` preserves the module's pre-context behavior: no worse than before, and loud
// exactly when WGSL's uniformity analysis rejects the module anyway, while hoisting would
// manufacture a plausible-looking context that hides the defect unconditionally. These checks
// therefore pin output that is known to be wrong for `mainB`; a fix for shader-slang/slang#13687
// is expected to change them.

// CHECK: var<private> [[V:[A-Za-z0-9_]+]] : u32;
// CHECK: fn laneCount{{[_0-9]*}}() -> u32
// CHECK: return [[V]];

// A wrongly-hoisted sole global would take the by-value path and never form a struct, so this
// NOT-check cannot fire today; it is kept as a guard against a future struct-form regression.
// The load-bearing pin is the empty parameter signature above.
// NOCTX-NOT: struct KernelContext

RWStructuredBuffer<uint> outputBuffer;

[noinline]
uint laneCount()
{
    return WaveGetLaneCount();
}

[shader("compute")]
[numthreads(64, 1, 1)]
void mainA(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = 256 / laneCount();
}

[shader("compute")]
[numthreads(64, 1, 1)]
void mainB(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[64 + tid.x] = 512 / laneCount();
}
