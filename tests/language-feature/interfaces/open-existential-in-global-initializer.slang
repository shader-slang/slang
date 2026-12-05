// The initial value of a global variable can open an existential, which needs a temporary for
// the interface-typed value. The temporary is local to the initializer expression: it is not
// another global variable of the module, which would be a global shader parameter.

//TEST:REFLECTION(filecheck=CHECK):-stage compute -entry computeMain -target hlsl -no-codegen

interface IFoo
{
    int f();
}

struct FooImpl : IFoo
{
    int v;
    int f() { return v + 1; }
}

IFoo makeFoo(int v)
{
    FooImpl r;
    r.v = v;
    return r;
}

static int gValue = makeFoo(3).f();

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = gValue;
}

// The only global shader parameter is `outputBuffer`.
//
// CHECK-NOT: implicit global shader parameter
// CHECK: "parameters": [
// CHECK-NEXT: {
// CHECK-NEXT: "name": "outputBuffer",
// CHECK-NOT: "name":
// CHECK: "globalScope":
