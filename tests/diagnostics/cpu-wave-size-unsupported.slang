// On the CPU targets every thread is a wave of one lane, and `[WaveSize]` only accepts 4..128,
// so the attribute can never be honored there and is ignored with a warning.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0): -target cpp -entry computeMain -stage compute

RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[WaveSize(32)]
/*CHECK:
 ^^^^^^^^ 'WaveSize(32)' cannot be honored on target 'cpp', whose wave size is always 1; the attribute will be ignored
 ^^^^^^^^ the entry point runs with 1-lane waves, so code that assumes 32 lanes per wave computes wrong results
*/
[numthreads(32, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = WaveActiveSum(int(tid.x));
}
