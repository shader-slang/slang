// Taking the address of a local interface-typed variable is not supported on this
// target: with the `&` operator removed from the language, `__getAddress` is the
// address-taking spelling, and IR validation rejects function-local pointees on GPU
// targets regardless of the pointee's type (the front end accepts the existential's
// UserPointer the same as any local's). The `&` spelling reports the operator error
// before reaching any address-taking rule.

//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target spirv

interface IFoo
{
    int getVal();
}

struct Alpha : IFoo
{
    int x;
    int getVal() { return x + 1; }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Alpha a;
    a.x = 9;
    IFoo local = a;

    // CHECK: error[E31160]
    IFoo* p = __getAddress(local);
}
