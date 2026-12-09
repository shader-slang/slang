//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv

// The step expression of a `for` loop is in the loop's scope, while an unbraced
// loop body is a nested scope of its own, as if it were enclosed in braces. A
// declaration in the body is therefore not visible to the step expression.

int stepReadsBodyDecl()
{
    int sum = 0;
    for (int k = 0; k < 4; k += x) int x = 1;
//CHECK:                        ^ error E30015
//CHECK:                        ^ undefined identifier 'x'.
    return sum;
}
