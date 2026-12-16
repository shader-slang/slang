//TEST:SIMPLE(diag=CHECK,exit-code=2):-target spirv

// Pin the remaining boundary of the compound shift form with an enum operand
// (shader-slang/slang#14722): `acc <<= SomeEnum` type-checks when `acc` has a
// builtin integer type — generic argument inference decays the enum operand to
// its tag type while solving the operator's type parameters, so the parameter
// accepts the coerced value. An *enum* left operand is the shape that stays
// rejected: it binds the `in out` parameter exactly, and an enum lvalue cannot
// be converted in place to its scalar tag type, so no candidate applies.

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
