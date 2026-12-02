//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):

// Test that a warning is emitted when `&&`/`||` are applied to matrix
// operands: they resolve to the elementwise operators, evaluating both
// operands, unlike the short-circuiting scalar forms. Scalar and vector
// operands stay silent (the vector case is the deliberately excluded,
// long-established elementwise idiom).

bool2x2 f(bool2x2 a, bool2x2 b)
{
    bool2x2 c = a && b;
//CHECK:          ^^ '&&' on matrix operands does not short-circuit
//CHECK:          ^^ '&&' on matrix operands evaluates both operands elementwise and does not short-circuit
    bool2x2 d = a || b;
//CHECK:          ^^ '||' on matrix operands does not short-circuit
//CHECK:          ^^ '||' on matrix operands evaluates both operands elementwise and does not short-circuit
    // No warning for scalar logic or scalar matrix elements:
    bool e = true && false;
    bool g = a[0][0] || b[0][1];
    // No warning for vector operands (deliberately excluded):
    bool2 v = a[0] && b[1];
    return c & d;
}
