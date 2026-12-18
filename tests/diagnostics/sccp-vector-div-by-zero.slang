// SCCP folds vector and matrix arithmetic component-wise, so a division or remainder whose
// vector divisor has a zero element is reported just like the scalar case, and a component-wise
// operation with a target-defined element (a shift past the type's width) is reported with the
// offending element's operands. (shader-slang/slang#14468)
//TEST:SIMPLE(diag=CHECK): -target hlsl -entry computeMain -stage compute

RWStructuredBuffer<int> outputBuffer;

// A vector divisor that a loop carries looks like zero on the first abstract iteration,
// but the back edge assigns a different value, so the converged divisor is not a constant
// and no diagnostic fires -- the false-positive guard the scalar path pins in
// sccp-div-rem-by-zero-loop-carried.slang. Each loop is in its own function because the
// order in which SCCP visits edges depends on the surrounding code.
void divVectorLooksZeroFirstIteration(uint3 tid)
{
    int2 divisor = int2(0, 0);
    for (uint i = tid.x; i < tid.y; i++)
    {
        if (i != tid.x)
            outputBuffer[i] = (int2(5, 6) / divisor).x;
        divisor = int2(1, 1);
    }
}

// A loop-carried divisor that is zero on every iteration still does not report: each
// iteration's `int2(0, 0)` is a distinct make instruction, and the lattice compares
// composite constants by pointer, so the phi over the two equal-but-distinct trees meets
// to `Any`. This is the documented conservative precision limit of the composite lattice
// (scalar constants dedup to one instruction, so the scalar analog does report).
void divVectorZeroEveryIteration(uint3 tid)
{
    int2 divisor = int2(0, 0);
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = (int2(5, 6) / divisor).x;
        divisor = int2(0, 0);
    }
}

// A constant zero divisor used inside a loop is a single make instruction shared by the
// whole loop body, so the converged divisor is that constant and the division reports.
void divVectorConstantInsideLoop(uint3 tid)
{
    for (uint i = 0; i < tid.x; i++)
    {
        outputBuffer[i] = (int2(5, 6) / int2(0, 0)).x;
//CHECK:                              ^ divide by zero
    }
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    // One zero element in the divisor makes the whole division unfoldable; SCCP reports it
    // once the propagation has converged, like a scalar division by zero.
    static const int2 kDivZero = int2(1, 2) / int2(3, 0);
//CHECK:                                    ^ divide by zero
    outputBuffer[0] = kDivZero.x;

    static const int2 kRemZero = int2(1, 2) % int2(0, 5);
//CHECK:                                    ^ divide by zero
    outputBuffer[1] = kRemZero.y;

    // The second element shifts by 40, past the 32-bit `int` width, so the result of that
    // element is target-defined and the whole shift stays unfolded.
    static const int2 kShiftOverflow = int2(1, 2) << int2(40, 1);
//CHECK:                                          ^^ target-defined value
//CHECK:                                          ^^ the value of expression 1 << 40 is target-defined.
    outputBuffer[2] = kShiftOverflow.x;

    // A splat divisor (`int2(0)`, built by the single-scalar constructor) is the same zero
    // vector as `int2(0, 0)`.
    static const int2 kSplatZero = int2(7, 9) / int2(0);
//CHECK:                                      ^ divide by zero
    outputBuffer[3] = kSplatZero.x;

    // A scalar operand broadcasts to every element, so the whole divisor is zero.
    static const int2 kBroadcastZero = int2(7, 9) / 0;
//CHECK:                                          ^ divide by zero
    outputBuffer[4] = kBroadcastZero.x;

    // A row-wise matrix divisor (one vector operand per row) carries the same zero element
    // as the flat constructor spelling.
    static const int2x2 kRowZero = int2x2(1, 2, 3, 4) / int2x2(int2(2, 0), int2(3, 4));
//CHECK:                                              ^ divide by zero
    outputBuffer[5] = kRowZero[0][0];

    // A single-scalar matrix constructor is a constant splat, so a zero scalar is a zero in
    // every element.
    static const int2x2 kMatrixSplatZero = int2x2(1, 2, 3, 4) / int2x2(0);
//CHECK:                                                      ^ divide by zero
    outputBuffer[12] = kMatrixSplatZero[0][0];

    // When several elements have target-defined results, the whole operation stays unfolded
    // and one report fires; the element evaluation stops at the first failing element, so
    // the report names that element's arithmetic.
    static const int2 kBothBadShift = int2(1, 1) << int2(40, 50);
//CHECK:                                         ^^ target-defined value
//CHECK:                                         ^^ the value of expression 1 << 40 is target-defined.
    outputBuffer[13] = kBothBadShift.x;

    // A floating-point zero divisor folds to inf/nan without a diagnostic, like the scalar
    // case; this test's diagnostic check is exhaustive, so a spurious diagnostic here fails it.
    static const float2 kFloatZero = float2(1, 0) / float2(0, 0);
    outputBuffer[6] = int(kFloatZero.x);

    // A runtime dividend never folds, but its constant zero divisor is still a division by
    // zero, reported like the scalar path reports a runtime dividend over scalar zero.
    int2 runtimeDividend = int2(outputBuffer[0], outputBuffer[1]);
    outputBuffer[7] = (runtimeDividend / int2(3, 0)).x;
//CHECK:                               ^ divide by zero

    // A division in a block the propagation proved unreachable stays silent, like the
    // scalar path (this test's check is exhaustive, so a spurious diagnostic here fails it).
    if (4 > 8)
        outputBuffer[8] = (int2(tid.x, tid.y) / int2(1, 0)).x;

    // A splat whose scalar folds to zero during the propagation carries the folded zero in
    // its lattice value while the operand instruction is still the producing operation; the
    // zero search reads the lattice value, so these report like the literal splat above.
    static const int2 kComputedSplatZero = int2(7, 9) / int2(1 - 1);
//CHECK:                                              ^ divide by zero
    outputBuffer[9] = kComputedSplatZero.x;

    static const int2 kComputedSplatRem = int2(7, 9) % int2(2 - 2);
//CHECK:                                             ^ divide by zero
    outputBuffer[10] = kComputedSplatRem.x;

    outputBuffer[11] = (runtimeDividend / int2(1 - 1)).x;
//CHECK:                                ^ divide by zero

    divVectorLooksZeroFirstIteration(tid);
    divVectorZeroEveryIteration(tid);
    divVectorConstantInsideLoop(tid);
}
