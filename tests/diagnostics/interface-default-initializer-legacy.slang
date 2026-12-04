//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv -entry computeMain -stage compute

// Before Slang 2026, default initialization of an interface value is deprecated, and the warning is
// reported where IR generation materializes the value. A struct member of interface type without an
// initializer gets a synthesized default argument in the member-wise constructor, which matters only
// to a call that omits it, so `NeverDefaulted` reports nothing while `Defaulted d = {}` reports at
// the member whose default it uses.

interface IHelper
{
    int getVal();
}

struct HelperImpl : IHelper
{
    int getVal() { return 1; }
}

struct NeverDefaulted
{
    IHelper helper;
    int value;
}

struct Defaulted
{
    IHelper helper;
/*CHECK:
    ^^^^^^^ initializing an interface variable with defaults is deprecated and may cause unexpected behavior
    ^^^^^^^ initializing an interface variable with defaults is deprecated and may cause unexpected behavior. Please provide a compatible initializer or leave the variable uninitialized
*/
}

RWStructuredBuffer<int> output;

[numthreads(1, 1, 1)]
void computeMain()
{
    HelperImpl impl;
    NeverDefaulted n = { impl, 1 };
    Defaulted d = {};
    d.helper = impl;
    output[0] = n.value + d.helper.getVal();
}
