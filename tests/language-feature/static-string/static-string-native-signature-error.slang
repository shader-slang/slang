//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute -std 202c

// The value of a `StaticString` is always the text of a string literal of the program, which a
// function of another language cannot promise for what it returns, so a `StaticString` is no
// type of a native function signature (E41037). A text is passed to a native function as a
// `NativeString`, which a `StaticString` converts to at no cost.

RWStructuredBuffer<uint> outputBuffer;

[DllImport("native")]
int nativeLength(StaticString text);
/*CHECK:
    ^^^^^^^^^^^^ type is not supported in a native function signature
    ^^^^^^^^^^^^ 'nativeLength' cannot use 'StaticString' as a parameter
*/

[DllImport("native")]
StaticString nativeName(int index);
//CHECK:     ^^^^^^^^^^ type is not supported in a native function signature
//CHECK:     ^^^^^^^^^^ 'nativeName' cannot use 'StaticString' as a result

[DllImport("native")]
int nativeLengthOfPointer(NativeString text);

[numthreads(1, 1, 1)]
void main()
{
    StaticString name = "name";
    outputBuffer[0] = nativeLength(name);
    outputBuffer[1] = getStringHash(nativeName(0));
    outputBuffer[2] = nativeLengthOfPointer(name);
}
