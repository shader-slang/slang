//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// Test SCCP constant folding of signed right shift when the shift count is
// less than the bit width. Uses generic value parameters to ensure the
// folding happens in SCCP (not the front end).
//
// Shifts whose count is at least the operand width are target-defined
// (see 14778-sccp-shift-overflow.slang and issue #14778): SCCP declines to
// fold them, so they have no language-defined runtime value to check here
// and their regression coverage asserts the emitted shift stays live
// instead. The cases this file used to check as folded constants
// (`-1 >> 32`, `-1 >> 33`, `1 >> 32`) live there now.

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

struct RshTest<let V : int, let S : int>
{
    static int compute() { return V >> S; }
};

[numthreads(1, 1, 1)]
void computeMain()
{
    // Normal case (shift < bitWidth): -4 >> 1 => -2
    outputBuffer[0] = RshTest<-4, 1>.compute();
}

// CHECK: -2
