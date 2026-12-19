// A loop tagged [unroll] whose trip count is a compile-time constant should
// unroll and fold away entirely at -O3 on SPIR-V: no OpLoopMerge survives and
// the accumulated value reaches the store as a single constant. A sibling
// loop whose bound comes from runtime state must keep its OpLoopMerge under
// the same hint, so a shader mixing both keeps exactly one loop.

//TEST:SIMPLE(filecheck=FOLDED): -target spirv-asm -entry foldMain -stage compute -O3
//TEST:SIMPLE(filecheck=FOLDED): -target spirv-asm -entry foldMain -stage compute -O2
//TEST:SIMPLE(filecheck=MIXED): -target spirv-asm -entry mixedMain -stage compute -emit-spirv-directly -O3
//TEST:SIMPLE(filecheck=FOLDED): -target spirv-asm -entry foldMain -stage compute -emit-spirv-via-glsl -O3
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=EQ):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// The sum 0 + 1 + ... + 9 must appear as a constant in the emitted SPIR-V,
// and the unrolled loop must leave no loop-merge instruction behind. SPIR-V
// modules declare constants before function bodies, so the constant match
// anchors the NOT check to cover every function body that follows.
// FOLDED: OpConstant %int 45
// FOLDED-NOT: OpLoopMerge

// With a constant-bounded loop and a runtime-bounded loop side by side, the
// constant one folds and the runtime one stays, leaving exactly one
// OpLoopMerge in the module.
// MIXED: OpConstant %int 45
// MIXED: OpLoopMerge
// MIXED-NOT: OpLoopMerge

[shader("compute")]
[numthreads(1, 1, 1)]
void foldMain(uint3 tid : SV_DispatchThreadID)
{
    int sum = 0;
    [unroll]
    for (int i = 0; i < 10; ++i)
        sum += i;
    outputBuffer[0] = sum;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void mixedMain(uint3 tid : SV_DispatchThreadID)
{
    int sum = 0;
    [unroll]
    for (int i = 0; i < 10; ++i)
        sum += i;
    int runtimeSum = 0;
    [unroll]
    for (int j = 0; j < int(tid.x); ++j)
        runtimeSum += 2;
    outputBuffer[0] = sum + runtimeSum;
}

// Guard the end-to-end semantics of the folded shape: the same source must
// still compute 45 when executed rather than constant-folded.
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    int sum = 0;
    [unroll]
    for (int i = 0; i < 10; ++i)
        sum += i;
    outputBuffer[0] = (sum == 45) ? 1 : 0;
    outputBuffer[1] = sum;
    // EQ: 1
    // EQ: 45
}
