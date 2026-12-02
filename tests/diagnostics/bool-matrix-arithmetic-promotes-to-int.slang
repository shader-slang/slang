//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):

// Test that arithmetic on bool matrices promotes the operands to the integer
// type and warns (E30081) on the narrowing back to bool — the arithmetic
// entries of the bool matrix operator set never appear in emitted code.

bool2x2 f(bool2x2 a, bool2x2 b)
{
    bool2x2 c = a + b;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'matrix<int,2,2>' to 'matrix<bool,2,2>' is not recommended
    bool2x2 d = a * b;
//CHECK:          ^ implicit conversion not recommended
//CHECK:          ^ implicit conversion from 'matrix<int,2,2>' to 'matrix<bool,2,2>' is not recommended
    return c & d;
}
