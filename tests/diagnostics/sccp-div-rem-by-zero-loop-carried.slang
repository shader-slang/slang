//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

// IR SCCP reports a division or remainder by zero (E30002) only when it has proven the divisor to
// be the constant 0. Until the propagation converges, the lattice value of a loop-carried
// variable is a guess based on the loop edges visited so far, so SCCP does not report a divisor
// of 0 that comes from such a guess (#14893). Whether a division may run with a divisor of 0 at
// run time depends on every value that the divisor can take, which constant propagation does not
// track; `tests/diagnostics/sccp-target-defined-loop-carried.slang` covers the same policy for
// target-defined values.
//
// In the `skippedFirstIteration` functions, the division never runs with a divisor of 0: the
// divisor is 0 only on the first iteration, which skips the division. SCCP cannot decide the
// guard, and it evaluates the division with the guess `divisor == 0` before it visits the back
// edge, so reporting that guess would be a false error.
//
// In the `zeroFirstIteration` and `zeroLaterIterations` functions, the division does run with a
// divisor of 0, but the divisor is not a constant, so E30002 does not apply. SCCP sees 0 first in
// the former and 1 first in the latter, so reporting its guesses would flag only one of them.
//
// In the `zeroEveryIteration` functions, the divisor is 0 on every iteration, so SCCP proves it
// constant and reports the division.

RWStructuredBuffer<int> outputBuffer;

// Each loop is in its own function, because the order in which SCCP visits edges depends on the
// surrounding code.

void divSkippedFirstIteration(uint3 tid)
{
    int divisor = 0;
    for (uint i = tid.x; i < tid.y; i++)
    {
        if (i != tid.x)
            outputBuffer[i] = 1 / divisor;
        divisor = 1;
    }
}

void remSkippedFirstIteration(uint3 tid)
{
    int divisor = 0;
    for (uint i = tid.x; i < tid.y; i++)
    {
        if (i != tid.x)
            outputBuffer[i] = 1 % divisor;
        divisor = 1;
    }
}

void divZeroFirstIteration(uint3 tid)
{
    int divisor = 0;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 / divisor;
        divisor = 1;
    }
}

void remZeroFirstIteration(uint3 tid)
{
    int divisor = 0;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 % divisor;
        divisor = 1;
    }
}

void divZeroLaterIterations(uint3 tid)
{
    int divisor = 1;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 / divisor;
        divisor = 0;
    }
}

void remZeroLaterIterations(uint3 tid)
{
    int divisor = 1;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 % divisor;
        divisor = 0;
    }
}

void divZeroEveryIteration(uint3 tid)
{
    int divisor = 0;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 / divisor;
//CHECK:                    ^ divide by zero
        divisor = 0;
    }
}

void remZeroEveryIteration(uint3 tid)
{
    int divisor = 0;
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = 1 % divisor;
//CHECK:                    ^ divide by zero
        divisor = 0;
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    divSkippedFirstIteration(tid);
    remSkippedFirstIteration(tid);
    divZeroFirstIteration(tid);
    remZeroFirstIteration(tid);
    divZeroLaterIterations(tid);
    remZeroLaterIterations(tid);
    divZeroEveryIteration(tid);
    remZeroEveryIteration(tid);
}
