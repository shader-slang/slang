//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

// Test that a warning is emitted when `&&`/`||` are applied to matrix
// operands: they resolve to the elementwise operators, evaluating both
// operands, unlike the short-circuiting scalar forms.

bool2x2 f(bool2x2 a, bool2x2 b)
{
    bool2x2 c = a && b;
//CHECK:                  ^ '&&' on matrix operands does not short-circuit
//CHECK:                  ^ '&&' on matrix operands evaluates both operands elementwise and does not short-circuit
    bool2x2 d = a || b;
//CHECK:                  ^ '||' on matrix operands does not short-circuit
//CHECK:                  ^ '||' on matrix operands evaluates both operands elementwise and does not short-circuit
    bool e = true && false;
    bool g = a[0][0] || b[0][1];
    return c & d;
}
