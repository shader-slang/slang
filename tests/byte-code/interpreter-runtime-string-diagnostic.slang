//TEST:INTERPRET(filecheck=CHECK,exit-code=1):

// A *runtime* `String` value has no representation on the slangi CPU interpreter. The
// interpreter is not a host target, so a `String` in its code is a `StringLiteral`: a
// text that is known when the program is compiled, with no HostVM byte layout. A value
// that is selected when the program runs would land in a 0-byte working-set slot, and
// `printf`'s `%s` handler would then dereference garbage as a `const char*` and SIGSEGV.
// The interpreter must instead report a clean diagnostic (error 52014), which names the
// type `StringLiteral`. See issue #13017.
//
// The condition must be genuinely runtime (a call to `cmpF`, not a compile-time
// constant): a constant-foldable condition folds the ternary to a string literal,
// which is representable. interpreter-representable-string.slang covers the cases
// that must still work.

bool cmpF(float a, float b)
{
    return a < b;
}

void main()
{
    //CHECK-NOT: error[E99999]
    //CHECK-NOT: error[E99997]
    //CHECK-NOT: 'Tuple'
    // An E52014 diagnostic fires for the runtime `StringLiteral` value (the ternary result).
    // The value is an operand of the `printf` itself, so no diagnostic, before or after,
    // names a `Tuple` that the program does not mention.
    // interpreter-runtime-string-struct.slang covers an aggregate that contains an
    // unrepresentable type.
    //CHECK-DAG: error[E52014]
    //CHECK-DAG: 'StringLiteral' has no HostVM layout
    //CHECK-NOT: 'Tuple'
    // No internal-error/abort path may follow the diagnostics either.
    //CHECK-NOT: error[E99999]
    //CHECK-NOT: error[E99997]
    printf("%s\n", cmpF(1.0, 2.0) ? "true" : "false");
}
