//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute -std 202c

// The value of a `StringLiteral` is always the text of a string literal of the program, which a
// function of another language cannot promise for what it returns, so a `StringLiteral` is no
// type of a native function signature (E41037). A text is passed to a native function as a
// `NativeString`, which a `StringLiteral` converts to at no cost.

RWStructuredBuffer<uint> outputBuffer;

[DllImport("native")]
int nativeLength(StringLiteral text);
/*CHECK:
    ^^^^^^^^^^^^ type is not supported in a native function signature
    ^^^^^^^^^^^^ 'nativeLength' cannot use 'StringLiteral' as a parameter
*/

[DllImport("native")]
StringLiteral nativeName(int index);
//CHECK:      ^^^^^^^^^^ type is not supported in a native function signature
//CHECK:      ^^^^^^^^^^ 'nativeName' cannot use 'StringLiteral' as a result

[DllImport("native")]
int nativeLengthOfPointer(NativeString text);

[numthreads(1, 1, 1)]
void main()
{
    StringLiteral name = "name";
    outputBuffer[0] = nativeLength(name);
    outputBuffer[1] = getStringHash(nativeName(0));
    outputBuffer[2] = nativeLengthOfPointer(name);
}
