//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute -std 202c

// A string literal is a constant of the string type that its context asks for, and a cast is
// such a context: `(NativeString)"cast"` is a pointer to the bytes of the text. The result of
// the cast converts as every other `NativeString` does, and a `NativeString` does not convert
// to `StringLiteral`, so the call below is an error although its argument is spelled with a
// literal. The call of `convert` before it checks the same conversion for a variable, which
// must not change the answer for the cast.

RWStructuredBuffer<uint> outputBuffer;

int convert(StringLiteral name)
{
    return 1;
}
int convert(NativeString name)
{
    return 2;
}

int hashOf(StringLiteral name)
{
    return getStringHash(name);
}

[numthreads(1, 1, 1)]
void main()
{
    NativeString pointer = "pointer";
    outputBuffer[0] = convert(pointer);

    outputBuffer[1] = hashOf((NativeString)"cast");
//CHECK:                                         ^ type mismatch in expression
//CHECK:                                         ^ expected an expression of type 'StringLiteral', got 'NativeString'
}
