//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute -std 202c

// The conversions of a string constant read its text, so the compiler has to know the text
// where the conversion is. The test compiles for a host target, where a `String` is a string
// of the running program, and checks the two errors:
//
// * E41051: a `String` that the program computes is no string constant. A `String` parameter
//   is such a string, also when every call passes a literal.
// * E41050: a `StringLiteral` that is selected when the program runs leads back to no single
//   literal, so its conversion to `String` or to `NativeString` has no text to read.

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

    StringLiteral choice = sel > 0 ? "many" : "one";
    String text = choice;
//CHECK:          ^^^^^^ text of a string constant is not known
//CHECK:          ^^^^^^ this conversion reads the text of a 'StringLiteral' that the compiler cannot trace back to a string literal
    outputBuffer[2] = uint(text.length);

    NativeString nativeText = choice;
//CHECK:                      ^^^^^^ text of a string constant is not known
//CHECK:                      ^^^^^^ this conversion reads the text of a 'StringLiteral' that the compiler cannot trace back to a string literal
    printf("%s\n", nativeText);
}
