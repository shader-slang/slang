//TEST:INTERPRET(filecheck=CHECK,exit-code=1):

// A value whose type has no HostVM byte layout has no representation on the slangi CPU
// interpreter. `HitObject` is such a type. A value of it that is selected when the
// program runs would land in a 0-byte working-set slot, and the interpreter would then
// read garbage through it. The interpreter must instead report a clean diagnostic
// (error 52014), which names the type. See issue #13017, where the type was `String`;
// interpreter-runtime-string.slang covers the `String` values, which the interpreter can
// represent.
//
// The condition must be genuinely runtime (a call to `cmpF`, not a compile-time
// constant), so that the ternary lowers its result into a block parameter.

bool cmpF(float a, float b)
{
    return a < b;
}

void main()
{
    HitObject a;
    HitObject b;
    //CHECK-NOT: error[E99999]
    //CHECK-NOT: error[E99997]
    //CHECK-NOT: 'Tuple'
    // An E52014 diagnostic fires for the runtime `HitObject` value (the ternary result).
    // The value is an operand of the `printf` itself, so no diagnostic, before or after,
    // names a `Tuple` that the program does not mention.
    // interpreter-no-layout-struct.slang covers an aggregate that contains an
    // unrepresentable type.
    //CHECK-DAG: error[E52014]
    //CHECK-DAG: 'HitObject' has no HostVM layout
    //CHECK-NOT: 'Tuple'
    // No internal-error/abort path may follow the diagnostics either.
    //CHECK-NOT: error[E99999]
    //CHECK-NOT: error[E99997]
    printf("%d\n", cmpF(1.0, 2.0) ? a : b);
}
