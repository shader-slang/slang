// The compiler caches which initializer converts a value of one type to another type. An
// explicit conversion such as `HashedString("north")` lets the initializer convert its
// argument, so it finds `__init(String)` for a `StaticString` in every language version, and an
// implicit conversion has an entry of its own in the cache. An explicit conversion that is
// checked first therefore changes nothing for the implicit conversions after it: they are
// deprecated before Slang 202c (E30124) and errors in Slang 202c.
//
// The type and its initializer are `public` because only a conversion through a public
// initializer is cached.

//TEST:SIMPLE(diag=WARN,exit-code=0): -std 2026 -target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=ERR): -std 202c -target hlsl -entry computeMain -stage compute

public struct HashedString
{
    public int hash;

    __implicit_conversion(1)
    public __init(String text) { hash = getStringHash(text); }
}

int hashOf(HashedString value)
{
    return value.hash;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    // The explicit conversions come first. They are valid in every language version.
    HashedString named = HashedString("north");
    HashedString cast = (HashedString)"east";

    HashedString local = "north";
//WARN:                         ^ deprecated conversion of 'StaticString' through an implicit conversion from 'String'
//WARN:                         ^ this conversion is removed in Slang 202c
//ERR:                          ^ type mismatch in expression
//ERR:                          ^ expected an expression of type 'HashedString', got 'StaticString'

    local = "south";
//WARN:            ^ deprecated conversion of 'StaticString' through an implicit conversion from 'String'
//WARN:            ^ this conversion is removed in Slang 202c
//ERR:             ^ type mismatch in expression
//ERR:             ^ expected an expression of type 'HashedString', got 'StaticString'

    outputBuffer[0] = named.hash + cast.hash + local.hash + hashOf("south");
//WARN:                                                                   ^ deprecated conversion of 'StaticString' through an implicit conversion from 'String'
//WARN:                                                                   ^ this conversion is removed in Slang 202c
//ERR:                                                                    ^ type mismatch in expression
//ERR:                                                                    ^ expected an expression of type 'HashedString', got 'StaticString'

    // An explicit conversion that comes after the implicit ones is valid as well.
    HashedString namedAgain = HashedString("north");
    outputBuffer[1] = namedAgain.hash;
}
