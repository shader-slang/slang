//TEST:SIMPLE(diag=CHECK): -std 202c -entry main -stage compute -target hlsl

// The `dyn` operator forms a type. The compiler accepts it in a parameter declaration and
// diagnoses it where a statement or a loop iteration expression would evaluate a value.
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
