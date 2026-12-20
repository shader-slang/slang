// `countof(array)` is resolved by target-shared AST->IR lowering and IR
// specialization, so it must fold to the element count on every target, not
// just the interpreter; this exercises the CPU backend. (shader-slang/slang#11317)

// WGSL and Metal have no double, so the double case runs only where SUPPORT_DOUBLE is defined;
// the counts are the same either way.
//TEST:COMPARE_COMPUTE(targets=all-wgpu-metal, filecheck-buffer=CHECK):-output-using-type -xslang -DSUPPORT_DOUBLE=1
//TEST:COMPARE_COMPUTE(targets=wgpu+metal, filecheck-buffer=CHECK):-output-using-type

#ifndef SUPPORT_DOUBLE
#define SUPPORT_DOUBLE 0
#endif

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    int a5[5];
#if SUPPORT_DOUBLE
    double d5[5];
#else
    uint64_t d5[5];
#endif
    uint16_t h5[5];
    int2 v3[3];

    outputBuffer[0] = countof(a5);
    outputBuffer[1] = countof(d5);
    outputBuffer[2] = countof(h5);
    outputBuffer[3] = countof(v3);

    // CHECK: 5
    // CHECK: 5
    // CHECK: 5
    // CHECK: 3
}
