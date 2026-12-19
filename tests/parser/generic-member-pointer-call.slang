//TEST:INTERPRET(filecheck=CHECK):
// Regression test for https://github.com/shader-slang/slang/issues/9810

struct Foo
{
    int Bar<int N>()
    {
        return N;
    }

    int Bar<int N>(int x) 
    { 
        return N + x; 
    }
};

void main()
{
    Foo f;
    Foo* foo = __getAddress(f);

    // A generic member call through a pointer must compile (no error 30101)
    // AND return the correct value.
    //CHECK: 42
    printf("%d\n", foo->Bar<42>());
}
