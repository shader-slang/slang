//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):-target spirv -entry computeMain -stage compute

// IR SCCP reports a target-defined result (E30005) only for an operation whose operands it has
// proven to be constants. Until the propagation converges, the lattice value of a loop-carried
// variable is a guess based on the loop edges visited so far, not a fact about the program, so
// SCCP does not report a result computed from such a guess.
//
// Whether an operation may run with a target-defined value at run time depends on every value
// that its operands can take, which constant propagation does not track. A diagnostic for that
// would need a range analysis; the shift-overflow warnings (E41030, E41045) for `x << C` and
// `x >> C` are of that kind. The functions below show why the guesses are not a substitute: a
// report based on them would depend on the order in which SCCP visits the edges.
//
// In `skippedFirstIteration`, the shift never runs with a count of 32: `count` is 32 only on the
// first iteration, which skips the shift. SCCP cannot decide the guard, and it evaluates the shift
// with the guess `count == 32` before it visits the back edge, so reporting that guess would be a
// false positive.
//
// In `targetDefinedFirstIteration`, the first iteration does evaluate `1 << 32`, and in
// `targetDefinedLaterIterations`, every iteration after the first does. In both, the count is not
// a constant, so E30005 does not apply. SCCP sees 32 first in the former and 1 first in the
// latter, so reporting its guesses would flag only one of them.
//
// In `targetDefinedEveryIteration`, the count is 32 on every iteration, so SCCP proves it constant
// and reports the shift.

RWStructuredBuffer<int> outputBuffer;

// Each loop is in its own function, because the order in which SCCP visits edges depends on the
// surrounding code.

void skippedFirstIteration(uint3 tid)
{
    int count = 32;
    for (uint i = tid.x; i < tid.y; i++)
    {
        if (i != tid.x)
            outputBuffer[i] = 1 << count;
        count = 1;
    }
}

void targetDefinedFirstIteration(uint3 tid)
{
    int count = 32;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 << count;
        count = 1;
    }
}

void targetDefinedLaterIterations(uint3 tid)
{
    int count = 1;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 << count;
        count = 32;
    }
}

void targetDefinedEveryIteration(uint3 tid)
{
    int count = 32;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 << count;
//CHECK:                    ^^ target-defined value
//CHECK:                    ^^ the value of expression 1 << 32 is target-defined.
        count = 32;
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    skippedFirstIteration(tid);
    targetDefinedFirstIteration(tid);
    targetDefinedLaterIterations(tid);
    targetDefinedEveryIteration(tid);
}
