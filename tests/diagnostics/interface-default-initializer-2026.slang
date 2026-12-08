//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -entry computeMain -stage compute -std 2026

// Slang 2026 rejects default initialization of an interface value during semantic checking, at the
// initializer list the module wrote, and reports each list once. `Holder` is never constructed, so
// IR generation never materializes its field initializer; `Wrapper w = { {} }` checks its inner
// list against the synthesized constructor, which used to be reported once for a probe, once for
// the call, and once more for the legacy initializer-list fallback.

interface IHelper
{
    int getVal();
}

struct HelperImpl : IHelper
{
    int getVal() { return 1; }
}

struct Holder
{
    IHelper helper = {};
//CHECK:             ^ cannot initialize an interface variable with defaults
//CHECK:             ^ initializing an interface variable with defaults is not supported. Please provide a compatible initializer or leave the variable uninitialized
}

struct Wrapper
{
    IHelper helper;
}

RWStructuredBuffer<int> output;

[numthreads(1, 1, 1)]
void computeMain()
{
    IHelper a = IHelper();
//CHECK:               ^ cannot initialize an interface variable with defaults
//CHECK:               ^ initializing an interface variable with defaults is not supported. Please provide a compatible initializer or leave the variable uninitialized

    Wrapper w = { {} };
//CHECK:          ^ cannot initialize an interface variable with defaults
//CHECK:          ^ initializing an interface variable with defaults is not supported. Please provide a compatible initializer or leave the variable uninitialized

    HelperImpl impl;
    IHelper b = impl;
    output[0] = b.getVal();
}
