//TEST:INTERPRET(filecheck=CHECK):

// The interpreter is not a host target, so a `String` in its code is a `StringLiteral`,
// which the interpreter represents as a pointer to the bytes of the literal. A text that
// is selected when the program runs is therefore an ordinary value: it can be the result
// of a ternary, be returned from a function, and sit in an array or in a field. Issue
// #13017 is the crash such a value used to cause when it had no HostVM layout.
//
// Every condition is a call of `cmpF`, because a condition that folds to a constant
// would fold the selection to one literal.

bool cmpF(float a, float b)
{
    return a < b;
}

String choose(bool b)
{
    return b ? "yes" : "no";
}

struct Named
{
    String s;
}

void main()
{
    // CHECK-NOT: error[
    // CHECK: true
    printf("%s\n", cmpF(1.0, 2.0) ? "true" : "false");

    // CHECK-NEXT: no
    String s = choose(cmpF(2.0, 1.0));
    printf("%s\n", s);

    // CHECK-NEXT: x q
    String a[2] = { "x", "y" };
    String b[2] = { "p", "q" };
    String first[2] = cmpF(1.0, 2.0) ? a : b;
    String second[2] = cmpF(2.0, 1.0) ? a : b;
    printf("%s %s\n", first[0], second[1]);

    // CHECK-NEXT: right
    Named left = { "left" };
    Named right = { "right" };
    Named r = cmpF(2.0, 1.0) ? left : right;
    printf("%s\n", r.s);
}
