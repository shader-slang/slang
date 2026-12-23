// A `[WaveSize]` operand that is a link-time constant expression is not folded yet when the
// entry-point checks run, and it is not range-checked. On the CPU targets no size a literal may have
// (4..128) can be honored, so the attribute is still ignored with a warning.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -target cpp -entry computeMain -stage compute

extern static const int kHalfWave = 16;

RWStructuredBuffer<int> outputBuffer;

[shader("compute")]
[WaveSize(kHalfWave * 2)]
/*CHECK:
 ^^^^^^^^ 'WaveSize' cannot be honored on target 'cpp', whose wave size is always 1; the attribute will be ignored
 ^^^^^^^^ the wave size is a link-time expression, which is not range-checked; every size a 'WaveSize' literal may have (4 to 128) is wider than the 1-lane waves the entry point runs with, so code that assumes the requested width computes wrong results
*/
[numthreads(32, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    outputBuffer[tid.x] = WaveActiveSum(int(tid.x));
}
