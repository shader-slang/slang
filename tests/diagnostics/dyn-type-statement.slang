//TEST:SIMPLE(diag=CHECK): -std 202c -entry main -stage compute -target hlsl

// The empty `IFoo` interface isolates the use of `dyn IFoo` as a parameter type in `takeBox`.
// Both uses of `(dyn IFoo)` in `main` try to evaluate that type as a value.
interface IFoo {}

void takeBox(dyn IFoo value) {}

[numthreads(1, 1, 1)]
void main()
{
    (dyn IFoo);
    /*CHECK:
    ^ an existential box type cannot be evaluated as a value
    */

    for (int i = 0; i < 1; (dyn IFoo))
    /*CHECK:
                           ^ an existential box type cannot be evaluated as a value
    */
    {}
}
