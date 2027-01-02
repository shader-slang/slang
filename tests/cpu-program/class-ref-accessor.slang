//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// Checks a `ref` accessor that returns a location inside an object. The accessor reads the
// reference to the object out of `this`, so it holds a reference of its own while it computes
// the location, and it has to give that reference up before it returns: nothing runs after a
// `return`. The caller in turn has to hold the object for as long as it uses the location, also
// when the call of the accessor is the last time that it names the variable. `main` prints the
// number of objects that are still alive, which must be zero.

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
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

struct Wrapper
{
    Handle handle;

    __init() { handle = Handle(); }

    // The location that this accessor returns is inside `this`, and not inside an object.
    property Handle inner
    {
        get { return handle; }

        [mutating]
        ref { return handle; }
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

// The write through the location is the last use of `handle`. The location is inside the
// object, so `handle` has to hold the object until the write is done.
[noinline]
void testLastUse()
{
    var handle = Handle();
    handle.next = new Storage();
}

// The same holds for a location that one accessor returns for the location of another.
[noinline]
void testNestedLastUse()
{
    var wrapper = Wrapper();
    wrapper.inner.next = new Storage();
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    test();
    // CHECK-NEXT: values: 1 2 10 0
    // CHECK-NEXT: next: 4
    testLastUse();
    testNestedLastUse();
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
