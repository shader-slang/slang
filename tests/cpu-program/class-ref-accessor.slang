//TEST:EXECUTABLE:

// Checks a `ref` accessor that returns a location inside an object. The accessor reads the
// reference to the object out of `this`, so it holds a reference of its own while it computes
// the location, and it has to give that reference up before it returns: nothing runs after a
// `return`. `main` prints the number of objects that are still alive, which must be zero.

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

class Storage
{
    int values[4];
    Optional<Storage> next;
    __init()
    {
        for (int i = 0; i < 4; i++)
            values[i] = 0;
        next = none;
    }
}

struct Handle
{
    Storage storage;

    __init() { storage = new Storage(); }

    __subscript(int index) -> int
    {
        get { return storage.values[index]; }

        [mutating]
        ref { return storage.values[index]; }
    }

    // The location that this accessor returns is a field that holds a reference.
    property Optional<Storage> next
    {
        get { return storage.next; }

        [mutating]
        ref { return storage.next; }
    }
}

[noinline]
void addTen(inout int value)
{
    value += 10;
}

[noinline]
void test()
{
    var handle = Handle();
    handle[0] = 1;
    handle[1] += 2;
    addTen(handle[2]);

    // A copy of the handle refers to the same object, so it sees the writes.
    let copy = handle;
    printf("values: %d %d %d %d\n", copy[0], copy[1], copy[2], copy[3]);

    // Writing a reference through the location releases the reference that was there.
    handle.next = new Storage();
    handle.next = new Storage();
    handle.next.value.values[3] = 4;
    printf("next: %d\n", copy.next.value.values[3]);
}

export __extern_cpp int main()
{
    test();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
