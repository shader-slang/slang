//TEST:EXECUTABLE:

// Checks the reference counting that the compiler inserts for class instances. Each case returns
// a value computed from the objects it builds, and `main` prints the number of instances that are
// still alive after every case, which must be zero.

// The helpers below read an object and call a COM interface in ways that Slang code cannot
// express, so each has a C++ expression for the C++ back end and LLVM IR, or Slang code that
// calls helpers made of LLVM IR, for the LLVM back end.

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

// Reads the 64-bit integer at the start of the object that `object` refers to, which is where
// every class instance keeps its reference count.
int64_t referenceCountAtObjectStart<T>(T object)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "(*(int64_t*)(void*)($0))";
    case llvm:
        __intrinsic_asm "%result = load i64, $0";
    }
}

// Reads the pointer that follows the reference count, which is reserved for run-time type
// information and is null for now.
bool isTypeInfoPointerNull<T>(T object)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "(((void**)(void*)($0))[1] == nullptr)";
    case llvm:
        __intrinsic_asm R"(
            %slot = getelementptr ptr, $0, i64 1
            %typeInfo = load ptr, ptr %slot
            %result = icmp eq ptr %typeInfo, null)";
    }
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

// A class with a class-typed field, which a caller passes as an `out` or `inout` argument.
class Box
{
    Node item;

    __init(Node n)
    {
        item = n;
    }
}

// A struct whose elements are reached through a subscript and a property. An `out` or `inout`
// argument of either form goes through a temporary that is written back after the call.
struct Pair
{
    Node first;
    Node second;

    __subscript(int index)->Node
    {
        get { return index == 0 ? first : second; }
        set
        {
            if (index == 0)
                first = newValue;
            else
                second = newValue;
        }
    }

    property Node firstProperty
    {
        get { return first; }
        set { first = newValue; }
    }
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
    Holder holder = Holder(makeChain(3), 1);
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
    Node nodes[4] = { new Node(1), new Node(2), new Node(3), new Node(4) };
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

// A class whose constructor assigns none of its fields.
class Slot
{
    Optional<Node> first;
    int tag;
    Optional<Node> second;

    __init() {}
}

static const int kSlotCount = 256;

// Allocates a batch of objects, sets every field of each, and frees them all, which leaves the
// allocator with freed memory that holds non-zero field values. The array holds optional
// references, which start out as `none`, because an array of class references has no value
// until every element is given one.
[noinline]
int fillAndDropSlots()
{
    Optional<Slot> slots[kSlotCount] = {};
    for (int i = 0; i < kSlotCount; i++)
    {
        Slot slot = new Slot();
        slot.first = new Node(i);
        slot.tag = i + 1;
        slot.second = new Node(i);
        slots[i] = slot;
    }
    return slots[kSlotCount - 1].value.tag;
}

// The fields of a new object are zero, so they hold no references. The objects are allocated
// right after a batch of the same class was freed with its fields set, so an allocator that
// reuses that memory without clearing it would hand the old field values to the new objects.
[noinline]
int testNewObjectFields()
{
    fillAndDropSlots();
    Optional<Slot> slots[kSlotCount] = {};
    int nonZeroFields = 0;
    for (int i = 0; i < kSlotCount; i++)
    {
        Slot slot = new Slot();
        if (slot.first.hasValue)
            nonZeroFields++;
        if (slot.tag != 0)
            nonZeroFields++;
        if (slot.second.hasValue)
            nonZeroFields++;
        slots[i] = slot;
    }
    return nonZeroFields;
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

// The identifier of a COM interface, with the layout of `SlangUUID`. The C++ back end takes the
// identifier from the C++ class of the interface, and the LLVM back end has no such class, so
// the helpers for it pass the result of one of the functions below.
struct Guid
{
    uint32_t data1;
    uint16_t data2;
    uint16_t data3;
    uint8_t data4[8];
}

Guid getCounterGuid()
{
    return Guid(0x6F1D2A0B, 0x3C4E, 0x4D5F, { 0x8A, 0x9B, 0x0C, 0x1D, 0x2E, 0x3F, 0x4A, 0x5B });
}

Guid getScaleGuid()
{
    return Guid(0x0B7E5D7A, 0x2F1C, 0x4E7B, { 0x9C, 0x55, 0x3D, 0x8A, 0x61, 0xF0, 0xC2, 0xE4 });
}

Guid getUnknownGuid()
{
    return Guid(0x00000000, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 });
}

// Returns the pointer that a COM reference holds. The LLVM back end uses it.
Ptr<void> pointerOfCounter(ICounter reference)
{
    __intrinsic_asm "%result = getelementptr i8, $0, i64 0";
}

Ptr<void> pointerOfScale(IScale reference)
{
    __intrinsic_asm "%result = getelementptr i8, $0, i64 0";
}

// Calls `queryInterface`, the first function of the virtual table of the COM object at `object`,
// for the interface `guid`. Returns the pointer that the query stores, which holds a reference
// to the object, or null if the query returns a failure code, which is a negative value. The
// LLVM back end uses it.
Ptr<void> comQuery(Ptr<void> object, Guid guid)
{
    __intrinsic_asm R"(
        %queried = alloca ptr
        store ptr null, ptr %queried
        %table = load ptr, $0
        %query = load ptr, ptr %table
        %status = call i32 %query($0, $1, ptr %queried)
        %pointer = load ptr, ptr %queried
        %failed = icmp slt i32 %status, 0
        %result = select i1 %failed, ptr null, ptr %pointer)";
}

// Calls `release`, the third function of the virtual table of the COM object at `object`. The
// LLVM back end uses it.
void comRelease(Ptr<void> object)
{
    __intrinsic_asm R"(
        %table = load ptr, $0
        %slot = getelementptr ptr, ptr %table, i64 2
        %release = load ptr, ptr %slot
        %count = call i32 %release($0))";
}

// Returns the pointer that a COM query on the object at `object` for the interface `guid`
// yields, or null if the query fails, and releases the reference that the query adds.
Ptr<void> queryAndRelease(Ptr<void> object, Guid guid)
{
    let queried = comQuery(object, guid);
    if (queried != nullptr)
        comRelease(queried);
    return queried;
}

// Returns whether a COM query on `source` for the interface of `target` yields the pointer that
// `target` holds. The query adds a reference to the object, which is released before returning.
bool queryYieldsSamePointer(ICounter source, IScale target)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "([](auto* source, auto* target) { using Target = std::remove_pointer_t<decltype(target)>; void* result = nullptr; if (SLANG_FAILED(source->queryInterface(Target::getTypeGuid(), &result))) return false; static_cast<Target*>(result)->release(); return result == static_cast<void*>(target); })($0, $1)";
    case llvm:
        return queryAndRelease(pointerOfCounter(source), getScaleGuid()) == pointerOfScale(target);
    }
}

bool queryYieldsSamePointer(IScale source, ICounter target)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "([](auto* source, auto* target) { using Target = std::remove_pointer_t<decltype(target)>; void* result = nullptr; if (SLANG_FAILED(source->queryInterface(Target::getTypeGuid(), &result))) return false; static_cast<Target*>(result)->release(); return result == static_cast<void*>(target); })($0, $1)";
    case llvm:
        return queryAndRelease(pointerOfScale(source), getCounterGuid()) == pointerOfCounter(target);
    }
}

// Returns whether COM queries for `ISlangUnknown` on `first` and on `second` yield the same
// pointer. The queries add references to the object, which are released before returning.
bool queryUnknownIsSame(ICounter first, IScale second)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "([](auto const& first, auto const& second) { ISlangUnknown* a = nullptr; ISlangUnknown* b = nullptr; if (SLANG_FAILED(first->queryInterface(ISlangUnknown::getTypeGuid(), (void**)&a)) || SLANG_FAILED(second->queryInterface(ISlangUnknown::getTypeGuid(), (void**)&b))) return false; a->release(); b->release(); return a == b; })($0, $1)";
    case llvm:
        let a = queryAndRelease(pointerOfCounter(first), getUnknownGuid());
        let b = queryAndRelease(pointerOfScale(second), getUnknownGuid());
        return a != nullptr && a == b;
    }
}

// Queries `source` for `ISlangUnknown`, and returns the reference count of `object` while the
// result of the query is held. The result is released before returning.
int64_t countWhileUnknownQueryHeld(IScale source, ScaledCounter object)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "([](auto const& source, void* object) { ISlangUnknown* unknown = nullptr; if (SLANG_FAILED(source->queryInterface(ISlangUnknown::getTypeGuid(), (void**)&unknown))) return int64_t(-1); int64_t count = *(int64_t*)object; unknown->release(); return count; })($0, $1)";
    // The case names the host target of LLVM, because its code passes on a class reference.
    case cpu_host_llvm:
        let unknown = comQuery(pointerOfScale(source), getUnknownGuid());
        if (unknown == nullptr)
            return -1;
        let count = referenceCountAtObjectStart(object);
        comRelease(unknown);
        return count;
    }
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
    return Holder(makeChain(length), length);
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

[noinline]
void replaceValue<T>(inout T value, T replacement)
{
    value = replacement;
}

// A variable of a type parameter needs no initializer, because `T` may hold no reference. The
// first assignment to `value` therefore writes a variable that holds nothing yet, the call
// replaces what that assignment stored, and the last assignment releases what the call stored.
[noinline]
T assignVariable<T>(T first, T second, T third)
{
    T value;
    value = first;
    replaceValue(value, second);
    value = third;
    return value;
}

// The assignment to `holder` at the end releases the node that `replaceNode` stored.
[noinline]
int testVariableAssignment()
{
    Holder holder = assignVariable(makeHolder(3), makeHolder(4), makeHolder(2));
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

// A struct with an array that is too long for its default value to list every element, so the
// compiler fills the array with a loop. It holds class references only for some type
// arguments, so a variable of this type needs no initializer.
struct Table<T>
{
    T slots[40];
    int count;
}

// Every slot of `table` starts out as a null reference. An array that holds a class reference
// is assigned as a whole, so the store to `slots` releases the forty nulls, the store to the
// first slot releases the node it overwrites, and the table releases all forty slots when it
// dies.
[noinline]
int fillTable<T>(T slots[40], T last)
{
    Table<T> table;
    table.slots = slots;
    table.slots[0] = last;
    table.count = 2;
    return table.count;
}

// The table is gone when `fillTable` returns and `nodes` is not used after the call, so each
// node is back to the one reference that its variable holds.
[noinline]
int testLongArrayInGenericStruct()
{
    Node first = new Node(1);
    Node last = new Node(2);
    Node nodes[40] = {
        first, first, first, first, first, first, first, first, first, first,
        first, first, first, first, first, first, first, first, first, first,
        first, first, first, first, first, first, first, first, first, first,
        first, first, first, first, first, first, first, first, first, first
    };
    int numbers[40];
    for (int i = 0; i < 40; i++)
        numbers[i] = i;
    int count = fillTable(nodes, last) + fillTable(numbers, 4);
    return count * 100 + int(referenceCountAtObjectStart(first)) * 10 +
           int(referenceCountAtObjectStart(last));
}

// The parameter tests below print the number of objects that are alive, counted from the start
// of the test, inside the callee before and after it stores to its parameter, and in the caller
// after the call.
//
// An `inout` or `__ref` parameter refers to memory of the caller that holds an owned reference,
// so the store in the callee releases the object that the memory held before. Such a test
// prints the same count before and after the store, which shows that the old object was
// released when the callee replaced it, not before the call and not never.
//
// The memory of an `out` parameter has no value for the callee, so the caller releases the
// object that the argument holds before the call, and the callee stores its result without
// releasing anything. Such a test prints a count before the store that does not include the
// old object, and a count after the store that is higher by one.
static int64_t gLiveObjectBaseline;

int liveObjectsInTest()
{
    return int(liveObjectCount() - gLiveObjectBaseline);
}

[noinline]
void produceNode(out Node node, int value)
{
    printf("  before the store: %d live\n", liveObjectsInTest());
    node = new Node(value);
    printf("  after the store: %d live\n", liveObjectsInTest());
}

[noinline]
void addToNode(inout Node node, int value)
{
    printf("  before the store: %d live\n", liveObjectsInTest());
    node = new Node(node.value + value);
    printf("  after the store: %d live\n", liveObjectsInTest());
}

[noinline]
int readInoutNode(inout Node node)
{
    return node.value;
}

[noinline]
void addThroughReference(__ref Node node, int value)
{
    printf("  before the store: %d live\n", liveObjectsInTest());
    node = new Node(node.value + value);
    printf("  after the store: %d live\n", liveObjectsInTest());
}

[noinline]
void produceNodes(out Node nodes[2], int value)
{
    nodes = { new Node(value), new Node(value + 1) };
}

[noinline]
void addToNodes(inout Node nodes[2], int value)
{
    nodes[1] = new Node(nodes[0].value + value);
}

// The variable holds an object before the call, and the caller releases it before the callee
// runs.
[noinline]
int testOutParameter()
{
    gLiveObjectBaseline = liveObjectCount();
    Node node = new Node(1);
    printf("out parameter\n");
    produceNode(node, 2);
    printf("  after the call: %d live\n", liveObjectsInTest());
    return node.value;
}

// An `inout` parameter that is replaced releases the old object; one that is only read leaves
// the count of the object as it was.
[noinline]
int testInoutParameter()
{
    gLiveObjectBaseline = liveObjectCount();
    Node node = new Node(1);
    printf("inout parameter\n");
    addToNode(node, 10);
    printf("  after the call: %d live\n", liveObjectsInTest());
    int read = readInoutNode(node);
    printf("  count after a call that only reads: %d\n", int(referenceCountAtObjectStart(node)));
    return node.value * 100 + read;
}

[noinline]
int testReferenceParameter()
{
    gLiveObjectBaseline = liveObjectCount();
    Node node = new Node(1);
    printf("__ref parameter\n");
    addThroughReference(node, 3);
    printf("  after the call: %d live\n", liveObjectsInTest());
    return node.value;
}

// A whole array and an array element as `out` and `inout` arguments.
[noinline]
int testArrayArguments()
{
    gLiveObjectBaseline = liveObjectCount();
    Node nodes[2] = { new Node(1), new Node(2) };
    produceNodes(nodes, 5);
    printf("array arguments\n");
    printf("  after the out array: %d live\n", liveObjectsInTest());
    addToNodes(nodes, 10);
    printf("  after the inout array: %d live\n", liveObjectsInTest());
    printf("out element\n");
    produceNode(nodes[0], 7);
    printf("inout element\n");
    addToNode(nodes[1], 20);
    printf("  after the element arguments: %d live\n", liveObjectsInTest());
    return nodes[0].value * 100 + nodes[1].value;
}

// A field of a local struct and a field of a class instance as `out` and `inout` arguments. The
// callee writes the field itself: it releases the old object at its store to an `inout`
// parameter, and the caller has released the old object of an `out` argument before the call.
[noinline]
int testFieldArguments()
{
    gLiveObjectBaseline = liveObjectCount();
    Holder holder = Holder(new Node(1), 0);
    printf("inout struct field\n");
    addToNode(holder.node, 4);
    printf("out struct field\n");
    produceNode(holder.node, 9);
    Box box = new Box(new Node(2));
    printf("inout class field\n");
    addToNode(box.item, 4);
    printf("out class field\n");
    produceNode(box.item, 8);
    printf("  after the field arguments: %d live\n", liveObjectsInTest());
    return holder.node.value * 10 + box.item.value;
}

// A subscript and a property as `inout` and `out` arguments. The callee writes a temporary, so
// the object that the subscript or the property holds stays alive until the setter writes the
// temporary back after the call and releases it.
[noinline]
int testWriteBackArguments()
{
    gLiveObjectBaseline = liveObjectCount();
    Pair pair = Pair(new Node(1), new Node(2));
    printf("inout subscript\n");
    addToNode(pair[1], 10);
    printf("  after the call: %d live\n", liveObjectsInTest());
    printf("out property\n");
    produceNode(pair.firstProperty, 30);
    printf("  after the call: %d live\n", liveObjectsInTest());
    return pair.first.value * 100 + pair.second.value;
}

// The callee writes its `out` parameter on two paths, so no single store gives the parameter
// its first value.
[noinline]
void produceEither(out Node node, bool first)
{
    if (first)
        node = new Node(1);
    else
        node = new Node(2);
}

// The callee stores to its `out` parameter twice, and the second store releases the object of
// the first one.
[noinline]
void produceTwice(out Node node, int value)
{
    node = new Node(value);
    printf("  after the first store: %d live\n", liveObjectsInTest());
    node = new Node(node.value + 1);
    printf("  after the second store: %d live\n", liveObjectsInTest());
}

// The callee passes its `out` parameter on to another function.
[noinline]
void produceThroughCall(out Node node, int value)
{
    produceNode(node, value);
}

// What a callee does with its `out` parameter does not change what the caller sees: one object
// is alive after every call.
[noinline]
int testOutParameterInCallee()
{
    gLiveObjectBaseline = liveObjectCount();
    Node node = new Node(4);
    int result = node.value;
    produceEither(node, true);
    result = result * 10 + node.value;
    produceEither(node, false);
    result = result * 10 + node.value;
    printf("out parameter written on two paths: %d live\n", liveObjectsInTest());
    printf("out parameter written twice\n");
    produceTwice(node, 6);
    result = result * 10 + node.value;
    printf("out parameter passed on\n");
    produceThroughCall(node, 8);
    printf("  after the call: %d live\n", liveObjectsInTest());
    return result * 10 + node.value;
}

// Every call in the loop releases the object that the call before it stored.
[noinline]
int testOutParameterInLoop()
{
    gLiveObjectBaseline = liveObjectCount();
    Node node = new Node(0);
    int sum = 0;
    for (int i = 0; i < 4; i++)
    {
        produceEither(node, i % 2 == 0);
        sum = sum * 10 + node.value;
    }
    printf("out parameter in a loop: %d live\n", liveObjectsInTest());
    return sum * 10 + node.value;
}

export __extern_cpp int main()
{
    testObjectLayout();
    printf("fields of new objects that are not zero: %d\n", testNewObjectFields());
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
    printf("long array in generic struct: %d\n", testLongArrayInGenericStruct());
    printf("out parameter: %d\n", testOutParameter());
    printf("inout parameter: %d\n", testInoutParameter());
    printf("__ref parameter: %d\n", testReferenceParameter());
    printf("array arguments: %d\n", testArrayArguments());
    printf("field arguments: %d\n", testFieldArguments());
    printf("write-back arguments: %d\n", testWriteBackArguments());
    printf("out parameter in callee: %d\n", testOutParameterInCallee());
    printf("out parameter in loop: %d\n", testOutParameterInLoop());
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
