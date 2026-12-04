//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

// A shift whose count is negative or at least the width of the shifted type has a target-defined
// value, so neither the front end nor IR SCCP folds it. When such a shift is part of an array size,
// the size is not a compile-time constant and the compilation fails with one error for each array.
// The shift, the comparison and the select all stay unevaluated as hoisted `Constexpr*`
// instructions, but only the shift, where folding failed, reports the error.
//
// The first two arrays write the shift directly, so the front end reports the target-defined value.
// The array in `ShiftedArray` shifts generic value parameters, so its size becomes concrete only
// when the generic is specialized, and SCCP reports the target-defined value.

//TEST_INPUT:ubuffer(stride=4, count=3):out,name=outBuf
RWStructuredBuffer<int> outBuf;

struct ShiftedArray<let V : int, let S : int>
{
    int values[V << S];
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int leftArray[(1 << 40) == 0 ? 1 : 2];
//CHECK:             ^^ target-defined value
//CHECK:             ^^ the value of expression 1 << 40 is target-defined.
//CHECK:^^^^^^^^^ expected a compile-time constant
    int rightArray[(1 >> -1) == 0 ? 1 : 2];
//CHECK:              ^^ target-defined value
//CHECK:              ^^ the value of expression 1 >> -1 is target-defined.
//CHECK:^^^^^^^^^^ expected a compile-time constant
    ShiftedArray<1, 32> shifted;

    outBuf[0] = leftArray.getCount();
    outBuf[1] = rightArray.getCount();
    outBuf[2] = shifted.values.getCount();
//CHECK:                ^^^^^^ target-defined value
//CHECK:                ^^^^^^ the value of expression 1 << 32 is target-defined.
//CHECK:                ^^^^^^ expected a compile-time constant
}
