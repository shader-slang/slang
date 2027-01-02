//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature

// Checks `RuntimeArrayObject<T>`, the array on the heap that library containers use as their
// storage: its elements start out as zero, a write to an element releases the reference that
// the element held, and destroying the array releases the references in every element. Each
// case returns a value that depends on what it read, and `main` prints the number of objects
// that are still alive after each case, which must be zero.
//
// `runtime-array-object-ir.slang` checks the instructions that the compiler generates, and
// `runtime-array-object-unique.slang` checks `__isUniquelyReferenced`.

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

// Prints when it is created and destroyed, so that the output shows when an array releases it.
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

// A struct can hold an array of itself, because the array is a reference.
struct Tree
{
    int value;
    Optional<RuntimeArrayObject<Tree>> children;
}

struct Row
{
    RuntimeArrayObject<int> cells;
    int width;
}

class Owner
{
    RuntimeArrayObject<Node> nodes;
    __init(int count)
    {
        nodes = new RuntimeArrayObject<Node>(count);
        for (int i = 0; i < count; i++)
            nodes[i] = new Node(i);
    }
}

// The elements of a new array are zero, and the count is the one it was allocated with.
[noinline]
int testInts()
{
    let array = new RuntimeArrayObject<int>(5);
    int sum = array.getCount() * 1000;
    for (int i = 0; i < array.getCount(); i++)
        sum += array[i];
    for (int i = 0; i < array.getCount(); i++)
        array[i] = i + 1;
    array[2] += 10;
    for (int i = 0; i < array.getCount(); i++)
        sum += array[i];
    return sum;
}

[noinline]
int testEmpty()
{
    let array = new RuntimeArrayObject<Node>(0);
    return array.getCount();
}

// Storing into an element releases the node that the element held, and the array releases the
// nodes that are left when it is destroyed.
[noinline]
int testNodes()
{
    let array = new RuntimeArrayObject<Node>(4);
    for (int i = 0; i < 3; i++)
        array[i] = new Node(i + 1);
    array[1] = new Node(20);
    let kept = array[2];
    array[2] = new Node(30);
    return array[0].value + array[1].value + array[2].value + kept.value * 100;
}

// An element that is a struct is read and written as a whole or one field at a time.
[noinline]
int testStructElements()
{
    let array = new RuntimeArrayObject<Entry>(3);
    Entry entry;
    entry.node = new Node(7);
    entry.weight = 2;
    array[0] = entry;
    array[1].node = new Node(5);
    array[1].weight = 3;
    array[0].node = new Node(8);
    return array[0].node.value * array[0].weight + array[1].node.value * array[1].weight +
           array[2].weight;
}

// An element can be an array of a fixed size, and the array object releases the nodes that such
// an element holds.
[noinline]
int testFixedArrayElements()
{
    let pairs = new RuntimeArrayObject<int[2]>(3);
    pairs[1][0] = 4;
    pairs[1][1] = 5;
    int[2] pair = pairs[1];
    let nodes = new RuntimeArrayObject<Node[2]>(2);
    nodes[0][1] = new Node(7);
    nodes[1][0] = new Node(8);
    nodes[1][0] = new Node(9);
    return pair[0] + pair[1] * 10 + pairs[2][1] * 100 + nodes[0][1].value * 1000 +
           nodes[1][0].value * 10000;
}

typedef snorm float2 SignedPair;
typedef SignedPair SignedPairs[2];

// A `snorm` or `unorm` modifier on the element type does not change how an element is stored.
[noinline]
int testAttributedElements()
{
    let pairs = new RuntimeArrayObject<SignedPair>(2);
    pairs[1] = float2(0.5, -0.25);
    let blocks = new RuntimeArrayObject<SignedPairs>(1);
    blocks[0][1] = pairs[1];
    return int(pairs[1].x * 8) + int(blocks[0][1].y * -40) + int(pairs[0].x) * 100;
}

// Two references to one array see the same elements.
[noinline]
void fill(RuntimeArrayObject<int> array, int value)
{
    for (int i = 0; i < array.getCount(); i++)
        array[i] = value;
}

[noinline]
RuntimeArrayObject<Node> makeNodes(int count)
{
    let array = new RuntimeArrayObject<Node>(count);
    for (int i = 0; i < count; i++)
        array[i] = new Node(i + 1);
    return array;
}

[noinline]
int testSharing()
{
    let array = new RuntimeArrayObject<int>(3);
    let alias = array;
    fill(alias, 4);
    array[1] = 5;
    return alias[0] + alias[1] + alias[2];
}

[noinline]
RuntimeArrayObject<int> makeInts(int count)
{
    return new RuntimeArrayObject<int>(count);
}

// Two calls with the same arguments give two arrays, because a function that allocates an array
// is not a pure function of its arguments.
[noinline]
int testDistinct()
{
    let first = makeInts(2);
    let second = makeInts(2);
    first[0] = 1;
    second[0] = 2;
    return first[0] * 10 + second[0];
}

// A write through an array that no variable holds keeps the array alive until the write is done.
[noinline]
int testTemporary()
{
    makeNodes(2)[0] = new Node(9);
    return makeNodes(3)[2].value;
}

// An array of arrays releases the inner arrays, and each of those releases its nodes.
[noinline]
int testNested()
{
    let rows = new RuntimeArrayObject<RuntimeArrayObject<Node>>(3);
    for (int i = 0; i < 2; i++)
        rows[i] = makeNodes(i + 2);
    rows[0] = makeNodes(4);
    return rows[0].getCount() * 10 + rows[1][2].value;
}

[noinline]
int testOptional()
{
    Optional<RuntimeArrayObject<Node>> array = none;
    int result = 0;
    if (let a = array)
        result += 100;
    array = makeNodes(2);
    if (let a = array)
        result += a[1].value;
    array = none;
    if (let a = array)
        result += 1000;
    return result;
}

[noinline]
void makeRow(int width, out Row row)
{
    row.cells = new RuntimeArrayObject<int>(width);
    row.width = width;
}

// A variable that holds an array can be declared first and assigned on every path afterwards,
// and so can an `out` parameter. The first assignment finds no array to release.
[noinline]
int testAssignedLater(int count)
{
    RuntimeArrayObject<int> array;
    if (count > 2)
        array = new RuntimeArrayObject<int>(count);
    else
        array = new RuntimeArrayObject<int>(2);
    Row row;
    makeRow(array.getCount() + 1, row);
    row.cells[0] = 7;
    return array.getCount() * 100 + row.width * 10 + row.cells[0];
}

// A field of a class holds the array, and destroying the object releases it.
[noinline]
int testClassField()
{
    let owner = new Owner(3);
    owner.nodes[1] = new Node(40);
    let replaced = owner.nodes;
    owner.nodes = makeNodes(1);
    return replaced[1].value + owner.nodes[0].value;
}

[noinline]
int testStrings()
{
    let array = new RuntimeArrayObject<String>(3);
    array[0] = "one";
    array[2] = "three";
    array[0] = "four";
    return int(array[0].getLength() * 100 + array[1].getLength() * 10 + array[2].getLength());
}

// Destroying a long chain of arrays, each of which holds the next one, must not overflow the
// stack.
[noinline]
int testLongChain(int length)
{
    Tree root;
    root.value = 0;
    root.children = none;
    for (int i = 1; i <= length; i++)
    {
        let children = new RuntimeArrayObject<Tree>(1);
        children[0] = root;
        Tree parent;
        parent.value = i;
        parent.children = children;
        root = parent;
    }
    int depth = 0;
    Tree current = root;
    for (;;)
    {
        if (let children = current.children)
        {
            current = children[0];
            depth++;
        }
        else
        {
            break;
        }
    }
    return depth + root.value;
}

// The array releases its elements in the order of their indices, and a variable that holds an
// array whose release runs a deinitializer keeps it alive until the end of its scope.
[noinline]
void testGuards()
{
    let array = new RuntimeArrayObject<Guard>(3);
    array[2] = new Guard(3);
    array[0] = new Guard(1);
    printf("  replace\n");
    array[2] = new Guard(4);
    printf("  end of scope\n");
}

[noinline]
RuntimeArrayObject<Guard> makeGuards(int firstId)
{
    let array = new RuntimeArrayObject<Guard>(2);
    array[0] = new Guard(firstId);
    array[1] = new Guard(firstId + 1);
    return array;
}

[noinline]
void useId(int id)
{
    printf("  use %d\n", id);
}

// An array that no variable holds, and whose release runs a deinitializer, lives until the end
// of the statement that creates it.
[noinline]
void testTemporaryGuards()
{
    useId(makeGuards(5)[1].id);
    printf("  end of statement\n");
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("ints: %d, live objects: %d\n", testInts(), int(liveObjectCount()));
    // CHECK-NEXT: ints: 5025, live objects: 0
    printf("empty: %d, live objects: %d\n", testEmpty(), int(liveObjectCount()));
    // CHECK-NEXT: empty: 0, live objects: 0
    printf("nodes: %d, live objects: %d\n", testNodes(), int(liveObjectCount()));
    // CHECK-NEXT: nodes: 351, live objects: 0
    printf("struct elements: %d, live objects: %d\n", testStructElements(), int(liveObjectCount()));
    // CHECK-NEXT: struct elements: 31, live objects: 0
    printf(
        "fixed array elements: %d, live objects: %d\n",
        testFixedArrayElements(),
        int(liveObjectCount()));
    // CHECK-NEXT: fixed array elements: 97054, live objects: 0
    printf(
        "attributed elements: %d, live objects: %d\n",
        testAttributedElements(),
        int(liveObjectCount()));
    // CHECK-NEXT: attributed elements: 14, live objects: 0
    printf("sharing: %d, live objects: %d\n", testSharing(), int(liveObjectCount()));
    // CHECK-NEXT: sharing: 13, live objects: 0
    printf("distinct: %d, live objects: %d\n", testDistinct(), int(liveObjectCount()));
    // CHECK-NEXT: distinct: 12, live objects: 0
    printf("temporary: %d, live objects: %d\n", testTemporary(), int(liveObjectCount()));
    // CHECK-NEXT: temporary: 3, live objects: 0
    printf("nested: %d, live objects: %d\n", testNested(), int(liveObjectCount()));
    // CHECK-NEXT: nested: 43, live objects: 0
    printf("optional: %d, live objects: %d\n", testOptional(), int(liveObjectCount()));
    // CHECK-NEXT: optional: 2, live objects: 0
    printf("assigned later: %d, live objects: %d\n", testAssignedLater(3), int(liveObjectCount()));
    // CHECK-NEXT: assigned later: 347, live objects: 0
    printf("class field: %d, live objects: %d\n", testClassField(), int(liveObjectCount()));
    // CHECK-NEXT: class field: 41, live objects: 0
    printf("strings: %d, live objects: %d\n", testStrings(), int(liveObjectCount()));
    // CHECK-NEXT: strings: 405, live objects: 0
    printf("long chain: %d, live objects: %d\n", testLongChain(200000), int(liveObjectCount()));
    // CHECK-NEXT: long chain: 400000, live objects: 0
    printf("guards:\n");
    // CHECK-NEXT: guards:
    testGuards();
    // CHECK-NEXT:   create 3
    // CHECK-NEXT:   create 1
    // CHECK-NEXT:   replace
    // CHECK-NEXT:   create 4
    // CHECK-NEXT:   destroy 3
    // CHECK-NEXT:   end of scope
    // CHECK-NEXT:   destroy 1
    // CHECK-NEXT:   destroy 4
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    printf("temporary guards:\n");
    // CHECK-NEXT: temporary guards:
    testTemporaryGuards();
    // CHECK-NEXT:   create 5
    // CHECK-NEXT:   create 6
    // CHECK-NEXT:   use 6
    // CHECK-NEXT:   destroy 5
    // CHECK-NEXT:   destroy 6
    // CHECK-NEXT:   end of statement
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
