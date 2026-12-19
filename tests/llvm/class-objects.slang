//TEST:EXECUTABLE(targets=cpu+llvm):-experimental-feature

// Checks what the object runtime does for class instances, on both back ends that generate host
// code: the destruction of a long chain of objects, the order in which objects are destroyed,
// `__isUniquelyReferenced`, a vector field behind a narrower field, and a global variable that
// holds an object. `main` prints the number of objects that are alive after each case, which is
// the one object of the global variable.
//
// The tests under `tests/cpu-program` cover the language rules for classes. This test is about
// the operations that the LLVM back end takes from `slang-rt`: allocating and freeing an
// object, and destroying one whose last reference is gone.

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

// A node of a singly linked list, which owns the rest of the list.
class Node
{
    int value;
    Optional<Node> next;
    __init(int v) { value = v; }
}

// The destroy function of a node releases the next node, so destroying a list by recursion
// alone would nest one call per node. The object runtime bounds the nesting, and a list of
// this length overflows the stack without that.
[noinline]
void testLongChain()
{
    let count = 200000;
    Node head = new Node(0);
    for (int i = 1; i < count; i++)
    {
        Node node = new Node(i);
        node.next = head;
        head = node;
    }
    // The count is read before the last use of the list, which is when the list is released.
    printf("chain: live %d, head %d\n", int(liveObjectCount()), head.value);
}

// An object that prints its `id` when it is destroyed, and that owns another such object.
class Tracer
{
    int id;
    Optional<Tracer> inner;
    __init(int i) { id = i; }
    __deinit { printf("  deinit %d\n", id); }
}

// An object runs its deinitializer before it releases its fields.
[noinline]
void testDeinitOrder()
{
    Tracer outer = new Tracer(1);
    Tracer middle = new Tracer(2);
    middle.inner = new Tracer(3);
    outer.inner = middle;
    printf("deinit order: live %d\n", int(liveObjectCount()));
}

int digit(bool isUnique)
{
    return isUnique ? 1 : 2;
}

// Each digit of the result is 1 for "the only reference" and 2 for "not the only reference".
[noinline]
int testUniqueReference()
{
    var first = new Node(1);
    int result = digit(__isUniquelyReferenced(first));
    var second = first;
    result = result * 10 + digit(__isUniquelyReferenced(first));
    result = result * 10 + digit(__isUniquelyReferenced(second));
    second = new Node(2);
    result = result * 10 + digit(__isUniquelyReferenced(first));
    Optional<Node> empty = none;
    result = result * 10 + digit(__isUniquelyReferenced(empty));
    // Both references are used after the queries, so that neither is released before them.
    // The fields cancel out: they are 1 and 2.
    return result + first.value - 1 + second.value - 2;
}

// A vector of four `double` follows an `int`, so the object holds padding between its two
// fields. The memory of an object has the C layout on both back ends, in which the vector has
// the alignment of a `double`, and the code that writes the vector and the code that reads it
// have to agree on its offset.
class Wide
{
    int tag;
    double4 values;
    __init(int t)
    {
        tag = t;
        values = double4(1.0, 2.0, 3.0, 4.0) * double(t);
    }
}

[noinline]
double sum(Wide wide)
{
    return wide.values.x + wide.values.y + wide.values.z + wide.values.w;
}

// Prints the number of live objects while three `Wide` objects exist, and the sum of the
// `values` of each, which is wrong when the vector is not where the code that reads it expects.
[noinline]
void testWideField()
{
    Wide first = new Wide(1);
    Wide second = new Wide(2);
    Wide third = new Wide(3);
    printf(
        "wide: live %d, sums %d %d %d\n",
        int(liveObjectCount()),
        int(sum(first)),
        int(sum(second)),
        int(sum(third)));
}

static Node gNode = new Node(7);

export __extern_cpp int main()
{
    // The object of the global variable is alive for the whole program.
    printf("global: %d, live %d\n", gNode.value, int(liveObjectCount()));

    testLongChain();
    printf("after chain: live %d\n", int(liveObjectCount()));

    testDeinitOrder();
    printf("after deinit order: live %d\n", int(liveObjectCount()));

    printf("unique: %d\n", testUniqueReference());
    printf("after unique: live %d\n", int(liveObjectCount()));

    testWideField();
    printf("after wide: live %d\n", int(liveObjectCount()));

    gNode.value += 1;
    printf("global: %d\n", gNode.value);
    return 0;
}
