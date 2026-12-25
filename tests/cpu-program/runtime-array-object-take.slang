//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):-experimental-feature
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease -experimental-feature
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain -experimental-feature

// Checks `RuntimeArrayObject<T>.take`, which moves an element out of an array: the result holds
// what the element held, the element holds nothing afterwards, and no reference count changes.
// A container removes an element this way and moves its elements to a larger array this way.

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

// Prints when it is created and destroyed, so that the output shows when it is released.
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

// Moving an element to another array changes no count: the element gives its reference to the
// result, and the store gives it to the new element, whose old value is all that is released.
//
// IR-LABEL: nameHint("moveElement")
// IR-NOT: retain(
// IR: [[MOVED:%[0-9a-zA-Z_]+]]{{.*}}= takeRuntimeArrayObjectElement(
// IR-NOT: retain(
// IR-NOT: release([[MOVED]])
// IR: return_val(
//
// CPP-LABEL: moveElement_0(
// CPP: slang_takeRuntimeArrayObjectElement(
[noinline]
void moveElement(RuntimeArrayObject<Node> from, RuntimeArrayObject<Node> to, int index)
{
    to[index] = from.take(index);
}

// The result of a `take` that nothing uses is released, which is how a container drops an
// element.
//
// IR-LABEL: nameHint("dropElement")
// IR: [[DROPPED:%[0-9a-zA-Z_]+]]{{.*}}= takeRuntimeArrayObjectElement(
// IR-NEXT: release([[DROPPED]])
[noinline]
void dropElement(RuntimeArrayObject<Node> array, int index)
{
    array.take(index);
}

// Taking an element lowers no count, so the folding pass removes the retain of an array that is
// read from a variable together with its release.
//
// IR-LABEL: nameHint("takeFromVariable")
// IR-NOT: retain(
// IR-NOT: release(
// IR: return_val(
[noinline]
Node takeFromVariable(inout RuntimeArrayObject<Node> array, int index)
{
    return array.take(index);
}

[noinline]
int testInts()
{
    let array = new RuntimeArrayObject<int>(3);
    for (int i = 0; i < 3; i++)
        array[i] = i + 5;
    let taken = array.take(1);
    return taken + array[0] * 10 + array[1] * 100 + array[2] * 1000;
}

// The taken node stays alive through the result, and the array releases only the nodes that
// its elements still hold.
[noinline]
int testNodes()
{
    let array = new RuntimeArrayObject<Node>(3);
    for (int i = 0; i < 3; i++)
        array[i] = new Node(i + 1);
    var source = array;
    let taken = takeFromVariable(source, 2);
    let other = new RuntimeArrayObject<Node>(3);
    moveElement(array, other, 0);
    dropElement(array, 1);
    array[2] = new Node(7);
    return taken.value + other[0].value * 10 + array[2].value * 100;
}

[noinline]
int testStructElements()
{
    let array = new RuntimeArrayObject<Entry>(2);
    array[0].node = new Node(4);
    array[0].weight = 3;
    let taken = array.take(0);
    return taken.node.value * taken.weight + array[0].weight * 100;
}

// An element type that holds a counted reference next to an array with more elements than the
// compiler lists one by one in a value.
struct Table
{
    int values[5000];
    Node node;
}

// An element that holds a long array is left zero like any other element. The compiler does not
// list the elements of such an array one by one, so this case checks the other way it has to
// make the value that it stores into the element.
[noinline]
int testLongArrayElements()
{
    let array = new RuntimeArrayObject<Table>(2);
    array[1].values[4999] = 7;
    array[1].node = new Node(5);
    let taken = array.take(1);
    return taken.values[4999] * 100 + taken.node.value * 10 + array[1].values[4999];
}

// An element is released when its taken value goes away, and not when the array does.
[noinline]
void testGuards()
{
    let array = new RuntimeArrayObject<Guard>(3);
    for (int i = 0; i < 3; i++)
        array[i] = new Guard(i);
    printf("  drop 1\n");
    array.take(1);
    {
        printf("  take 0\n");
        let taken = array.take(0);
        printf("  end of the scope of %d\n", taken.id);
    }
    printf("  end of the scope of the array\n");
}

void computeMain()
{
    var nodes = new RuntimeArrayObject<Node>(2);
    nodes[0] = new Node(1);
    nodes[1] = new Node(2);
    moveElement(nodes, nodes, 0);
    dropElement(nodes, 1);
    let taken = takeFromVariable(nodes, 0);
}

export __extern_cpp int main()
{
    // CHECK: result code = 0
    // CHECK-NEXT: standard error = {
    // CHECK-NEXT: }
    // CHECK-NEXT: standard output = {
    printf("ints: %d, live objects: %d\n", testInts(), int(liveObjectCount()));
    // CHECK-NEXT: ints: 7056, live objects: 0
    printf("nodes: %d, live objects: %d\n", testNodes(), int(liveObjectCount()));
    // CHECK-NEXT: nodes: 713, live objects: 0
    printf(
        "struct elements: %d, live objects: %d\n",
        testStructElements(),
        int(liveObjectCount()));
    // CHECK-NEXT: struct elements: 12, live objects: 0
    printf(
        "long array elements: %d, live objects: %d\n",
        testLongArrayElements(),
        int(liveObjectCount()));
    // CHECK-NEXT: long array elements: 750, live objects: 0
    printf("guards:\n");
    // CHECK-NEXT: guards:
    testGuards();
    // CHECK-NEXT:   create 0
    // CHECK-NEXT:   create 1
    // CHECK-NEXT:   create 2
    // CHECK-NEXT:   drop 1
    // CHECK-NEXT:   destroy 1
    // CHECK-NEXT:   take 0
    // CHECK-NEXT:   end of the scope of 0
    // CHECK-NEXT:   destroy 0
    // CHECK-NEXT:   end of the scope of the array
    // CHECK-NEXT:   destroy 2
    printf("live objects: %d\n", int(liveObjectCount()));
    // CHECK-NEXT: live objects: 0
    return 0;
    // CHECK-NEXT: }
}
