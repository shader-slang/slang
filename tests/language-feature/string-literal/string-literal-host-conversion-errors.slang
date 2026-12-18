//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute -std 202c

// The value of a `StringLiteral` is always the text of a string literal. On a host target a
// `String` is a string of the running program, which is no such text, so its conversion to
// `StringLiteral` is an error (E41051). A `String` parameter is such a string, also when every
// call passes a literal.
//
// string-literal-host-runtime.slang covers the `StringLiteral` that is selected when the program
// runs, which a host target converts and hashes.

RWStructuredBuffer<uint> outputBuffer;
uniform int sel;

int hashOfString(String name)
{
    StringLiteral constant = name;
//CHECK:                     ^^^^ cannot convert 'String' to 'StringLiteral'
//CHECK:                     ^^^^ a 'String' that the program computes cannot be converted to 'StringLiteral'
    return getStringHash(constant);
}

[numthreads(1, 1, 1)]
void main()
{
    String computed = sel > 0 ? String("aaa") : String("bbb");
    StringLiteral constant = computed;
//CHECK:                     ^^^^^^^^ cannot convert 'String' to 'StringLiteral'
//CHECK:                     ^^^^^^^^ a 'String' that the program computes cannot be converted to 'StringLiteral'
    outputBuffer[0] = getStringHash(constant);

    outputBuffer[1] = hashOfString("literal");
}
