//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv -entry computeMain -stage compute

// Signed 64-bit `INT64_MIN / -1` and `INT64_MIN % -1` overflow, and a host division instruction
// such as x86-64 `idiv` traps on them. The compiler must not perform that division while
// folding constants.
//
// The result is target-defined, so neither the front end nor IR SCCP folds it. In an array size
// written with the infix operator, the front end reports the warning and the size stays a symbolic
// value that is lowered to IR. SCCP leaves it unfolded, so the array size is not a compile-time
// constant and the compilation fails. The other cases also reach SCCP, from different scopes: the
// `static const` is lowered to a module-scope global constant whose initializer SCCP evaluates,
// while the operations on `dividend` and `divisor` are lowered inside `computeMain` and reach SCCP
// after SSA construction, where SCCP reports the warning.

//TEST_INPUT:ubuffer(stride=8, count=5):out,name=outBuf
RWStructuredBuffer<int64_t> outBuf;

[numthreads(1, 1, 1)]
void computeMain()
{
    int quotientArray[(int64_t(0x8000000000000000ull) / int64_t(-1) == int64_t(0)) ? 1 : 2];
//CHECK:                                              ^ target-defined value
//CHECK:                                              ^ the value of expression -9223372036854775808LL / -1LL is target-defined.
//CHECK:^^^^^^^^^^^^^ expected a compile-time constant
    int remainderArray[(int64_t(0x8000000000000000ull) % int64_t(-1) == int64_t(0)) ? 1 : 2];
//CHECK:                                               ^ target-defined value
//CHECK:                                               ^ the value of expression -9223372036854775808LL % -1LL is target-defined.
//CHECK:^^^^^^^^^^^^^^ expected a compile-time constant

    static const int64_t quotientConst = int64_t(0x8000000000000000ull) / int64_t(-1);
//CHECK:                                                                ^ target-defined value
//CHECK:                                                                ^ the value of expression -9223372036854775808LL / -1LL is target-defined.

    int64_t dividend = int64_t(0x8000000000000000ull);
    int64_t divisor = int64_t(-1);

    outBuf[0] = quotientArray.getCount();
    outBuf[1] = remainderArray.getCount();
    outBuf[2] = quotientConst;
    outBuf[3] = dividend / divisor;
//CHECK:                 ^ target-defined value
//CHECK:                 ^ the value of expression -9223372036854775808LL / -1LL is target-defined.
    outBuf[4] = dividend % divisor;
//CHECK:                 ^ target-defined value
//CHECK:                 ^ the value of expression -9223372036854775808LL % -1LL is target-defined.
}
