//TEST:SIMPLE(diag=CHECK,exit-code=2):-target spirv

// Pin the remaining boundary of the compound shift form with an enum operand
// (shader-slang/slang#14722): `acc <<= SomeEnum` type-checks when `acc` has a
// builtin integer type — generic argument inference decays the enum operand to
// its tag type while solving the operator's type parameters, so the parameter
// accepts the coerced value. An *enum* left operand stays rejected through the
// same inference: the join decays `Options` to its tag type and nominates
// `L = int`, and binding the `Options` lvalue to the resulting `in out int`
// parameter takes an enum-to-tag conversion, whose result is a temporary —
// hence the pinned l-value diagnostic rather than a conformance error.

enum Options { Shift = 6 };

int shiftAssignEnumLhs()
{
    Options x = Options.Shift;
    x <<= 1;
/*CHECK:
    ^ argument must be l-value
    ^ argument passed to parameter '0' must be l-value.
*/
    return int(x);
}
