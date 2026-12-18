//TEST:INTERPRET(filecheck=CHECK):

// A declaration whose name is also a keyword hides the keyword in the scope of the declaration.
// The name is an ordinary name there, so a statement or an expression that starts with it uses
// the declaration.

// A local variable named `defer`, assigned by a statement that starts with its name.
int localNamedDefer()
{
    int defer = 1;
    defer = 2;
    return defer;
}

// A local variable named `throw`, updated by a statement that starts with its name.
int localNamedThrow()
{
    int throw = 3;
    throw += 4;
    return throw;
}

// A function named `defer`, called by a statement that starts with its name.
namespace functionName
{
    void defer(inout int x)
    {
        x = 5;
    }

    int test()
    {
        int v = 0;
        defer(v);
        return v;
    }
}

// A parameter named `discard`, updated by a statement that starts with its name.
int parameterNamedDiscard(int discard)
{
    discard *= 2;
    return discard;
}

// A field named `break`, assigned by a statement that starts with its name.
struct Counter
{
    int break;

    [mutating]
    void set(int value)
    {
        break = value;
    }
}

// Local variables named `new` and `each`, read by an expression that starts with `new`.
int localsNamedNewAndEach()
{
    int new = 3;
    int each = 4;
    return new + each;
}

void main()
{
    //CHECK: localNamedDefer=2
    printf("localNamedDefer=%d\n", localNamedDefer());

    //CHECK: localNamedThrow=7
    printf("localNamedThrow=%d\n", localNamedThrow());

    //CHECK: functionNamedDefer=5
    printf("functionNamedDefer=%d\n", functionName.test());

    //CHECK: parameterNamedDiscard=8
    printf("parameterNamedDiscard=%d\n", parameterNamedDiscard(4));

    Counter counter;
    counter.set(9);
    //CHECK: fieldNamedBreak=9
    printf("fieldNamedBreak=%d\n", counter.break);

    //CHECK: localsNamedNewAndEach=7
    printf("localsNamedNewAndEach=%d\n", localsNamedNewAndEach());
}
