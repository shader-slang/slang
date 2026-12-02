//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):

// Test that operations whose result leaves the bool domain promote to the
// integer type and warn (E30081) on the narrowing back to bool: arithmetic on
// bool matrices (so the arithmetic entries of the bool matrix operator set
// never appear in emitted code) and logical-not on an int matrix (whose
// result is an int matrix of 0/1).

bool2x2 f(bool2x2 a, bool2x2 b)
{
    int2x2 im = int2x2(1, 0, 0, 1);
    bool2x2 g = !im;
//CHECK:         ^^ implicit conversion not recommended
//CHECK:         ^^ implicit conversion from 'matrix<int,2,2>' to 'matrix<bool,2,2>' is not recommended
    bool2x2 c = a + b;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'matrix<int,2,2>' to 'matrix<bool,2,2>' is not recommended
    bool2x2 d = a * b;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'matrix<int,2,2>' to 'matrix<bool,2,2>' is not recommended
    return c & d & g;
}
