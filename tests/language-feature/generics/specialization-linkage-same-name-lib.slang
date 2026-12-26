//TEST_IGNORE_FILE:

// Library half of `specialization-linkage-same-name.slang`. It declares the interface and the
// generic conformance, and it specializes the conformance with types that are built from its own
// `struct S`.

module "specialization-linkage-same-name-lib";

[anyValueSize(32)]
public interface IValue
{
    public int get();
}

// `get` returns the size of `T`, which tells the specializations of `Wrapper` apart at run time.
public struct Wrapper<T> : IValue
{
    public T value;
    public int get() { return sizeof(T); }
}

// The importing module declares a struct with the same name and a different size.
struct S
{
    int x;
}

public IValue makeLibValue(int kind)
{
    if (kind == 0)
    {
        Wrapper<S[4]> array = {};
        return array;
    }
    Wrapper<Optional<S>> optional = {};
    return optional;
}
