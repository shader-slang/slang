//TEST:SIMPLE(diag=CHECK): -std 202c -target hlsl -entry computeMain -stage compute

// A string literal is a `StaticString`. Before Slang 202c a type that declares an implicit
// conversion from `String` converts a `StaticString` through that initializer, with a deprecation
// warning (static-string-conversion-initializer.slang). Slang 202c has no such conversion, so a
// `StaticString` does not convert to a type that only converts from `String`.

struct HashedString
{
    int hash;

    __implicit_conversion(1)
    __init(String text) { hash = getStringHash(text); }
}

// A type that declares a conversion from `StaticString` converts one in every language version.
struct TaggedString
{
    int tag;

    __implicit_conversion(1)
    __init(String text) { tag = 1; }

    __implicit_conversion(1)
    __init(StaticString text) { tag = 2; }
}

HashedString makeNorth()
{
    return "north";
//CHECK:          ^ type mismatch in expression
//CHECK:          ^ expected an expression of type 'HashedString', got 'StaticString'
}

int hashOf(HashedString value)
{
    return value.hash;
}

int pick(String text)
{
    return 10;
}
int pick(HashedString value)
{
    return 20;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    HashedString local = "north";
//CHECK:                        ^ type mismatch in expression
//CHECK:                        ^ expected an expression of type 'HashedString', got 'StaticString'

    local = "south";
//CHECK:           ^ type mismatch in expression
//CHECK:           ^ expected an expression of type 'HashedString', got 'StaticString'

    outputBuffer[0] = hashOf("south") + local.hash + makeNorth().hash;
//CHECK:                            ^ type mismatch in expression
//CHECK:                            ^ expected an expression of type 'HashedString', got 'StaticString'

    StaticString text = "north";
    HashedString fromVariable = text;
//CHECK:                        ^^^^ type mismatch in expression
//CHECK:                        ^^^^ expected an expression of type 'HashedString', got 'StaticString'
    outputBuffer[1] = fromVariable.hash;

    // A conversion that names the type, a `String`, and a type that converts from
    // `StaticString` are the ways to write the same code in Slang 202c.
    HashedString named = HashedString("north");
    String name = "south";
    HashedString fromString = name;
    TaggedString tagged = "north";
    outputBuffer[2] = named.hash + fromString.hash + tagged.tag;

    // Only the `String` overload takes the literal.
    outputBuffer[3] = pick("north");
}
