//TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target glsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute -std 202c

// A `String` in shader code is a `StringLiteral`, and a shader target has no form for one that
// the program selects when it runs. Its conversion to `NativeString` therefore has to lead back
// to one literal, and the conversion below is an error (E41050) in every language version,
// where it used to reach the emitter of the target.
//
// string-literal-kernel-runtime.slang covers the CPU targets, which represent the value as a
// pointer and accept the selection.

void show(NativeString text)
{
    printf(text);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    show(tid.x > 200 ? "too big" : "way too big");
//CHECK:             ^ 'StringLiteral' does not lead back to a string literal
//CHECK:             ^ this target has no form for a 'StringLiteral' that is selected when the program runs
}
