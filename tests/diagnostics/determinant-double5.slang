// `determinant` rejects matrices larger than 4x4 with a static assertion. Routing
// `double` matrices through the shared expansion makes every target that can emit
// `double` fail at Slang compile time, rather than emitting a native intrinsic call
// that no downstream compiler provides for a 5x5 matrix.

//TEST:SIMPLE(diag=CHK):-target hlsl -profile cs_6_0 -entry computeMain

RWStructuredBuffer<double> outputBuffer;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    matrix<double, 5, 5> m = matrix<double, 5, 5>(1.0);
    outputBuffer[0] = determinant(m);
}

//CHK: static assertion failed
//CHK: determinant is only implemented up to 4x4 matrices
//CHK: see call to 'determinant'
//CHK: invalid vector element count
//CHK: vector has invalid element count '5', valid values are between '1' and '4' inclusive
