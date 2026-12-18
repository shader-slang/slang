//TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target cpp -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute -std 202c

// A `String` in shader code is a `StringLiteral`, and its conversion to `NativeString` reads
// its text. A string that the program selects when it runs leads back to no single literal, so
// the conversion is an error (E41050) in every language version, where it used to reach the
// emitter of the target.

void show(NativeString text)
{
    printf(text);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    show(tid.x > 200 ? "too big" : "way too big");
//CHECK:             ^ text of a string constant is not known
//CHECK:             ^ this conversion reads the text of a 'StringLiteral' that the compiler cannot trace back to a string literal
}
