//TEST:SIMPLE(diag=CHECK):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK):-target glsl -entry computeMain -stage compute

// A `String` in shader code is a `StaticString`, and a shader target has no form for one that
// the program selects when it runs. Its conversion to `NativeString` therefore has to lead back
// to one literal, and the conversion below is an error (E41050), where it used to reach the
// emitter of the target.
//
// static-string-kernel-runtime.slang covers the CPU targets, which represent the value as a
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
//CHECK:             ^ 'StaticString' does not lead back to a string literal
//CHECK:             ^ this target has no form for a 'StaticString' that is selected when the program runs

    // The two operands below are declared as `String`s, and the conversion of the selected
    // `String` to `NativeString` is the same conversion in this code.
    String big = "big";
    String small = "small";
    show(tid.x > 100 ? big : small);
//CHECK:             ^ 'StaticString' does not lead back to a string literal
//CHECK:             ^ this target has no form for a 'StaticString' that is selected when the program runs
}
