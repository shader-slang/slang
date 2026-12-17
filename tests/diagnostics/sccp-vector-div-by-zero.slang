// SCCP folds vector and matrix arithmetic component-wise, so a division or remainder whose
// vector divisor has a zero element is reported just like the scalar case, and a component-wise
// operation with a target-defined element (a shift past the type's width) is reported with the
// offending element's operands. (shader-slang/slang#14468)
//TEST:SIMPLE(diag=CHECK): -target hlsl -entry computeMain -stage compute

RWStructuredBuffer<int> outputBuffer;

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
}
