//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv

// A declaration written as the unbraced substatement of an `if`, `else`,
// `while`, `do`, `for`, or `defer` statement is scoped to that substatement,
// exactly as if the substatement were enclosed in braces. The declared name is
// therefore not visible to the statements that follow. See
// shader-slang/slang#12266 and shader-slang/slang#14118.

int afterIf(bool c)
{
    if (c) int i = 1;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterElse(bool c)
{
    if (c) {} else int i = 1;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterWhile(bool c)
{
    while (c) int i = 1;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterDoWhile(bool c)
{
    do int i = 1; while (c);
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterFor()
{
    for (int k = 0; k < 2; ++k) int i = k;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

// The following used to crash the compiler: the deferred declaration leaked
// into the enclosing scope, and the reference to it was lowered outside the
// deferred statement that owns the variable.

int afterDefer()
{
    defer int i = 1;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterDeferIf(bool c)
{
    defer if (c) int i = 1;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterDeferWhile(bool c)
{
    defer while (c) int i = 1;
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}

int afterDeferDoWhile(bool c)
{
    defer do int i = 1; while (c);
    return i;
//CHECK:   ^ error E30015
//CHECK:   ^ undefined identifier 'i'.
}
