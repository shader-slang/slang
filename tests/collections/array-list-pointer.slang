//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks `ArrayList.withElementPointer`, which lends the elements of a list to a function
// for the time of one call: the function gets a pointer to the first element, which it can
// read and write through and pass to a native function. Each case returns a value that shows
// what the function saw and what the list holds afterwards, and `main` prints the number of
// objects that are still alive after each case, which must be zero.
//
// `array-list-pointer-append.slang`, `array-list-pointer-clear.slang`,
// `array-list-pointer-assign.slang` and `array-list-pointer-copy.slang` cover the uses of a
// lent list that end the program.

import slang.collections;

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

// Stands for a native function that takes pointers to its input and its output.
void copyInts(Ptr<int> destination, Ptr<int> source, int count)
{
    __intrinsic_asm "memcpy($0, $1, size_t($2) * sizeof(int32_t))";
}

class Node
{
    int value;
    __init(int v) { value = v; }
}

struct Item
{
    Node node;
    int weight;
}

class Owner
{
    ArrayList<int> list;
}

ArrayList<int> makeList(int count)
{
    var list = ArrayList<int>();
    for (int i = 0; i < count; i++)
        list.append(i + 1);
    return list;
}

// The function reads and writes the elements, and the call returns its result.
[noinline]
int testReadAndWrite()
{
    var list = makeList(4);
    int scale = 10;
    int sum = list.withElementPointer((Ptr<int> p, int n) =>
    {
        int s = 0;
        for (int i = 0; i < n; i++)
        {
            p[i] = p[i] * scale;
            s += p[i];
        }
        return s;
    });
    return sum * 100 + list[3];
}

// A function without a result, and a native function that gets the pointers of two lists.
[noinline]
int testNativeFunction()
{
    var source = makeList(4);
    var destination = makeList(4);
    destination.withElementPointer((Ptr<int> d, int n) =>
    {
        // `source` is a copy that the lambda captured, and a captured value is not mutable.
        var from = source;
        from.withElementPointer((Ptr<int> s, int m) => { copyInts(d, s + 1, m - 1); });
    });
    return destination[0] * 1000 + destination[1] * 100 + destination[2] * 10 + destination[3];
}

[noinline]
int testEmptyList()
{
    var list = ArrayList<int>();
    int count = list.withElementPointer((Ptr<int> p, int n) => n);
    list.append(7);
    return count * 10 + list[0];
}

// A copy that was made before the call keeps its elements.
[noinline]
int testEarlierCopy()
{
    var first = makeList(3);
    var second = first;
    first.withElementPointer((Ptr<int> p, int n) => { p[0] = 9; });
    return first[0] * 10 + second[0];
}

// A lambda that refers to the list captures a copy of it from before the call.
[noinline]
int testCapturedCopy()
{
    var list = makeList(3);
    int captured = list.withElementPointer((Ptr<int> p, int n) =>
    {
        p[0] = 9;
        return list[0];
    });
    return captured * 10 + list[0];
}

[noinline]
int testElementsWithReferences()
{
    var items = ArrayList<Item>();
    items.append(Item(new Node(1), 10));
    items.append(Item(new Node(2), 20));
    int sum = items.withElementPointer((Ptr<Item> p, int n) =>
    {
        int s = 0;
        for (int i = 0; i < n; i++)
            s += p[i].weight + p[i].node.value;
        p[0].weight = 5;
        return s;
    });
    return sum * 100 + items[0].weight * 10 + items.count;
}

// The program can read a lent list, and make a copy of it that it does not keep.
[noinline]
int testReadDuringCall()
{
    let owner = new Owner();
    owner.list = makeList(3);
    int seen = owner.list.withElementPointer((Ptr<int> p, int n) =>
    {
        p[0] = 8;
        let copy = owner.list;
        return owner.list[0] * 100 + copy[2] * 10 + owner.list.count;
    });
    return seen;
}

// The list is not lent after the call: it and its copies can be modified again.
[noinline]
int testModifyAfterCall()
{
    var first = makeList(2);
    first.withElementPointer((Ptr<int> p, int n) => { p[1] = 6; });
    var second = first;
    second.append(3);
    first.clear();
    first.append(4);
    return first[0] * 1000 + second[1] * 100 + first.count * 10 + second.count;
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("read and write: %d, live objects: %d\n", testReadAndWrite(), int(liveObjectCount()));
    // CHECK-NEXT: read and write: 10040, live objects: 0
    printf("native function: %d, live objects: %d\n", testNativeFunction(), int(liveObjectCount()));
    // CHECK-NEXT: native function: 2344, live objects: 0
    printf("empty list: %d, live objects: %d\n", testEmptyList(), int(liveObjectCount()));
    // CHECK-NEXT: empty list: 7, live objects: 0
    printf("earlier copy: %d, live objects: %d\n", testEarlierCopy(), int(liveObjectCount()));
    // CHECK-NEXT: earlier copy: 91, live objects: 0
    printf("captured copy: %d, live objects: %d\n", testCapturedCopy(), int(liveObjectCount()));
    // CHECK-NEXT: captured copy: 19, live objects: 0
    printf(
        "elements with references: %d, live objects: %d\n",
        testElementsWithReferences(),
        int(liveObjectCount()));
    // CHECK-NEXT: elements with references: 3352, live objects: 0
    printf(
        "read during the call: %d, live objects: %d\n",
        testReadDuringCall(),
        int(liveObjectCount()));
    // CHECK-NEXT: read during the call: 833, live objects: 0
    printf(
        "modify after the call: %d, live objects: %d\n",
        testModifyAfterCall(),
        int(liveObjectCount()));
    // CHECK-NEXT: modify after the call: 4613, live objects: 0
    return 0;
    // CHECK-NEXT: }
}
