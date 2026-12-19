//TEST:EXECUTABLE:

// Checks that a store runs the deinitializer of the object that it releases at the store, so
// that what the program reads afterward shows what the deinitializer did.
//
// A store releases the value that it overwrites. The compiler makes that release an instruction
// of its own only after the optimization passes, which therefore have to know that such a store,
// and a function that contains one, can run code of the program. Each test below overwrites the
// last reference to a `Tracked` object and prints `gLastDestroyed`, which the deinitializer sets
// to the id of the object.

static int gLastDestroyed = 0;

interface INamed
{
    int getId();
}

class Tracked : INamed
{
    int id;

    __init(int i)
    {
        id = i;
    }

    __deinit
    {
        gLastDestroyed = id;
    }

    int getId()
    {
        return id;
    }
}

struct Pair
{
    Optional<Tracked> first;
    int second;
}

// `Tracked` is the only type that the program stores into `named`, so the field holds a
// reference to an instance of it.
struct NamedHolder
{
    INamed named;
    int count;
}

// `Outer<int>.Box` declares no deinitializer, but destroying one destroys the `Tracked` in its
// field.
struct Outer<T>
{
    class Box
    {
        T value;
        Optional<Tracked> tracked;

        __init(T v, int id)
        {
            value = v;
            tracked = new Tracked(id);
        }
    }
}

struct BoxHolder
{
    Optional<Outer<int>.Box> box;
    int count;
}

[noinline]
void clear(inout Optional<Tracked> slot)
{
    slot = none;
}

[noinline]
void clearFirst(inout Pair pair)
{
    pair.first = none;
}

[noinline]
void makeNone(out Optional<Tracked> result)
{
    result = none;
}

[noinline]
void assign<T>(inout T destination, T source)
{
    destination = source;
}

[noinline]
void copyNamed(inout NamedHolder destination, inout NamedHolder source)
{
    destination.named = source.named;
}

[noinline]
void clearBox(inout BoxHolder holder)
{
    holder.box = none;
}

// The caller writes the global variable before the call and reads it after the call.
[noinline]
void testWriteThenCall()
{
    Optional<Tracked> slot = new Tracked(1);
    gLastDestroyed = 0;
    clear(slot);
    printf("write, call: %d\n", gLastDestroyed);
}

// The caller reads the global variable before the call and after it. `main` resets the
// variable, so this function has no store to it.
[noinline]
void testReadCallRead()
{
    Optional<Tracked> slot = new Tracked(2);
    int before = gLastDestroyed;
    clear(slot);
    int after = gLastDestroyed;
    printf("read, call, read: %d %d\n", before, after);
}

// The callee stores to a field of its `inout` parameter.
[noinline]
void testCalleeStoresToField()
{
    Pair pair;
    pair.first = new Tracked(3);
    pair.second = 0;
    gLastDestroyed = 0;
    clearFirst(pair);
    printf("callee stores to a field: %d\n", gLastDestroyed);
}

// The caller gives up what an `out` argument holds before the call.
[noinline]
void testOutArgument()
{
    Optional<Tracked> slot = new Tracked(4);
    gLastDestroyed = 0;
    makeNone(slot);
    printf("out argument, variable: %d\n", gLastDestroyed);

    Pair pair;
    pair.first = new Tracked(5);
    pair.second = 0;
    gLastDestroyed = 0;
    makeNone(pair.first);
    printf("out argument, field: %d\n", gLastDestroyed);
}

// The type of the value that the callee stores is the generic parameter until the callee is
// specialized.
[noinline]
void testGenericCallee()
{
    Pair pair;
    pair.first = new Tracked(6);
    pair.second = 0;
    Pair empty;
    empty.first = none;
    empty.second = 1;
    gLastDestroyed = 0;
    assign(pair, empty);
    printf("generic callee: %d\n", gLastDestroyed);
}

// No call: the function stores to a field of a local struct.
[noinline]
void testStoreToField()
{
    Pair pair;
    pair.first = new Tracked(7);
    pair.second = 0;
    gLastDestroyed = 0;
    pair.first = none;
    printf("field of a local struct: %d\n", gLastDestroyed);
}

// No call: the function stores to an element of a local array.
[noinline]
void testStoreToElement(int index)
{
    Optional<Tracked> slots[2] = { new Tracked(8), new Tracked(9) };
    gLastDestroyed = 0;
    slots[index] = none;
    printf("element of a local array: %d\n", gLastDestroyed);
}

// The field has an interface type, which stands for `Tracked` until the compiler has found the
// types that the program stores into the field.
[noinline]
void testStoreToInterfaceField()
{
    NamedHolder holder;
    holder.named = new Tracked(10);
    holder.count = 0;
    INamed other = new Tracked(11);
    gLastDestroyed = 0;
    holder.named = other;
    printf("field of an interface type: %d %d\n", gLastDestroyed, holder.named.getId());
}

[noinline]
void testCalleeStoresToInterfaceField()
{
    NamedHolder holder;
    holder.named = new Tracked(12);
    holder.count = 0;
    NamedHolder other;
    other.named = new Tracked(13);
    other.count = 1;
    gLastDestroyed = 0;
    copyNamed(holder, other);
    printf(
        "callee stores to a field of an interface type: %d %d\n",
        gLastDestroyed,
        holder.named.getId());
}

// The class of the field is the result of a specialization of `Outer`.
[noinline]
void testStoreToNestedClassField()
{
    BoxHolder holder;
    holder.box = new Outer<int>.Box(1, 14);
    holder.count = 0;
    gLastDestroyed = 0;
    holder.box = none;
    printf("field of a class nested in a generic struct: %d\n", gLastDestroyed);
}

[noinline]
void testCalleeStoresToNestedClassField()
{
    BoxHolder holder;
    holder.box = new Outer<int>.Box(1, 15);
    holder.count = 0;
    gLastDestroyed = 0;
    clearBox(holder);
    printf("callee stores to a field of a class nested in a generic struct: %d\n", gLastDestroyed);
}

// Two stores to the same field with nothing that reads the field in between. The first store
// destroys the object that the field referred to, and the second one destroys nothing, because
// `other` still refers to its object.
[noinline]
void testOverwrittenStoreToField()
{
    Pair pair;
    pair.first = new Tracked(16);
    pair.second = 0;
    Optional<Tracked> other = new Tracked(17);
    gLastDestroyed = 0;
    pair.first = other;
    int afterFirst = gLastDestroyed;
    pair.first = none;
    int afterSecond = gLastDestroyed;
    printf("overwritten store to a field: %d %d\n", afterFirst, afterSecond);
}

[noinline]
void testOverwrittenStoreToElement(int index)
{
    Optional<Tracked> slots[2] = { new Tracked(18), new Tracked(19) };
    Optional<Tracked> other = new Tracked(20);
    gLastDestroyed = 0;
    slots[index] = other;
    int afterFirst = gLastDestroyed;
    slots[index] = none;
    int afterSecond = gLastDestroyed;
    printf("overwritten store to an element: %d %d\n", afterFirst, afterSecond);
}

export __extern_cpp int main()
{
    testWriteThenCall();
    gLastDestroyed = 0;
    testReadCallRead();
    testCalleeStoresToField();
    testOutArgument();
    testGenericCallee();
    testStoreToField();
    testStoreToElement(1);
    testStoreToInterfaceField();
    testCalleeStoresToInterfaceField();
    testStoreToNestedClassField();
    testCalleeStoresToNestedClassField();
    testOverwrittenStoreToField();
    testOverwrittenStoreToElement(1);
    return 0;
}
