// Test that a [__ConformanceID(...)] attribute whose argument is invalid
// reports only the argument error, even on an interface marked
// [__RequiresExplicitConformanceIDs]: the failed attribute still counts as an
// explicit ID attempt, so the missing-ID error must not pile on top.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

[__RequiresExplicitConformanceIDs]
interface IStrict
{
    float intensity();
}

int runtimeValue()
{
    return 3;
}

struct E : [__ConformanceID(runtimeValue())] IStrict
//CHECK:                                ^ expression does not evaluate to a compile-time constant
{
    float intensity()
    {
        return 0.0;
    }
}
