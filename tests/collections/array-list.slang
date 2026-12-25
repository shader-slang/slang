//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks `ArrayList<T>` of the `collections` module: a list grows as elements are added, a copy
// of a list has its own elements, and a list releases the references that its elements hold
// when an element is removed or replaced and when the list goes away. Each case prints what it
// read, and `main` prints the number of objects that are still alive after each case, which
// must be zero.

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

// Prints when it is created and destroyed, so that the output shows when a list releases it.
class Guard
{
    int id;
    __init(int i)
    {
        id = i;
        printf("  create %d\n", id);
    }
    __deinit { printf("  destroy %d\n", id); }
}

struct Entry
{
    Node node;
    int weight;
}

// An element that holds an object in a field.
struct Slot
{
    Guard guard;
    int tag;
}

void printInts(ArrayList<int> list)
{
    printf(" [");
    for (int i = 0; i < list.count; i++)
        printf(" %d", list[i]);
    printf(" ]");
}

void printNodes(ArrayList<Node> list)
{
    printf(" [");
    for (int i = 0; i < list.count; i++)
        printf(" %d", list[i].value);
    printf(" ]");
}

[noinline]
int sum(ArrayList<int> list)
{
    int result = 0;
    for (int i = 0; i < list.count; i++)
        result += list[i];
    return result;
}

// A list without an initial value is empty and has no array.
[noinline]
void testEmpty()
{
    ArrayList<int> list;
    ArrayList<Node> nodes = ArrayList<Node>();
    printf("  counts: %d %d, capacities: %d %d\n", list.count, nodes.count,
        list.capacity, nodes.capacity);
}

// The capacity doubles, so appending a thousand elements allocates only a few arrays.
[noinline]
void testAppend()
{
    ArrayList<int> list;
    int growths = 0;
    for (int i = 0; i < 1000; i++)
    {
        let capacity = list.capacity;
        list.append(i);
        if (list.capacity != capacity)
            growths++;
    }
    printf("  count: %d, sum: %d, growths: %d, capacity: %d\n", list.count, sum(list),
        growths, list.capacity);
}

[noinline]
void testSubscript()
{
    ArrayList<int> list;
    for (int i = 0; i < 4; i++)
        list.append(i + 1);
    list[1] = 7;
    list[3] += 2;
    printf("  list:");
    printInts(list);
    printf("\n");
}

[noinline]
void testInsertAndRemove()
{
    ArrayList<int> list;
    list.insert(0, 3);
    list.insert(0, 1);
    list.insert(1, 2);
    list.insert(3, 5);
    list.insert(3, 4);
    printf("  inserted:");
    printInts(list);
    let middle = list.removeAt(1);
    let last = list.removeLast();
    let first = list.removeAt(0);
    printf(", removed: %d %d %d, left:", middle, last, first);
    printInts(list);
    printf("\n");
}

// A list that was cleared keeps its array, unless another list shares the array.
[noinline]
void testClear()
{
    ArrayList<int> list;
    for (int i = 0; i < 5; i++)
        list.append(i);
    list.clear();
    printf("  count: %d, capacity: %d\n", list.count, list.capacity);

    list.append(6);
    ArrayList<int> copy = list;
    list.clear();
    printf("  count: %d, capacity: %d, copy:", list.count, list.capacity);
    printInts(copy);
    list.append(7);
    printf(", list:");
    printInts(list);
    printf(", copy:");
    printInts(copy);
    printf("\n");
}

// A list that reserved room keeps its array until it holds more elements than that.
[noinline]
void testReserve()
{
    ArrayList<int> list;
    list.reserve(100);
    printf("  count: %d, capacity: %d", list.count, list.capacity);
    for (int i = 0; i < 100; i++)
        list.append(i);
    list.reserve(10);
    printf(", capacity when full: %d", list.capacity);
    list.append(100);
    printf(", capacity after one more: %d\n", list.capacity);
}

// A write to a list that shares its array with a copy leaves the copy unchanged.
[noinline]
void testCopyOnWrite()
{
    ArrayList<int> a;
    a.append(1);
    a.append(2);
    ArrayList<int> b = a;
    b[0] = 5;
    b.append(6);
    a.append(3);
    ArrayList<int> c = a;
    c.removeLast();
    ArrayList<int> d = a;
    d.insert(0, 9);
    ArrayList<int> e = a;
    e.removeAt(0);
    ArrayList<int> f = a;
    f.reserve(10);
    f.append(4);
    printf("  a:");
    printInts(a);
    printf(", b:");
    printInts(b);
    printf(", c:");
    printInts(c);
    printf(", d:");
    printInts(d);
    printf(", e:");
    printInts(e);
    printf(", f:");
    printInts(f);
    printf("\n");
}

// The first write to a list that shares its array gives the list an array with the room that
// the write needs, whatever the capacity of the shared array is.
[noinline]
void testCapacityOfCopy()
{
    ArrayList<int> a;
    a.reserve(50);
    for (int i = 0; i < 3; i++)
        a.append(i);
    ArrayList<int> b = a;
    b[0] = 5;
    ArrayList<int> c = a;
    c.append(6);
    ArrayList<int> d = a;
    d.reserve(20);
    printf("  capacities: %d %d %d %d\n", a.capacity, b.capacity, c.capacity,
        d.capacity);
}

[noinline]
void appendTo(inout ArrayList<int> list, int value)
{
    list.append(value);
}

[noinline]
ArrayList<int> withAppended(ArrayList<int> list, int value)
{
    var result = list;
    result.append(value);
    return result;
}

[noinline]
int readAndWrite(ArrayList<int> source, inout ArrayList<int> target)
{
    target[0] = 9;
    target.append(8);
    return sum(source);
}

// A function changes the list of its caller only through an `inout` parameter, and a parameter
// that it reads is a value of its own, also when the caller passes the same list for both.
[noinline]
void testParameters()
{
    ArrayList<int> a;
    a.append(1);
    appendTo(a, 2);
    let b = withAppended(a, 3);
    let seen = readAndWrite(a, a);
    printf("  a:");
    printInts(a);
    printf(", b:");
    printInts(b);
    printf(", sum that the function saw: %d\n", seen);
}

// A list that is not shared is written in place, also when the statement that writes it reads
// it or passes it to a function. A write that copied the array would change the capacity.
[noinline]
void testWritesInPlace()
{
    ArrayList<int> list;
    list.reserve(16);
    int copies = 0;
    for (int i = 0; i < 8; i++)
    {
        list.append(list.count + 1);
        list[i] = list[i] + sum(list);
        list.insert(0, sum(list));
        list.append(list.removeAt(0) + list.removeLast());
        if (list.capacity != 16)
            copies++;
    }
    printf("  copies: %d, list:", copies);
    printInts(list);
    printf("\n");
}

// The list holds a reference to each node, and a copy of the list holds its own.
[noinline]
void testNodes()
{
    ArrayList<Node> a;
    for (int i = 0; i < 5; i++)
        a.append(new Node(i + 1));
    let kept = a[1];
    a[1] = new Node(7);
    ArrayList<Node> b = a;
    b[0] = new Node(9);
    b.removeLast();
    a.removeAt(2);
    printf("  a:");
    printNodes(a);
    printf(", b:");
    printNodes(b);
    printf(", kept: %d\n", kept.value);
}

// An element that is a struct is read and written as a whole or one field at a time.
[noinline]
void testStructElements()
{
    ArrayList<Entry> list;
    for (int i = 0; i < 3; i++)
    {
        Entry entry;
        entry.node = new Node(i + 1);
        entry.weight = 10;
        list.append(entry);
    }
    var first = list[0];
    first.weight = 20;
    list[0] = first;
    list[1].weight = 30;
    list[2].node = new Node(5);
    let removed = list.removeAt(1);
    printf("  removed: %d %d, left:", removed.node.value, removed.weight);
    for (int i = 0; i < list.count; i++)
        printf(" %d %d", list[i].node.value, list[i].weight);
    printf("\n");
}

// A string is counted by the C++ code that the compiler generates and not by an instruction,
// so this case checks that moving, copying and removing elements keeps the strings intact.
[noinline]
void testStrings()
{
    ArrayList<String> list;
    for (int i = 0; i < 20; i++)
        list.append("element");
    list.insert(0, "first");
    var copy = list;
    copy[1] = "x";
    let removed = list.removeAt(0);
    list.removeLast();
    int length = 0;
    for (int i = 0; i < list.count; i++)
        length += list[i].getLength();
    int copyLength = 0;
    for (int i = 0; i < copy.count; i++)
        copyLength += copy[i].getLength();
    printf("  lengths: %d %d %d\n", removed.getLength(), length, copyLength);
}

// A list of lists copies an inner list when one of two outer lists changes it.
[noinline]
void testNested()
{
    ArrayList<ArrayList<int>> rows;
    for (int i = 0; i < 3; i++)
    {
        ArrayList<int> row;
        for (int j = 0; j <= i; j++)
            row.append(i + j);
        rows.append(row);
    }
    var copy = rows;
    copy[0].append(8);
    copy[2][1] = 9;
    copy.removeAt(1);
    printf("  rows:");
    for (int i = 0; i < rows.count; i++)
        printInts(rows[i]);
    printf(", copy:");
    for (int i = 0; i < copy.count; i++)
        printInts(copy[i]);
    printf("\n");
}

[noinline]
void bump(inout int value)
{
    value += 10;
}

// An element is modified where it is, and not read, modified and written back. A row that was
// read and written back would share its array with the copy for the time of the write, so the
// write would give it a new array, and its capacity would no longer be the reserved one.
[noinline]
void testElementsInPlace()
{
    ArrayList<ArrayList<int>> rows;
    for (int i = 0; i < 4; i++)
    {
        ArrayList<int> row;
        row.reserve(8);
        row.append(i);
        rows.append(row);
    }
    rows[0].append(7);          // a `[mutating]` method that is called on an element
    appendTo(rows[1], 7);       // an element as an `inout` argument
    rows[2][0] = 5;             // an assignment to an element of an element
    rows[3][0] += 5;
    bump(rows[3][0]);
    printf("  rows:");
    for (int i = 0; i < rows.count; i++)
        printInts(rows[i]);
    printf(", capacities:");
    for (int i = 0; i < rows.count; i++)
        printf(" %d", rows[i].capacity);
    printf("\n");

    // A list that shares its array is given an array of its own before it hands out the
    // location of an element, so the copy keeps the old elements.
    ArrayList<int> list;
    list.append(1);
    list.append(2);
    let copy = list;
    bump(list[0]);
    list[1] += 1;
    printf("  list:");
    printInts(list);
    printf(", copy:");
    printInts(copy);
    printf("\n");
}

class Scene
{
    ArrayList<Node> nodes;
    __init() { nodes = ArrayList<Node>(); }
}

// A list that is a field of an object is written in place, and a copy of the field is a value
// of its own.
[noinline]
void testField()
{
    let scene = new Scene();
    for (int i = 0; i < 3; i++)
        scene.nodes.append(new Node(i + 1));
    let snapshot = scene.nodes;
    scene.nodes[0] = new Node(4);
    scene.nodes.removeLast();
    printf("  field:");
    printNodes(scene.nodes);
    printf(", snapshot:");
    printNodes(snapshot);
    printf("\n");
}

void doubleAll<TList : IRWArray<int>>(inout TList list)
{
    for (int i = 0; i < list.getCount(); i++)
        list[i] = list[i] * 2;
}

// A list is an array to code that is generic over `IRWArray`.
[noinline]
void testInterface()
{
    ArrayList<int> list;
    for (int i = 0; i < 4; i++)
        list.append(i + 1);
    let original = list;
    doubleAll(list);
    printf("  doubled:");
    printInts(list);
    printf(", original:");
    printInts(original);
    printf("\n");
}

// A list releases an element when the element is removed or replaced, and not later.
[noinline]
void testGuards()
{
    ArrayList<Guard> list;
    for (int i = 0; i < 6; i++)
        list.append(new Guard(i));
    printf("  replace 1\n");
    list[1] = new Guard(11);
    printf("  remove the last\n");
    list.removeLast();
    printf("  remove 0\n");
    list.removeAt(0);
    printf("  keep the last\n");
    let kept = list.removeLast();
    printf("  clear\n");
    list.clear();
    printf("  end of the scope of %d\n", kept.id);
}

// A list that shares its array releases nothing when it is cleared. The elements go away with
// the last list that holds them.
[noinline]
void testSharedGuards()
{
    ArrayList<Guard> list;
    list.append(new Guard(20));
    list.append(new Guard(21));
    {
        ArrayList<Guard> copy = list;
        printf("  clear the first\n");
        list.clear();
        printf("  remove 0 from the copy\n");
        copy.removeAt(0);
        printf("  end of the scope of the copy\n");
    }
    printf("  end of the scope of the first\n");
}

// The elements move when the list grows, and each node is released once in the end.
[noinline]
void testGrowthOfReferences()
{
    ArrayList<Node> list;
    for (int i = 0; i < 100; i++)
        list.append(new Node(i));
    int result = 0;
    while (list.count > 50)
        result += list.removeLast().value;
    for (int i = 0; i < list.count; i++)
        result += list[i].value;
    printf("  sum: %d\n", result);
}

// An object in a list of lists is released by the last inner list that holds it. A copy of the
// outer list shares the inner lists, and a write to an inner list through one outer list gives
// that inner list an array of its own, which holds the objects once more.
[noinline]
void testNestedGuards()
{
    ArrayList<ArrayList<Guard>> rows;
    for (int i = 0; i < 2; i++)
    {
        ArrayList<Guard> row;
        row.append(new Guard(30 + i * 10));
        row.append(new Guard(31 + i * 10));
        rows.append(row);
    }
    {
        var copy = rows;
        printf("  replace 30 in the copy\n");
        copy[0][0] = new Guard(35);
        printf("  remove row 1 from the first\n");
        rows.removeAt(1);
        printf("  replace 31 in the first\n");
        rows[0][1] = new Guard(36);
        printf("  end of the scope of the copy\n");
    }
    printf("  end of the scope of the first\n");
}

// An element that is a struct releases the object that a field of it holds when the field is
// assigned, when the element is replaced or removed, and when the list goes away. Inserting an
// element and growing the list move the elements and release nothing.
[noinline]
void testStructGuards()
{
    ArrayList<Slot> list;
    for (int i = 0; i < 3; i++)
    {
        Slot slot;
        slot.guard = new Guard(50 + i);
        slot.tag = i;
        list.append(slot);
    }
    printf("  assign the field of element 0\n");
    list[0].guard = new Guard(60);
    printf("  insert at 0\n");
    {
        Slot first;
        first.guard = new Guard(61);
        first.tag = 9;
        list.insert(0, first);
    }
    printf("  grow\n");
    list.reserve(64);
    printf("  replace element 1\n");
    {
        Slot replacement;
        replacement.guard = new Guard(62);
        replacement.tag = 8;
        list[1] = replacement;
    }
    printf("  remove element 2\n");
    list.removeAt(2);
    printf("  left:");
    for (int i = 0; i < list.count; i++)
        printf(" %d %d", list[i].guard.id, list[i].tag);
    printf("\n  end of the scope\n");
}

void endCase()
{
    printf("  live objects: %d\n", int(liveObjectCount()));
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("empty:\n");
    // CHECK-NEXT: empty:
    testEmpty();
    // CHECK-NEXT:   counts: 0 0, capacities: 0 0
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("append:\n");
    // CHECK-NEXT: append:
    testAppend();
    // CHECK-NEXT:   count: 1000, sum: 499500, growths: 9, capacity: 1024
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("subscript:\n");
    // CHECK-NEXT: subscript:
    testSubscript();
    // CHECK-NEXT:   list: [ 1 7 3 6 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("insert and remove:\n");
    // CHECK-NEXT: insert and remove:
    testInsertAndRemove();
    // CHECK-NEXT:   inserted: [ 1 2 3 4 5 ], removed: 2 5 1, left: [ 3 4 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("clear:\n");
    // CHECK-NEXT: clear:
    testClear();
    // CHECK-NEXT:   count: 0, capacity: 8
    // CHECK-NEXT:   count: 0, capacity: 0, copy: [ 6 ], list: [ 7 ], copy: [ 6 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("reserve:\n");
    // CHECK-NEXT: reserve:
    testReserve();
    // CHECK-NEXT:   count: 0, capacity: 100, capacity when full: 100, capacity after one more: 200
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("copy on write:\n");
    // CHECK-NEXT: copy on write:
    testCopyOnWrite();
    // CHECK-NEXT:   a: [ 1 2 3 ], b: [ 5 2 6 ], c: [ 1 2 ], d: [ 9 1 2 3 ], e: [ 2 3 ], f: [ 1 2 3 4 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("capacity of a copy:\n");
    // CHECK-NEXT: capacity of a copy:
    testCapacityOfCopy();
    // CHECK-NEXT:   capacities: 50 3 4 20
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("parameters:\n");
    // CHECK-NEXT: parameters:
    testParameters();
    // CHECK-NEXT:   a: [ 9 2 8 ], b: [ 1 2 3 ], sum that the function saw: 3
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("writes in place:\n");
    // CHECK-NEXT: writes in place:
    testWritesInPlace();
    // CHECK-NEXT:   copies: 0, list: [ 4 20 84 340 1364 5460 21844 87380 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("nodes:\n");
    // CHECK-NEXT: nodes:
    testNodes();
    // CHECK-NEXT:   a: [ 1 7 4 5 ], b: [ 9 7 3 4 ], kept: 2
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("struct elements:\n");
    // CHECK-NEXT: struct elements:
    testStructElements();
    // CHECK-NEXT:   removed: 2 30, left: 1 20 5 10
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("strings:\n");
    // CHECK-NEXT: strings:
    testStrings();
    // CHECK-NEXT:   lengths: 5 133 139
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("nested:\n");
    // CHECK-NEXT: nested:
    testNested();
    // CHECK-NEXT:   rows: [ 0 ] [ 1 2 ] [ 2 3 4 ], copy: [ 0 8 ] [ 2 9 4 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("elements in place:\n");
    // CHECK-NEXT: elements in place:
    testElementsInPlace();
    // CHECK-NEXT:   rows: [ 0 7 ] [ 1 7 ] [ 5 ] [ 18 ], capacities: 8 8 8 8
    // CHECK-NEXT:   list: [ 11 3 ], copy: [ 1 2 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("field:\n");
    // CHECK-NEXT: field:
    testField();
    // CHECK-NEXT:   field: [ 4 2 ], snapshot: [ 1 2 3 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("interface:\n");
    // CHECK-NEXT: interface:
    testInterface();
    // CHECK-NEXT:   doubled: [ 2 4 6 8 ], original: [ 1 2 3 4 ]
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("guards:\n");
    // CHECK-NEXT: guards:
    testGuards();
    // CHECK-NEXT:   create 0
    // CHECK-NEXT:   create 1
    // CHECK-NEXT:   create 2
    // CHECK-NEXT:   create 3
    // CHECK-NEXT:   create 4
    // CHECK-NEXT:   create 5
    // CHECK-NEXT:   replace 1
    // CHECK-NEXT:   create 11
    // CHECK-NEXT:   destroy 1
    // CHECK-NEXT:   remove the last
    // CHECK-NEXT:   destroy 5
    // CHECK-NEXT:   remove 0
    // CHECK-NEXT:   destroy 0
    // CHECK-NEXT:   keep the last
    // CHECK-NEXT:   clear
    // CHECK-NEXT:   destroy 11
    // CHECK-NEXT:   destroy 2
    // CHECK-NEXT:   destroy 3
    // CHECK-NEXT:   end of the scope of 4
    // CHECK-NEXT:   destroy 4
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("shared guards:\n");
    // CHECK-NEXT: shared guards:
    testSharedGuards();
    // CHECK-NEXT:   create 20
    // CHECK-NEXT:   create 21
    // CHECK-NEXT:   clear the first
    // CHECK-NEXT:   remove 0 from the copy
    // CHECK-NEXT:   destroy 20
    // CHECK-NEXT:   end of the scope of the copy
    // CHECK-NEXT:   destroy 21
    // CHECK-NEXT:   end of the scope of the first
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("growth of references:\n");
    // CHECK-NEXT: growth of references:
    testGrowthOfReferences();
    // CHECK-NEXT:   sum: 4950
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("nested guards:\n");
    // CHECK-NEXT: nested guards:
    testNestedGuards();
    // CHECK-NEXT:   create 30
    // CHECK-NEXT:   create 31
    // CHECK-NEXT:   create 40
    // CHECK-NEXT:   create 41
    // CHECK-NEXT:   replace 30 in the copy
    // CHECK-NEXT:   create 35
    // CHECK-NEXT:   remove row 1 from the first
    // CHECK-NEXT:   replace 31 in the first
    // CHECK-NEXT:   create 36
    // CHECK-NEXT:   end of the scope of the copy
    // CHECK-NEXT:   destroy 35
    // CHECK-NEXT:   destroy 31
    // CHECK-NEXT:   destroy 40
    // CHECK-NEXT:   destroy 41
    // CHECK-NEXT:   end of the scope of the first
    // CHECK-NEXT:   destroy 30
    // CHECK-NEXT:   destroy 36
    endCase();
    // CHECK-NEXT:   live objects: 0
    printf("struct guards:\n");
    // CHECK-NEXT: struct guards:
    testStructGuards();
    // CHECK-NEXT:   create 50
    // CHECK-NEXT:   create 51
    // CHECK-NEXT:   create 52
    // CHECK-NEXT:   assign the field of element 0
    // CHECK-NEXT:   create 60
    // CHECK-NEXT:   destroy 50
    // CHECK-NEXT:   insert at 0
    // CHECK-NEXT:   create 61
    // CHECK-NEXT:   grow
    // CHECK-NEXT:   replace element 1
    // CHECK-NEXT:   create 62
    // CHECK-NEXT:   destroy 60
    // CHECK-NEXT:   remove element 2
    // CHECK-NEXT:   destroy 51
    // CHECK-NEXT:   left: 61 9 62 8 52 2
    // CHECK-NEXT:   end of the scope
    // CHECK-NEXT:   destroy 61
    // CHECK-NEXT:   destroy 62
    // CHECK-NEXT:   destroy 52
    endCase();
    // CHECK-NEXT:   live objects: 0
    return 0;
    // CHECK-NEXT: }
}
