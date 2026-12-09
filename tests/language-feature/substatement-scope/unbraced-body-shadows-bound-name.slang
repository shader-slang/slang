//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0):-target spirv -entry computeMain -stage compute

// Some statements bind a name that is visible in their body: the unwrapped
// value of `if (let ...)`, the error variable of a `catch` handler, and the
// loop variable of `$for`. An unbraced body is scoped as if it were enclosed in
// braces, so a declaration in it shadows the bound name, exactly like the braced
// form does, instead of conflicting with it.

RWStructuredBuffer<int> output;

enum MyError
{
    Bad
}

int mayThrow(int v) throws MyError
{
    if (v < 0)
        throw MyError.Bad;
    return v;
}

int ifLetUnbraced(Optional<int> o)
{
    if (let x = o) int x = 2;
    return 0;
}

int catchUnbraced(int v)
{
    int value = 0;
    do
    {
        value = try mayThrow(v);
    }
    catch (e : MyError) MyError e = MyError.Bad;
    return value;
}

int compileTimeForUnbraced()
{
    $for (i in Range(0, 2)) int i = 1;
    return 0;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    output[0] = ifLetUnbraced(none) + catchUnbraced(1) + compileTimeForUnbraced();
}
