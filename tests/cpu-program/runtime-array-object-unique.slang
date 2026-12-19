//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks `__isUniquelyReferenced`, which a container with value semantics uses to decide whether
// it has to copy its array before a write. `Values` is such a container in miniature: a copy
// of it shares the array, and the first write to either copy gives that copy an array of its
// own. Each case returns a value that shows which arrays a write changed, and `main` prints the
// number of objects that are still alive after each case, which must be zero.

import slang.collections;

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

class Node
{
    int value;
    __init(int v) { value = v; }
}

struct Values<T>
{
    Optional<RuntimeArrayObject<T>> elements = none;
    int count = 0;

    // The number of times a write had to copy the array.
    int copies = 0;

    [mutating]
    void makeUnique()
    {
        if (__isUniquelyReferenced(elements))
            return;
        let copy = new RuntimeArrayObject<T>(count);
        if (let shared = elements)
        {
            for (int i = 0; i < count; i++)
                copy[i] = shared[i];
            copies++;
        }
        elements = copy;
    }

    __init(int n)
    {
        elements = new RuntimeArrayObject<T>(n);
        count = n;
        copies = 0;
    }

    T get(int index) { return elements.value[index]; }

    [mutating]
    void set(int index, T value)
    {
        makeUnique();
        elements.value[index] = value;
    }
}

// The answer is about the reference in the variable: it is the only one until a copy shares
// the array, and again once the copy is gone.
[noinline]
int testVariable()
{
    Optional<RuntimeArrayObject<int>> array = none;
    int result = 0;
    if (__isUniquelyReferenced(array))
        result += 1;
    array = new RuntimeArrayObject<int>(2);
    if (__isUniquelyReferenced(array))
        result += 10;
    {
        let alias = array;
        if (__isUniquelyReferenced(array))
            result += 100;
        result += alias.value.getCount() * 10000;
    }
    if (__isUniquelyReferenced(array))
        result += 1000;
    return result;
}

[noinline]
int testRequiredReference()
{
    RuntimeArrayObject<int> array = new RuntimeArrayObject<int>(2);
    int result = 0;
    if (__isUniquelyReferenced(array))
        result += 1;
    let alias = array;
    if (__isUniquelyReferenced(array))
        result += 10;
    return result + alias.getCount() * 100;
}

// A write to a container that shares its array with a copy leaves the copy unchanged, and
// further writes to the same container copy nothing.
[noinline]
int testCopyOnWrite()
{
    Values<int> a = Values<int>(3);
    a.set(0, 1);
    a.set(1, 2);
    Values<int> b = a;
    b.set(0, 50);
    b.set(1, 60);
    a.set(2, 7);
    return a.get(0) + a.get(1) * 10 + a.get(2) * 100 + b.get(0) * 1000 + b.get(1) * 100000 +
           (a.copies + b.copies) * 10000000;
}

// The copy holds its own references to the nodes, which both arrays release.
[noinline]
int testCopyOnWriteOfReferences()
{
    Values<Node> a = Values<Node>(2);
    a.set(0, new Node(1));
    a.set(1, new Node(2));
    Values<Node> b = a;
    b.set(1, new Node(30));
    return a.get(0).value + a.get(1).value * 10 + b.get(0).value * 100 + b.get(1).value * 1000 +
           b.copies * 100000;
}

[noinline]
int writeBoth(Values<int> source, inout Values<int> target)
{
    target.set(0, 9);
    return source.get(0);
}

// A function that reads one parameter and writes another must see them as two values, also
// when the caller passes the same variable for both.
[noinline]
int testAliasedArguments()
{
    Values<int> a = Values<int>(1);
    a.set(0, 4);
    int seen = writeBoth(a, a);
    return seen + a.get(0) * 10 + a.copies * 100;
}

// A value that was read before the write still refers to the old array, even though nothing
// between the read and the write drops a reference.
[noinline]
int testSavedValue(inout Values<int> values)
{
    let saved = values.elements;
    values.set(0, 8);
    return saved.value[0] + values.get(0) * 10 + values.copies * 100;
}

struct Document
{
    Values<int> lines;
    int id;
}

// A container that is a field of another struct is copied and written like a variable.
[noinline]
int testNestedField()
{
    Document a;
    a.lines = Values<int>(2);
    a.id = 1;
    a.lines.set(0, 3);
    Document b = a;
    b.lines.set(0, 4);
    return a.lines.get(0) + b.lines.get(0) * 10 + (a.lines.copies + b.lines.copies) * 100;
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("variable: %d, live objects: %d\n", testVariable(), int(liveObjectCount()));
    // CHECK-NEXT: variable: 21010, live objects: 0
    printf(
        "required reference: %d, live objects: %d\n",
        testRequiredReference(),
        int(liveObjectCount()));
    // CHECK-NEXT: required reference: 201, live objects: 0
    printf("copy on write: %d, live objects: %d\n", testCopyOnWrite(), int(liveObjectCount()));
    // CHECK-NEXT: copy on write: 16050721, live objects: 0
    printf(
        "copy on write of references: %d, live objects: %d\n",
        testCopyOnWriteOfReferences(),
        int(liveObjectCount()));
    // CHECK-NEXT: copy on write of references: 130121, live objects: 0
    printf(
        "aliased arguments: %d, live objects: %d\n",
        testAliasedArguments(),
        int(liveObjectCount()));
    // CHECK-NEXT: aliased arguments: 194, live objects: 0
    Values<int> values = Values<int>(1);
    values.set(0, 5);
    printf("saved value: %d, live objects: %d\n", testSavedValue(values), int(liveObjectCount()));
    // CHECK-NEXT: saved value: 185, live objects: 0
    printf("nested field: %d, live objects: %d\n", testNestedField(), int(liveObjectCount()));
    // CHECK-NEXT: nested field: 143, live objects: 0
    return 0;
    // CHECK-NEXT: }
}
