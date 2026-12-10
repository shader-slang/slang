// A field initializer that opens an existential needs a temporary for the interface-typed value.
// The temporary is local to the initializer expression: it is not another field of the `struct`,
// so the layout of the `struct` and the parameters of its synthesized constructor are those of
// the declared fields.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF): -output-using-type
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -stage compute -entry computeMain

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

// HLSL: struct Simple_0
// HLSL-NEXT: {
// HLSL-NEXT: int a_{{[0-9]+}};
// HLSL-NEXT: int x_{{[0-9]+}};
// HLSL-NEXT: int b_{{[0-9]+}};
// HLSL-NEXT: };
struct Simple
{
    int a = 1;
    int x = makeFoo(3).f();
    int b = 2;
}

struct WithExplicitInit
{
    int x = makeFoo(10).f();
    int y;
    __init(int v) { y = v; }
}

struct Generic<T>
{
    T t;
    int x = makeFoo(20).f();
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Simple s = Simple();
    // BUF: 4
    outputBuffer[0] = s.x;
    // BUF-NEXT: 3
    outputBuffer[1] = s.a + s.b;

    // The synthesized constructor takes one argument per declared field.
    Simple s2 = Simple(5, 6, 7);
    // BUF-NEXT: 18
    outputBuffer[2] = s2.a + s2.x + s2.b;

    // BUF-NEXT: 12
    outputBuffer[3] = sizeof(Simple);

    WithExplicitInit e = WithExplicitInit(100);
    // BUF-NEXT: 111
    outputBuffer[4] = e.x + e.y;

    Generic<int> g = Generic<int>(1000);
    // BUF-NEXT: 1021
    outputBuffer[5] = g.x + g.t;

    // BUF-NEXT: 8
    outputBuffer[6] = sizeof(Generic<int>);
}
