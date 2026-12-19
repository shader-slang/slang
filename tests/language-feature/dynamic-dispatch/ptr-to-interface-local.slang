// Taking the address of a local interface-typed variable is not supported.
// The existential value has an internal representation (tagged union / AnyValue)
// that cannot be addressed as its declared interface type. With the `&` operator
// removed from the language, `__getAddress` reports the rejection (the `&`
// spelling now reports the operator error before reaching this rule).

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
