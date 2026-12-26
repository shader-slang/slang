//TEST_IGNORE_FILE:
module "struct-field-initializer-existential-module";

public interface IFoo
{
    int f();
}

public struct FooImpl : IFoo
{
    int v;
    public int f() { return v + 1; }
}

public IFoo makeFoo(int v)
{
    FooImpl r;
    r.v = v;
    return r;
}

public struct Imported
{
    public int a = 1;
    public int x = makeFoo(3).f();
}
