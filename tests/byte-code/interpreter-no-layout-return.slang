//TEST:INTERPRET(filecheck=CHECK,exit-code=1):

// Companion to interpreter-no-layout-diagnostic.slang (issue #13017): a value whose type
// has no HostVM layout is unrepresentable however it is materialized, not only as a
// ternary result. Here it is returned from a function and bound to a named local, which
// exercises the valid-`sourceLoc` reporting branch (the ternary repro exercises the
// synthesized phi-parameter's first-use fallback).

bool cmpF(float a, float b)
{
    return a < b;
}

HitObject choose(bool b)
{
    HitObject yes;
    HitObject no;
    return b ? yes : no;
}

void main()
{
    HitObject s = choose(cmpF(1.0, 2.0));
    //CHECK-DAG: error[E52014]
    //CHECK-DAG: 'HitObject' has no HostVM layout
    //CHECK-NOT: error[E99999]
    //CHECK-NOT: error[E99997]
    printf("%d\n", s);
}
