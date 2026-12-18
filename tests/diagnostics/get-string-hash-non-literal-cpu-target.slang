//TEST:SIMPLE(diag=CHECK):-target host-cpp -entry main -stage compute

// `getStringHash` takes a `StringLiteral`, whose value is the text of a string literal. On a
// host target a `String` is a string of the running program, so passing one to `getStringHash`
// converts it to `StringLiteral`, and the conversion of a string that the program computes is an
// error (E41051). The compiler reports the conversion and not the `getStringHash`, which hashes
// every `StringLiteral` on a host target.
//
// A shader target, on which a `String` is itself such a text, has no conversion to report and
// rejects the `getStringHash` (E41023): see get-string-hash-non-literal.slang.

RWStructuredBuffer<uint> outputBuffer;
uniform int sel;

[numthreads(1, 1, 1)]
void main()
{
    String s = sel > 0 ? "aaa" : "bbb";
    outputBuffer[0] = getStringHash(s);
//CHECK: E41051
//CHECK:                            ^ a 'String' that the program computes cannot be converted to 'StringLiteral'
}
