//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -target spirv -entry computeMain -stage compute -std 2026

// An error in an initializer list is reported once, even where the compiler checks the same list
// more than once. `Pair::v`'s initializer is also the default value of the synthesized
// member-wise constructor's parameter `v`, which now takes the member's checked initializer instead
// of checking the expression again. `S` holds an interface, so it is not a C-style type, and its
// initializer list is checked only through the synthesized constructor, without also falling back
// to the legacy initializer-list logic.

struct Pair
{
    int2 v = {1, 2, 3};
//CHECK:     ^ too many initializers in initializer list
//CHECK:     ^ too many initializers (expected 2, got 3)
}

interface IHelper
{
    int getVal();
}

struct HelperImpl : IHelper
{
    int getVal() { return 1; }
}

struct S
{
    IHelper h;
    int2 v;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    HelperImpl impl;
    S s = { impl, {1, 2, 3} };
//CHECK:          ^ too many initializers in initializer list
//CHECK:          ^ too many initializers (expected 2, got 3)
}
