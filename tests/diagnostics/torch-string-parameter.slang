//TEST:SIMPLE(diag=CHECK):-target torch -line-directive-mode none

// A `String` in code for the torch target is the text of a string literal, which the target
// represents as a pointer to its bytes, a `NativeString`. A pointer is no type of a tensor, so
// a `String` parameter of a `[TorchEntryPoint]` function is an error (E55102), and the error
// names the type that the parameter has by then.

[TorchEntryPoint]
export __extern_cpp void runCompute(String s)
//CHECK:                                   ^ invalid pytorch kernel parameter type
//CHECK:                                   ^ 'NativeString' is not a valid parameter type for a pytorch kernel function.
{
}
