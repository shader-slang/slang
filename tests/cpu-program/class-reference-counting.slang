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

[COM("0B7E5D7A-2F1C-4E7B-9C55-3D8A61F0C2E4")]
interface IScale
{
    int scale(int factor);
}

// A class that implements two COM interfaces. A COM reference to the second interface points
// past the first one inside the object.
class ScaledCounter : ICounter, IScale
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

    int scale(int factor)
    {
        return value * factor;
    }
}

struct Holder
{
    Node node;
    int count;
}

// A class nested in a generic struct is generic itself, so its destroy function is specialized
// together with it.
struct Wrapper<T>
{
    class Cell
    {
        T payload;

        __init(T p)
        {
            payload = p;
        }
    }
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

[noinline]
ICounter asCounterOfScaledCounter(ScaledCounter object)
{
    return object;
}

[noinline]
IScale asScaleOfScaledCounter(ScaledCounter object)
{
    return object;
}

// The references to both COM interfaces of an object share the count in its header.
[noinline]
void testMultipleComInterfaces()
{
    ScaledCounter object = new ScaledCounter(6);
    ICounter counter = asCounterOfScaledCounter(object);
    printf("count with one COM interface: %d\n", int(referenceCountAtObjectStart(object)));
    IScale scale = asScaleOfScaledCounter(object);
    printf("count with two COM interfaces: %d\n", int(referenceCountAtObjectStart(object)));
    printf("type information pointer is null: %d\n", isTypeInfoPointerNull(object) ? 1 : 0);
    printf("value through the first interface: %d\n", counter.getValue());
    printf("value through the second interface: %d\n", scale.scale(7));
}

// Returns whether a COM query on `source` for the interface of `target` yields the pointer that
// `target` holds. The query adds a reference to the object, which is released before returning.
bool queryYieldsSamePointer(ICounter source, IScale target)
{
    __intrinsic_asm "([](auto const& source, auto const& target) { using Target = typename std::decay_t<decltype(target)>::Type; void* result = nullptr; if (SLANG_FAILED(source->queryInterface(Target::getTypeGuid(), &result))) return false; static_cast<Target*>(result)->release(); return result == static_cast<void*>(target.get()); })($0, $1)";
}

bool queryYieldsSamePointer(IScale source, ICounter target)
{
    __intrinsic_asm "([](auto const& source, auto const& target) { using Target = typename std::decay_t<decltype(target)>::Type; void* result = nullptr; if (SLANG_FAILED(source->queryInterface(Target::getTypeGuid(), &result))) return false; static_cast<Target*>(result)->release(); return result == static_cast<void*>(target.get()); })($0, $1)";
}

// Returns whether COM queries for `ISlangUnknown` on `first` and on `second` yield the same
// pointer. The queries add references to the object, which are released before returning.
bool queryUnknownIsSame(ICounter first, IScale second)
{
    __intrinsic_asm "([](auto const& first, auto const& second) { ISlangUnknown* a = nullptr; ISlangUnknown* b = nullptr; if (SLANG_FAILED(first->queryInterface(ISlangUnknown::getTypeGuid(), (void**)&a)) || SLANG_FAILED(second->queryInterface(ISlangUnknown::getTypeGuid(), (void**)&b))) return false; a->release(); b->release(); return a == b; })($0, $1)";
}

// Queries `source` for `ISlangUnknown`, and returns the reference count of `object` while the
// result of the query is held. The result is released before returning.
int64_t countWhileUnknownQueryHeld(IScale source, ScaledCounter object)
{
    __intrinsic_asm "([](auto const& source, void* object) { ISlangUnknown* unknown = nullptr; if (SLANG_FAILED(source->queryInterface(ISlangUnknown::getTypeGuid(), (void**)&unknown))) return int64_t(-1); int64_t count = *(int64_t*)object; unknown->release(); return count; })($0, $1)";
}

// An object that implements several COM interfaces has one identity: a query on any of its
// interfaces finds each of the others, a query for `ISlangUnknown` yields the same pointer from
// every interface, and every reference that a query adds is counted in the object header.
[noinline]
void testComIdentity()
{
    ScaledCounter object = new ScaledCounter(2);
    ICounter counter = asCounterOfScaledCounter(object);
    IScale scale = asScaleOfScaledCounter(object);
    printf("query for IScale through ICounter: %d\n",
           queryYieldsSamePointer(counter, scale) ? 1 : 0);
    printf("query for ICounter through IScale: %d\n",
           queryYieldsSamePointer(scale, counter) ? 1 : 0);
    printf("same ISlangUnknown through both interfaces: %d\n",
           queryUnknownIsSame(counter, scale) ? 1 : 0);
    printf("count while a query result is held: %d\n",
           int(countWhileUnknownQueryHeld(scale, object)));
    printf("count after the query result is released: %d\n",
           int(referenceCountAtObjectStart(object)));
}

[noinline]
IScale makeScale(int value)
{
    return new ScaledCounter(value);
}

// The only reference is to the second COM interface, so releasing it has to find the object
// header from a pointer into the middle of the object.
[noinline]
int testSecondComInterfaceOnly()
{
    IScale scale = makeScale(3);
    return scale.scale(5);
}

// The two loop variables trade places through block parameters on every iteration. Passing them
// to the next iteration moves the references without counting them.
[noinline]
int testSwapInLoop(int count)
{
    Node a = new Node(1);
    Node b = new Node(2);
    for (int i = 0; i < count; i++)
    {
        Node t = a;
        a = b;
        b = t;
    }
    return a.value * 10 + b.value;
}

[noinline]
Holder makeHolder(int length)
{
    Holder holder;
    holder.node = makeChain(length);
    holder.count = length;
    return holder;
}

// The call only borrows the field it reads from the returned struct, which keeps its reference
// until the call is done.
[noinline]
int testBorrowedField()
{
    Holder holder = makeHolder(4);
    return sumChain(holder.node) + holder.count;
}

[noinline]
void replaceNode(inout Holder holder, int value)
{
    holder.node = new Node(value);
}

// The first assignment to `holder` overwrites the null that the variable starts out with, and
// the second one releases the node that `replaceNode` stored.
[noinline]
int testVariableAssignment()
{
    Holder holder;
    holder = makeHolder(3);
    replaceNode(holder, 20);
    int first = holder.node.value;
    holder = makeHolder(2);
    return first + sumChain(holder.node);
}

// Replaces the node that `holder` holds and then reads `node`, which stays alive only through
// the reference that the caller keeps for the duration of the call.
[noinline]
int replaceAndReadNode(Node node, inout Holder holder)
{
    holder.node = new Node(node.value + 1);
    return node.value;
}

// `link` cannot reach `holder`, so the node it is passed needs no reference besides the one in
// `holder`. `replaceAndReadNode` receives `holder` and replaces the node it is reading.
[noinline]
int testHeldAcrossCall()
{
    Holder holder = makeHolder(2);
    replaceNode(holder, 30);
    link(holder.node, new Node(5));
    int linked = sumChain(holder.node);
    int replaced = replaceAndReadNode(holder.node, holder);
    return linked * 100 + replaced + holder.node.value;
}

// The chain dies after the read on one path and unused on the other.
[noinline]
int testReleaseAtJoin(bool read)
{
    Node chain = makeChain(4);
    int result = 0;
    if (read)
        result = sumChain(chain) + 1;
    return result;
}

[noinline]
int testClassInGenericStruct()
{
    Wrapper<Node>.Cell cell = new Wrapper<Node>.Cell(new Node(11));
    Wrapper<int>.Cell plain = new Wrapper<int>.Cell(3);
    return cell.payload.value * 10 + plain.payload;
}

export __extern_cpp int main()
{
    testObjectLayout();
    testComObjectLayout();
    printf("COM only reference: %d\n", testComOnlyReference());
    testMultipleComInterfaces();
    printf("second COM interface only: %d\n", testSecondComInterfaceOnly());
    testComIdentity();
    printf("struct copy: %d\n", testStructCopy());
    printf("borrowed parameters: %d\n", testBorrowedParameters());
    printf("array: %d\n", testArray());
    printf("select: %d %d\n", testSelect(true), testSelect(false));
    printf("conditional assignment: %d %d\n",
           testConditionalAssignment(true),
           testConditionalAssignment(false));
    printf("long chain: %d\n", testLongChain());
    printf("swap in loop: %d %d\n", testSwapInLoop(3), testSwapInLoop(4));
    printf("borrowed field: %d\n", testBorrowedField());
    printf("variable assignment: %d\n", testVariableAssignment());
    printf("held across call: %d\n", testHeldAcrossCall());
    printf("release at join: %d %d\n", testReleaseAtJoin(true), testReleaseAtJoin(false));
    printf("class in generic struct: %d\n", testClassInGenericStruct());
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
