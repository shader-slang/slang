//TEST:SIMPLE(diag=CHECK):-target cpp
//TEST:SIMPLE(diag=CHECK):-target cpp -std 2026

// Checks that the loop `for (x in sequence)` is an error before Slang 202c, with and without
// `let`, and that the loop reports nothing else then.

int sum(int values[2])
{
    int result = 0;
    for (x in values)
//CHECK:   ^^ a 'for'-'in' loop requires Slang 202c or later
//CHECK:   ^^ a loop of the form 'for (x in sequence)' requires Slang 202c or later; select the language version with '-std 202c' or '#language slang 202c'
        result += x;
    for (let x in values)
//CHECK:       ^^ a 'for'-'in' loop requires Slang 202c or later
//CHECK:       ^^ a loop of the form 'for (x in sequence)' requires Slang 202c or later; select the language version with '-std 202c' or '#language slang 202c'
        result += x;
    return result;
}

// An ordinary `for` loop that declares a variable named `in` is no such loop.
int count()
{
    int result = 0;
    for (int in = 0; in < 3; in++)
        result += in;
    return result;
}
