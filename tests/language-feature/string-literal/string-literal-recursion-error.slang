//TEST:SIMPLE(diag=DIRECT):-target host-cpp -entry main -stage compute -std 202c -DDIRECT
//TEST:SIMPLE(diag=INDIRECT):-target host-cpp -entry main -stage compute -std 202c

// A function that reads the text of a `StringLiteral` parameter is compiled into each of its
// callers, so that the read sees the literal of the call. A function that calls itself, directly
// or through another function, has no such form: the compiler leaves its calls alone and reports
// the read (E41023).

RWStructuredBuffer<uint> outputBuffer;

int depthTag(StringLiteral name, int depth)
{
    if (depth == 0)
        return getStringHash(name);
//DIRECT:                   ^ getStringHash requires string literal
//DIRECT:                   ^ getStringHash can only be called when argument is statically resolvable to a string literal
    return depthTag(name, depth - 1);
}

int oddTag(StringLiteral name, int depth)
{
    if (depth == 0)
        return 0;
    return evenTag(name, depth - 1);
}

int evenTag(StringLiteral name, int depth)
{
    if (depth == 0)
        return getStringHash(name);
//INDIRECT:                 ^ getStringHash requires string literal
//INDIRECT:                 ^ getStringHash can only be called when argument is statically resolvable to a string literal
    return oddTag(name, depth - 1);
}

// A function that does not call itself is compiled into its caller as usual, so its own read of
// the parameter is fine even though it also passes the parameter to a function that calls itself.
int tagAndDepth(StringLiteral name)
{
    return getStringHash(name) + oddTag(name, 3);
}

[numthreads(1, 1, 1)]
void main()
{
#ifdef DIRECT
    outputBuffer[0] = depthTag("deep", 3);
#else
    outputBuffer[0] = tagAndDepth("both");
#endif
}
