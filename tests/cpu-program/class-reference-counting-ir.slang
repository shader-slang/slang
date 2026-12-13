//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=IR_VARIABLE):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=IR_FIELD):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=IR_ARRAY):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=IR_FOLD):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=EXPAND):-target host-cpp -stage compute -entry computeMain -dump-ir-after expandAggregateOps
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain

// Checks the shape of the reference counting that the compiler produces, namely where the
// destroy function of a class comes from, which retains and releases the ownership pass and
// the folding pass leave out, how the ones on aggregates are expanded, and that a reference
// without a defined value is an explicit null in the IR and in the generated C++.
// `class-reference-counting.slang` checks that the counts balance when the code runs.
//
// A variable may be declared without an initializer, and the function only has to assign it
// before it reads it. The cases about such a variable are generic functions, and where the
// specialization of a generic function lands among the other functions of the dump is
// incidental, so each of those cases is checked with a prefix of its own (`IR_VARIABLE`,
// `IR_FIELD`, `IR_ARRAY`, `IR_FOLD`).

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

// Semantic checking adds the destroy function to the class as the member `$destroy`, so it has
// the linkage name of a member function and is part of the module that defines the class. Its
// body only frees the object.
//
// LOWER: [export("_S{{.*}}4Node{{.*}}destroyp0pV")]
// LOWER-NEXT: [nameHint("Node.$destroy")]
// LOWER: func %Node{{.*}}destroy
// LOWER: freeObject(
// LOWER-NEXT: return_val(

// The ownership pass releases the fields of the object before it is freed.
//
// IR: nameHint("Node.$destroy")
// IR: release(
// IR-NEXT: freeObject(

struct Holder
{
    Node node;
    int count;
}

// A `retain` or `release` of a struct stands for every reference in it, until the expansion
// pass turns it into one instruction per reference. Returning the contents of a variable
// retains them, and the variable releases what it holds when it dies.
//
// IR-LABEL: nameHint("makeHolder")
// IR: [[RESULT:%[0-9a-zA-Z_]+]]{{.*}}: %Holder{{.*}}= load(
// IR-NEXT: retain([[RESULT]])
// IR: [[CONTENTS:%[0-9a-zA-Z_]+]]{{.*}}: %Holder{{.*}}= load(
// IR-NEXT: release([[CONTENTS]])
//
// EXPAND-LABEL: nameHint("makeHolder")
// EXPAND: [[RESULT:%[0-9a-zA-Z_]+]]{{.*}}: %Holder{{.*}}= load(
// EXPAND-NEXT: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= get_field([[RESULT]], %node)
// EXPAND-NEXT: retain([[NODE]])
[noinline]
Holder makeHolder(int value)
{
    Holder holder = Holder(new Node(value), 0);
    // The store to a field keeps `holder` a variable, which a value that is only constructed
    // and returned is not.
    holder.count = value;
    return holder;
}

[noinline]
int readNode(Node node)
{
    return node.value;
}

[noinline]
void replaceNode(inout Holder holder, int value)
{
    holder.node = new Node(value);
}

// Writes to the node, so a call to this function has side effects and may drop a reference.
[noinline]
int bumpNode(Node node)
{
    node.value = node.value + 1;
    return node.value;
}

// Replaces the node that `holder` holds while `node` is still in use.
[noinline]
int bumpAndReplaceNode(Node node, inout Holder holder)
{
    holder.node = new Node(node.value);
    return bumpNode(node);
}

// The call borrows the field of an SSA struct, so the field is not retained, and the struct
// releases its reference once, after its last use.
//
// IR-LABEL: nameHint("borrowField")
// IR-NOT: retain(
// IR: call %readNode
// IR-NOT: retain(
// IR: release(
// IR-NOT: release(
// IR: return_val(
[noinline]
int borrowField()
{
    Holder holder = makeHolder(1);
    return readNode(holder.node) + holder.count;
}

[noinline]
void replaceValue<T>(inout T value, T replacement)
{
    value = replacement;
}

// A variable of a type parameter needs no initializer, because `T` may hold no reference.
// Nothing reads the variable before its first store, so the variable needs no initial value,
// and nothing is loaded or released for that store.
//
// IR_VARIABLE-LABEL: nameHint("assignVariable")
// IR_VARIABLE: [[VARIABLE:%[0-9a-zA-Z_]+]]{{.*}}= var
// IR_VARIABLE-NOT: <ptr>
// IR_VARIABLE-NOT: load(
// IR_VARIABLE-NOT: release(
// IR_VARIABLE: store([[VARIABLE]], %first)
// IR_VARIABLE-NEXT: call %replaceValue
[noinline]
T assignVariable<T>(T first, T second)
{
    T value;
    value = first;
    replaceValue(value, second);
    return value;
}

// A reference that is loaded, read, and dropped with nothing in between that can release a
// reference needs no retain and release of its own.
//
// IR-LABEL: nameHint("readThroughVariable")
// IR: call %replaceNode
// IR-NOT: retain(
// IR-NOT: release(
// IR: call %replaceNode
[noinline]
int readThroughVariable()
{
    Holder holder = makeHolder(4);
    replaceNode(holder, 5);
    int value = holder.node.value;
    replaceNode(holder, 6);
    return value + holder.count;
}

// A struct whose field holds a class reference only for some type arguments, so that a
// variable of this type needs no initializer.
struct Carrier<T>
{
    T item;
    int count;
}

// A variable whose fields are all assigned before anything reads it is initialized by one
// store of the whole value (`foldFieldwiseInitialization`), so it needs no initial value, and
// nothing is loaded or released for the assignments.
//
// IR_FOLD-LABEL: nameHint("initializeByField")
// IR_FOLD: [[VARIABLE:%[0-9a-zA-Z_]+]]{{.*}}= var
// IR_FOLD-NOT: <ptr>
// IR_FOLD-NOT: load(
// IR_FOLD: [[VALUE:%[0-9a-zA-Z_]+]]{{.*}}: %Carrier{{.*}}= makeStruct(%item{{[0-9]*}}, 2 : Int)
// IR_FOLD-NEXT: store([[VARIABLE]], [[VALUE]])
// IR_FOLD-NOT: release(
// IR_FOLD: call %replaceValue
[noinline]
int initializeByField<T>(T item, T replacement)
{
    Carrier<T> carrier;
    carrier.item = item;
    carrier.count = 2;
    replaceValue(carrier, Carrier<T>(replacement, 7));
    return carrier.count;
}

// A variable whose fields are assigned on different paths stays a variable that is written
// field by field. It starts out with the default value of its type, whose reference is null,
// so the store to its field releases a null.
//
// IR_FIELD-LABEL: nameHint("assignField")
// IR_FIELD: [[DEFAULT:%[0-9a-zA-Z_]+]]{{.*}}: %Carrier{{.*}}= makeStruct(<ptr>, 0 : Int)
// IR_FIELD: [[VARIABLE:%[0-9a-zA-Z_]+]]{{.*}}= var
// IR_FIELD-NEXT: store([[VARIABLE]], [[DEFAULT]])
// IR_FIELD: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= load(
// IR_FIELD-NEXT: store(
// IR_FIELD-NEXT: release([[OLD]])
[noinline]
int assignField<T>(T item, T replacement, bool flag)
{
    Carrier<T> carrier;
    carrier.count = 2;
    if (flag)
        carrier.item = item;
    else
        carrier.item = replacement;
    replaceValue(carrier, Carrier<T>(replacement, 7));
    return carrier.count;
}

// A struct with an array that is too long for its default value to list every element. Like
// `Carrier`, it holds class references only for some type arguments.
struct Table<T>
{
    T slots[40];
    int count;
}

// The fields of the variable are assigned on different paths, so it starts out with the default
// value of its type, like `carrier` in `assignField`, and the store to `slots` releases the
// forty nulls of that value. The null references of a long array come from a generated function,
// whose loop stores a null into each element, so the variable gets them with one call instead of
// a `makeArray` that lists forty nulls.
//
// IR_ARRAY-LABEL: nameHint("assignSlots")
// IR_ARRAY: [[SLOTS:%[0-9a-zA-Z_]+]]{{.*}}: Array(ClassRef(%Node), 40 : Int){{.*}}= call %{{.*}}defaultConstructArray
// IR_ARRAY-NEXT: [[DEFAULT:%[0-9a-zA-Z_]+]]{{.*}}: %Table{{.*}}= makeStruct([[SLOTS]], 0 : Int)
// IR_ARRAY: [[VARIABLE:%[0-9a-zA-Z_]+]]{{.*}}= var
// IR_ARRAY-NEXT: store([[VARIABLE]], [[DEFAULT]])
//
// IR_ARRAY-LABEL: nameHint("_defaultConstructArray")
// IR_ARRAY: [[ARRAY:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(Array(ClassRef(%Node), 40 : Int)){{.*}}= var
// IR_ARRAY-NEXT: loop(
// IR_ARRAY: cmpLT({{.*}}, 40 : Int)
// IR_ARRAY: [[SLOT:%[0-9a-zA-Z_]+]]{{.*}}= getElementPtr([[ARRAY]],
// IR_ARRAY-NEXT: store([[SLOT]], <ptr>)
// IR_ARRAY: [[RESULT:%[0-9a-zA-Z_]+]]{{.*}}= load([[ARRAY]])
// IR_ARRAY-NEXT: return_val([[RESULT]])
[noinline]
int assignSlots<T>(T slots[40], bool flag)
{
    Table<T> table;
    table.count = 2;
    if (flag)
        table.slots = slots;
    return table.count;
}

// The variable `holder` holds the node while `bumpNode` runs, and `bumpNode` cannot reach the
// variable, so the node needs no retain and release around the call.
//
// IR-LABEL: nameHint("readHeldNode")
// IR: call %replaceNode
// IR-NOT: retain(
// IR: call %bumpNode
// IR-NOT: release(
// IR: call %replaceNode
[noinline]
int readHeldNode()
{
    Holder holder = makeHolder(8);
    replaceNode(holder, 9);
    int value = bumpNode(holder.node);
    replaceNode(holder, 10);
    return value + holder.count;
}

// `bumpAndReplaceNode` receives the address of `holder` and replaces the node in it, so the
// node stays retained for the duration of the call.
//
// IR-LABEL: nameHint("readReplacedNode")
// IR: call %replaceNode
// IR: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= load(
// IR-NEXT: retain([[NODE]])
// IR-NOT: release(
// IR: call %bumpAndReplaceNode
// IR-NEXT: release([[NODE]])
[noinline]
int readReplacedNode()
{
    Holder holder = makeHolder(11);
    replaceNode(holder, 12);
    int value = bumpAndReplaceNode(holder.node, holder);
    return value + holder.count;
}

// The holder dies after the read on one path and without a use on the other. Both paths lead
// to the same block, so one release at the start of that block replaces the two.
//
// IR-LABEL: nameHint("releaseAtJoin")
// IR: ifElse(
// IR-NOT: release(
// IR: param %result
// IR-NEXT: release(
// IR-NEXT: return_val(
[noinline]
int releaseAtJoin(bool readCount)
{
    Holder holder = makeHolder(13);
    int result = 0;
    if (readCount)
        result = holder.count + 1;
    return result;
}

[COM("5E0B0F5A-6C1D-4B8E-9A37-41D2C8E6F0A3")]
interface IOwner
{
    int getValue();
}

// A class behind a COM interface that owns a node.
class Owner : IOwner
{
    Node head;

    __init(int v)
    {
        head = new Node(v);
    }

    int getValue()
    {
        return head.value;
    }
}

// A reference to a COM interface is counted like a class reference: the store to `slot` retains
// `replacement` and releases the reference that `slot` held, and the generated C++ holds each
// of them in a pointer to the interface. That release can destroy the owner and release its
// node, so the node stays retained across it.
//
// IR-LABEL: nameHint("readAcrossComStore")
// IR: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= load(
// IR-NEXT: retain([[NODE]])
// IR-NEXT: retain([[REPLACEMENT:%[0-9a-zA-Z_]+]])
// IR-NEXT: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ComPtr(%IOwner){{.*}}= load(
// IR-NEXT: store({{.*}}, [[REPLACEMENT]])
// IR-NEXT: release([[OLD]])
// IR: release([[NODE]])
// IR-NEXT: return_val(
//
// CPP-DAG: static int32_t readAcrossComStore_0(Owner_0* owner_0, IOwner_0* * slot_0, IOwner_0* replacement_{{[0-9]+}})
// CPP-DAG: slang_retainComObject(replacement_{{[0-9]+}});
// CPP-DAG: IOwner_0* [[OLD:_S[0-9]+]] = *slot_0;
// CPP-DAG: slang_releaseComObject([[OLD]]);
[noinline]
int readAcrossComStore(Owner owner, inout IOwner slot, IOwner replacement)
{
    Node node = owner.head;
    slot = replacement;
    return node.value;
}

// A global variable without an initializer gets one in which every reference is null, so that
// the first store to the variable releases a null. `rememberValue` has one such variable for
// each type argument, and only the ones that hold a reference get an initializer.
//
// CPP-DAG: int32_t last_{{[0-9]+}};
// CPP-DAG: Node_0* last_{{[0-9]+}} = static_cast<Node_0*>(nullptr);
// CPP-DAG: _slang_Optional_Holder_0 last_{{[0-9]+}} = { { static_cast<Node_0*>(nullptr), int(0) }, false };
[noinline]
void rememberValue<T>(T value)
{
    static T last;
    last = value;
}

// The payload of an empty `Optional<Holder>` is a `Holder` that nothing reads. The reference
// in it has no value until the ownership pass makes it the null reference, both in a function
// and in the initializer of a global variable.
//
// IR-LABEL: nameHint("findHolder")
// IR-NOT: defaultConstruct
// IR: makeStruct(<ptr>, 0 : Int)
//
// CPP-DAG: lastFound_{{[0-9]+}} = { { static_cast<Node_0*>(nullptr), int(0) }, false };
static Optional<Holder> lastFound = none;

[noinline]
Optional<Holder> findHolder(bool found)
{
    if (found)
        return makeHolder(16);
    return none;
}

// A struct with more references than the default value of an array ever lists.
struct Archive
{
    Node entries[5000];
}

// `lowerOptionalType` gives up on the payload of an empty `Optional<Archive>` and leaves the
// whole array to one `DefaultConstruct`. The ownership pass gives every element a value: it
// replaces the instruction with a call to a function that stores a null into each element.
//
// IR-LABEL: nameHint("findArchive")
// IR-NOT: defaultConstruct
// IR: [[ENTRIES:%[0-9a-zA-Z_]+]]{{.*}}: Array(ClassRef(%Node), 5000 : Int){{.*}}= call %{{.*}}defaultConstructArray
// IR-NEXT: makeStruct([[ENTRIES]])
[noinline]
Optional<Archive> findArchive()
{
    return none;
}

// The memory of an `out` parameter has no value when the function starts, so the store of the
// new object releases nothing.
//
// IR-LABEL: nameHint("produceNode")
// IR: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= call
// IR-NEXT: store({{.*}}, [[NODE]])
// IR-NEXT: return_val(
[noinline]
void produceNode(out Node node, int value)
{
    node = new Node(value);
}

// The caller gives up the object that the argument of an `out` parameter holds: it stores a
// null reference into the argument before the call, which releases the object.
//
// IR-LABEL: nameHint("replaceThroughOut")
// IR: [[VAR:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(ClassRef(%Node)){{.*}}= var
// IR: store([[VAR]],
// IR-NEXT: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= load([[VAR]])
// IR-NEXT: store([[VAR]],
// IR-NEXT: release([[OLD]])
// IR-NEXT: call %produceNode([[VAR]],
[noinline]
int replaceThroughOut()
{
    Node node = new Node(1);
    produceNode(node, 2);
    return node.value;
}

// No store in the first block gives the parameter its first value when the function writes it
// on two paths, so the parameter starts out with a null reference, and each store releases
// the value it overwrites, as a store to a variable does.
//
// IR-LABEL: nameHint("produceEither")
// IR: param [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: OutParam(ClassRef(%Node))
// IR: store([[NODE]],
// IR-NEXT: ifElse(
// IR: [[OLD:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= load([[NODE]])
// IR-NEXT: store([[NODE]],
// IR-NEXT: release([[OLD]])
[noinline]
void produceEither(out Node node, bool first)
{
    if (first)
        node = new Node(1);
    else
        node = new Node(2);
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Node node = new Node(1);
    Owner owner = new Owner(14);
    IOwner slot = owner;
    IOwner replacement = new Owner(15);
    Node slots[40] = {
        node, node, node, node, node, node, node, node, node, node,
        node, node, node, node, node, node, node, node, node, node,
        node, node, node, node, node, node, node, node, node, node,
        node, node, node, node, node, node, node, node, node, node
    };
    rememberValue(node);
    rememberValue(1);
    outputBuffer[0] = borrowField() + assignVariable(new Node(2), new Node(3)).value +
                      readThroughVariable() + assignField(node, new Node(7), true) +
                      initializeByField(node, new Node(7)) +
                      assignSlots(slots, true) + readHeldNode() + readReplacedNode() +
                      releaseAtJoin(true) + readAcrossComStore(owner, slot, replacement) +
                      (findHolder(false).hasValue ? 1 : 0) + (findArchive().hasValue ? 1 : 0) +
                      replaceThroughOut();
    produceEither(node, true);
    rememberValue(findHolder(false));
    lastFound = findHolder(true);
}
