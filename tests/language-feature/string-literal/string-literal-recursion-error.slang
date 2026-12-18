//TEST:SIMPLE(diag=DIRECT):-target host-cpp -entry main -stage compute -std 202c -DDIRECT
//TEST:SIMPLE(diag=INDIRECT):-target host-cpp -entry main -stage compute -std 202c
//TEST:SIMPLE(diag=GENERIC):-target host-cpp -entry main -stage compute -std 202c -DGENERIC -disable-specialization
//TEST:SIMPLE(diag=REQUIREMENT):-target host-cpp -entry main -stage compute -std 202c -DREQUIREMENT -disable-specialization
//TEST:SIMPLE(filecheck=NO_CYCLE):-target host-cpp -entry main -stage compute -std 202c -DNO_CYCLE -disable-specialization

// A function that reads the text of a `StringLiteral` parameter is compiled into each of its
// callers, so that the read sees the literal of the call. A function that calls itself, directly
// or through another function, has no such form: the compiler leaves its calls alone and reports
// the read (E41023).
//
// The third run does not specialize generics, so the call of the generic function to itself is
// a call of a specialization of the generic and of no function. It is a function that calls
// itself all the same.
//
// The fourth run does not specialize generics either. Its generic function calls a requirement
// of its type parameter, which names no function until the generic is specialized, and the
// implementation of the requirement calls the generic function again.
//
// The fifth run compiles. Its generic function calls a requirement that no implementation leads
// back from, so the function does not call itself, and the hash of its parameter is a constant
// in the generated code. The compiler reports only the first read that it cannot resolve, so a
// run that expects an error cannot show that another read is fine.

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

int genericDepthTag<T>(StringLiteral name, T value, int depth)
{
    if (depth == 0)
        return getStringHash(name);
//GENERIC:                  ^ getStringHash requires string literal
//GENERIC:                  ^ getStringHash can only be called when argument is statically resolvable to a string literal
    return genericDepthTag<T>(name, value, depth - 1);
}

// The requirement through which `requirementTag` and `Tagged.tag` call each other.
interface ITagged
{
    static int tag(StringLiteral name, int depth);
}

int requirementTag<T : ITagged>(StringLiteral name, int depth)
{
    return T.tag(name, depth);
}

// The implementation of `ITagged` that calls `requirementTag` again, which closes the path.
struct Tagged : ITagged
{
    static int tag(StringLiteral name, int depth)
    {
        if (depth == 0)
            return getStringHash(name);
//REQUIREMENT:                  ^ getStringHash requires string literal
//REQUIREMENT:                  ^ getStringHash can only be called when argument is statically resolvable to a string literal
        return requirementTag<Tagged>(name, depth - 1);
    }
}

// A requirement whose only implementation calls no function.
interface IScaled
{
    static int scale(int value);
}

// The requirement that `scaledTag` calls leads back to no function, so `scaledTag` is compiled
// into its caller, where the hash of the literal is a constant.
int scaledTag<T : IScaled>(StringLiteral name)
{
    return T.scale(getStringHash(name));
}

// The implementation of `IScaled`.
struct Doubled : IScaled
{
    static int scale(int value) { return value * 2; }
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
#if defined(DIRECT)
    outputBuffer[0] = depthTag("deep", 3);
#elif defined(GENERIC)
    outputBuffer[0] = genericDepthTag<int>("deep", 1, 3);
#elif defined(REQUIREMENT)
    outputBuffer[0] = requirementTag<Tagged>("deep", 3);
#elif defined(NO_CYCLE)
    // NO_CYCLE: Doubled_scale_{{[0-9]+}}({{-?[0-9]+}})
    outputBuffer[0] = scaledTag<Doubled>("scaled");
#else
    outputBuffer[0] = tagAndDepth("both");
#endif
}
