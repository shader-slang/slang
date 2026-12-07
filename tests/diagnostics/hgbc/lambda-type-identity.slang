//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target hgbc

// `__lambda_type` names a lambda type by its module and the hashed mangled name of its
// declaration, as HGVM reflection names do. Reflection names are parsed as expressions, so the
// references below appear in expression position. A reference that cannot be resolved is
// reported instead of being matched to some other declaration.

[host]
void run()
{
    let increment = (uint x) => x + 1;

    // The module is not part of the program.
    let missingModule = sizeof(__lambda_type("no-such-module", _Sh0123456789ABCDEF));

    // The module exists, but none of its lambdas has this identity.
    let missingLambda = sizeof(__lambda_type("lambda-type-identity", _Sh0123456789ABCDEF));
}

// CHECK: module 'no-such-module' is not available to resolve lambda type '_Sh0123456789ABCDEF'
// CHECK: module 'lambda-type-identity' has no lambda with identity '_Sh0123456789ABCDEF'
