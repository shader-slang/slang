//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=EXPAND):-target host-cpp -stage compute -entry computeMain -dump-ir-after expandAggregateOps
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain

// Checks the shape of the reference counting that the compiler produces, namely where the
// destroy function of a class comes from, which retains and releases the ownership pass and
// the folding pass leave out, how the ones on aggregates are expanded, and that the generated
// C++ gives an undefined reference the value null.
// `class-reference-counting.slang` checks that the counts balance when the code runs.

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
// EXPAND-NEXT: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: %Node{{.*}}= get_field([[RESULT]], %node)
// EXPAND-NEXT: retain([[NODE]])
[noinline]
Holder makeHolder(int value)
{
    Holder holder;
    holder.node = new Node(value);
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

// Nothing reads the variable before its first store, so the variable needs no initial value,
// and nothing is loaded or released for that store.
//
// IR-LABEL: nameHint("assignVariable")
// IR-NOT: LoadFromUninitializedMemory
// IR: = var
// IR-NOT: load(
// IR: call %makeHolder
// IR-NEXT: store(
// IR-NEXT: call %replaceNode
[noinline]
int assignVariable()
{
    Holder holder;
    holder = makeHolder(2);
    replaceNode(holder, 3);
    return holder.count;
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

// A variable that is written field by field is read before any store to the whole variable.
// It starts out with an undefined value, which holds no references by convention, so the store
// to its field releases a null.
//
// IR-LABEL: nameHint("assignField")
// IR: [[UNDEFINED:%[0-9a-zA-Z_]+]]{{.*}}: %Holder{{.*}}= LoadFromUninitializedMemory
// IR: [[VARIABLE:%[0-9a-zA-Z_]+]]{{.*}}= var
// IR-NEXT: store([[VARIABLE]], [[UNDEFINED]])
[noinline]
int assignField(Node node)
{
    Holder holder;
    holder.node = node;
    holder.count = 2;
    replaceNode(holder, 7);
    return holder.count;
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
// IR: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: %Node{{.*}}= load(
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

// The generated C++ holds a COM reference in a `ComPtr`, whose assignment releases the reference
// it overwrites. The store to `slot` can therefore destroy the owner and release its node, so
// the node stays retained across the store.
//
// IR-LABEL: nameHint("readAcrossComStore")
// IR: [[NODE:%[0-9a-zA-Z_]+]]{{.*}}: %Node{{.*}}= load(
// IR-NEXT: retain([[NODE]])
// IR-NEXT: store(
// IR: release([[NODE]])
// IR-NEXT: return_val(
[noinline]
int readAcrossComStore(Owner owner, inout IOwner slot, IOwner replacement)
{
    Node node = owner.head;
    slot = replacement;
    return node.value;
}

// The loop reads `last` before the first iteration assigns it, which the compiler warns about,
// so the block parameter that stands for `last` in the loop receives an undefined value on
// entry. An undefined reference is null by convention, and the first iteration releases it when
// it assigns the first node. The generated code therefore initializes the variable that
// replaces the block parameter, instead of declaring it without a value.
//
// CPP: sumEarlierNodes_0(int32_t
// CPP: Node_0* [[UNDEFINED:[a-zA-Z0-9_]+]] = {};
// CPP: Node_0* [[LAST:[a-zA-Z0-9_]+]] = [[UNDEFINED]];
// CPP: slang_releaseObject<{{.*}}>([[LAST]]);
[noinline]
int sumEarlierNodes(int count)
{
    Node last;
    int sum = 0;
    for (int i = 0; i < count; i++)
    {
        if (i > 0)
            sum += last.value;
        last = new Node(i);
    }
    return sum;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Node node = new Node(1);
    Owner owner = new Owner(14);
    IOwner slot = owner;
    IOwner replacement = new Owner(15);
    outputBuffer[0] = borrowField() + assignVariable() + readThroughVariable() +
                      assignField(node) + readHeldNode() + readReplacedNode() +
                      releaseAtJoin(true) + readAcrossComStore(owner, slot, replacement) +
                      sumEarlierNodes(3);
}
