//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

// The Slang dialect diagnoses trailing `const`, but preserves its read-only receiver mode while
// checking the rest of the declaration. A Slang-style class rejects trailing `const` for the same
// dialect reason; h-slang otherwise accepts receiver-mode specifiers on class members, where they
// have no effect.

struct Counter
{
    int value;

    void reset() const
    /*CHECK:
                 ^^^^^ trailing `const` is only allowed in the HLSL dialect
                 ^^^^^ C++-style trailing `const` requires the HLSL-flavored dialect (use a `.hlsl` file or pass `-lang hlsl`).
    */
    {
        value = 0;
//CHECK:^^^^^ attempting to assign to a const variable or immutable member; use '[mutating]' attribute on the containing method to allow modification
//CHECK:      ^ left of '=' is not an l-value
//CHECK:      ^ left of '=' is not an l-value.
    }
}

class Reference
{
    void method() const
    /*CHECK:
                  ^^^^^ trailing `const` is only allowed in the HLSL dialect
                  ^^^^^ C++-style trailing `const` requires the HLSL-flavored dialect (use a `.hlsl` file or pass `-lang hlsl`).
    */
    {}
}
