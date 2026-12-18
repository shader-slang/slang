//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute -std 202c

// `getStringHash` reads the text of its operand when the program is compiled. A `StringLiteral`
// that is selected when the program runs leads back to no single literal, so the call is an
// error (E41023) for a host target as it is for every other target.

RWStructuredBuffer<uint> outputBuffer;
uniform int sel;

[numthreads(1, 1, 1)]
void main()
{
    StringLiteral choice = sel > 0 ? "many" : "one";
    outputBuffer[0] = getStringHash(choice);
//CHECK:                           ^ getStringHash requires string literal
//CHECK:                           ^ getStringHash can only be called when argument is statically resolvable to a string literal
}
