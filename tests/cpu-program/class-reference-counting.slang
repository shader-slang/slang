//TEST:EXECUTABLE:

// Checks the reference counting that the compiler inserts for class instances. Each case returns
// a value computed from the objects it builds, and `main` prints the number of instances that are
// still alive after every case, which must be zero.

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

// Reads the 64-bit integer at the start of the object that `object` refers to, which is where
// every class instance keeps its reference count.
int64_t referenceCountAtObjectStart<T>(T object)
{
    __intrinsic_asm "(*(int64_t*)(void*)($0))";
}

// Reads the pointer that follows the reference count, which is reserved for run-time type
// information and is null for now.
bool isTypeInfoPointerNull<T>(T object)
{
    __intrinsic_asm "(((void**)(void*)($0))[1] == nullptr)";
}

class Node
{
    int value;
    Optional<Node> next;

    __init(int v)
    {
        value = v;
        next = none;
    }
}

[COM("6F1D2A0B-3C4E-4D5F-8A9B-0C1D2E3F4A5B")]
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

struct Holder
{
    Node node;
    int count;
}

// A value built in a loop is passed to the next iteration through a block parameter.
[noinline]
Node makeChain(int length)
{
    Node head = new Node(0);
    for (int i = 1; i < length; i++)
    {
        Node node = new Node(i);
        node.next = head;
        head = node;
    }
    return head;
}

[noinline]
int sumChain(Node head)
{
    int sum = 0;
    Optional<Node> current = head;
    while (current.hasValue)
    {
        sum += current.value.value;
        current = current.value.next;
    }
    return sum;
}

// A parameter is borrowed, so returning it needs a retain.
[noinline]
Node identity(Node node)
{
    return node;
}

// Storing a parameter into a field keeps an extra reference.
[noinline]
void link(Node from, Node to)
{
    from.next = to;
}

[noinline]
int testStructCopy()
{
    Holder holder;
    holder.node = makeChain(3);
    holder.count = 1;
    Holder copy = holder;
    // Overwriting the field releases the chain that `copy` still holds.
    holder.node = new Node(10);
    return sumChain(copy.node) + copy.count + holder.node.value;
}

[noinline]
int testBorrowedParameters()
{
    Node a = new Node(1);
    Node b = identity(a);
    link(a, new Node(2));
    return sumChain(b);
}

[noinline]
int testArray()
{
    Node nodes[4];
    for (int i = 0; i < 4; i++)
        nodes[i] = new Node(i + 1);
    Node copy[4] = nodes;
    nodes[0] = nodes[3];
    int sum = 0;
    for (int i = 0; i < 4; i++)
        sum += nodes[i].value * 10 + copy[i].value;
    return sum;
}

[noinline]
int testSelect(bool pickFirst)
{
    Node first = new Node(1);
    Node second = new Node(2);
    Node picked = pickFirst ? first : second;
    return picked.value;
}

[noinline]
int testConditionalAssignment(bool assign)
{
    // `node` has no value on the path that skips the assignment.
    Optional<Node> node;
    if (assign)
        node = new Node(7);
    if (assign)
        return node.value.value;
    return 0;
}

[noinline]
int testLongChain()
{
    // Releasing the head destroys the whole chain without deep recursion.
    Node head = makeChain(100000);
    return sumChain(head) == 704982704 ? 1 : 0;
}

// An object begins with its reference count, followed by a null type information pointer.
[noinline]
void testObjectLayout()
{
    Node shared = new Node(1);
    printf("count at the start of a new object: %d\n", int(referenceCountAtObjectStart(shared)));
    Node owner = new Node(2);
    owner.next = shared;
    printf("count after linking the object: %d\n", int(referenceCountAtObjectStart(shared)));
    printf("type information pointer is null: %d\n", isTypeInfoPointerNull(shared) ? 1 : 0);
    // Reading `owner` here keeps it, and its reference to `shared`, alive up to this point.
    printf("owner: %d\n", owner.value);
}

// Converts in a separate function, so that the caller holds a real COM reference rather than a
// class reference the compiler has seen through.
[noinline]
ICounter asCounterInterface(Counter counter)
{
    return counter;
}

// A class that implements a COM interface still begins with its reference count, which a COM
// reference to the object shares.
[noinline]
void testComObjectLayout()
{
    Counter counter = new Counter(5);
    ICounter comReference = asCounterInterface(counter);
    printf("count with a COM reference: %d\n", int(referenceCountAtObjectStart(counter)));
    printf("type information pointer is null: %d\n", isTypeInfoPointerNull(counter) ? 1 : 0);
    printf("value through the COM reference: %d\n", comReference.getValue());
}

[noinline]
ICounter makeCounter(int value)
{
    return new Counter(value);
}

// The only reference to the object is a COM reference, so releasing it destroys the object.
[noinline]
int testComOnlyReference()
{
    ICounter counter = makeCounter(7);
    return counter.getValue();
}

export __extern_cpp int main()
{
    testObjectLayout();
    testComObjectLayout();
    printf("COM only reference: %d\n", testComOnlyReference());
    printf("struct copy: %d\n", testStructCopy());
    printf("borrowed parameters: %d\n", testBorrowedParameters());
    printf("array: %d\n", testArray());
    printf("select: %d %d\n", testSelect(true), testSelect(false));
    printf("conditional assignment: %d %d\n",
           testConditionalAssignment(true),
           testConditionalAssignment(false));
    printf("long chain: %d\n", testLongChain());
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
