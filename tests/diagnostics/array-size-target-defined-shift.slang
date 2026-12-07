//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target cpp -entry computeMain -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute -minimum-slang-optimization -Wno-41016
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute -minimum-slang-optimization -Wno-41016
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target cpp -entry computeMain -stage compute -minimum-slang-optimization -Wno-41016

// A shift whose count is negative or at least the width of the shifted type has a target-defined
// value, so neither the front end nor IR SCCP folds it. When such a shift is part of an array size,
// the size is not a compile-time constant and the compilation fails with one error for each array.
// The shift, the comparison and the select all stay unevaluated as hoisted `Constexpr*`
// instructions, but only the shift, where folding failed, reports the error.
// Failed folds with the same operands share one hoisted instruction, and so one error, which is
// why every array here uses a different shift.
//
// The first two arrays write the shift directly, so the front end reports the target-defined value
// and lowers the shift to `constexprShlTargetDefined` or `constexprShrTargetDefined`.
//
// The array in `shiftedCount` shifts generic value parameters, and the generic function is
// specialized in the IR. The specialized size is `constexprShl(1, 50)`, which IR SCCP reports and
// replaces with `constexprShlTargetDefined(1, 50)`.
//
// The array in `ShiftedArray` also shifts generic value parameters, but the front end substitutes
// the arguments of `ShiftedArray<1, 32>` itself, without a diagnostic sink. The target-defined
// value is therefore not reported, and only the error remains. The same missing check at
// substitution causes #14595.
//
// The element type of `shiftedBuf`, `ShiftedArray<1, 33>`, is specialized in the IR, so IR SCCP
// reports its size as it does for `shiftedCount`, at the generic struct. The buffer element type
// lowering needs the size of the array, so the error is reported before that pass, in every
// optimization mode. The test also runs with `-minimum-slang-optimization`, which disables
// warning E41016 for the uninitialized local arrays here.

//TEST_INPUT:ubuffer(stride=4, count=4):out,name=outBuf
RWStructuredBuffer<int> outBuf;

struct ShiftedArray<let V : int, let S : int>
/*CHECK:
       ^^^^^^^^^^^^ target-defined value
       ^^^^^^^^^^^^ the value of expression 1 << 33 is target-defined.
*/
{
    int values[V << S];
}

RWStructuredBuffer<ShiftedArray<1, 33>> shiftedBuf;

int shiftedCount<let V : int, let S : int>()
{
    int values[V << S];
//CHECK:^^^^^^ target-defined value
//CHECK:^^^^^^ the value of expression 1 << 50 is target-defined.
//CHECK:^^^^^^ expected a compile-time constant
    return values.getCount();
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
//CHECK:                ^^^^^^ expected a compile-time constant
    outBuf[3] = shiftedCount<1, 50>();

    shiftedBuf[0].values[0] = 1;
//CHECK:          ^^^^^^ expected a compile-time constant
}
