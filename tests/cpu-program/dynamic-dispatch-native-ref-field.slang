//TEST:EXECUTABLE(targets=cpu+llvm):

// An interface implementation with a `NativeRef<T>` field. A `NativeRef<T>` is the address of a
// COM object without a count of its own, so dynamic dispatch packs the field into the AnyValue
// as that address, in the same way as a pointer field. The reference that comes back out of
// the AnyValue must be the address that went in.

[COM("3F6C1B8E-9D42-4A75-B0E3-5C8A7D21F694")]
interface ICounter
{
    int getValue();
}

class Counter : ICounter
{
    int value;

    __init(int v)
    {
        value = v;
    }

    int getValue()
    {
        return value;
    }
}

interface IHolder
{
    // Returns whether this holder refers to the object at `address`.
    bool refersTo(Ptr<void> address);
}

struct NativeHolder : IHolder
{
    NativeRef<ICounter> counter;

    bool refersTo(Ptr<void> address)
    {
        return Ptr<void>(counter) == address;
    }
}

struct EmptyHolder : IHolder
{
    int id;

    bool refersTo(Ptr<void> address)
    {
        return false;
    }
}

[noinline]
IHolder makeHolder(int which, ICounter counter)
{
    if (which == 0)
    {
        NativeHolder holder;
        holder.counter = NativeRef<ICounter>(counter);
        return holder;
    }
    EmptyHolder holder;
    holder.id = which;
    return holder;
}

export __extern_cpp int main()
{
    ICounter first = new Counter(1);
    ICounter second = new Counter(2);
    Ptr<void> firstAddress = NativeRef<ICounter>(first);
    Ptr<void> secondAddress = NativeRef<ICounter>(second);

    printf("native holder refers to first: %d\n", int(makeHolder(0, first).refersTo(firstAddress)));
    printf("native holder refers to second: %d\n", int(makeHolder(0, first).refersTo(secondAddress)));
    printf("empty holder refers to first: %d\n", int(makeHolder(1, first).refersTo(firstAddress)));
    return 0;
}
