//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

// A `static const` in a generic type is folded once for each specialization that uses it. Here
// `1 << N` has a target-defined value for every `N` below, so each specialization must report its
// own value, even though they all come from the same expression.
//
// `S<40>` and `S<50>` are folded by the front end, because the array sizes need them. `S<60>` is
// stored at run time, so the front end does not fold it, and IR SCCP reports it after the generic
// is specialized. A fold failure reported for one specialization must not mark the expression as
// reported for the others.

//TEST_INPUT:ubuffer(stride=4, count=2):out,name=outBuf
RWStructuredBuffer<int> outBuf;

struct S<let N : int>
{
    static const int kShifted = 1 << N;
//CHECK:                          ^^ target-defined value
//CHECK:                          ^^ the value of expression 1 << 40 is target-defined.
//CHECK:                          ^^ target-defined value
//CHECK:                          ^^ the value of expression 1 << 50 is target-defined.
//CHECK:                          ^^ target-defined value
//CHECK:                          ^^ the value of expression 1 << 60 is target-defined.
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int a[S<40>.kShifted == 0 ? 1 : 2];
//CHECK:^ expected a compile-time constant
    int b[S<50>.kShifted == 0 ? 1 : 2];
//CHECK:^ expected a compile-time constant
    outBuf[0] = a.getCount() + b.getCount();
    outBuf[1] = S<60>.kShifted;
}
