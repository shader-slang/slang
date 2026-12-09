//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

// A deinitializer is written `__deinit { ... }`. It takes no arguments, because nothing calls
// it, so it has no parameter list, and it has a body.

class WithParameterList
{
    int id;

    __deinit()
/*CHECK:
            ^ E20105
            ^ `__deinit` takes no parameters, because nothing calls it; write `__deinit { ... }`
*/
    {
    }
}

class WithoutBody
{
    int id;

    __deinit;
/*CHECK:
            ^ unexpected token
            ^ unexpected ';', expected '{'
*/
}
