//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease

// Checks the shape of the reference counting that the compiler produces, namely where the
// destroy function of a class comes from, and which retains and releases the ownership pass
// and the folding pass leave out. `class-reference-counting.slang` checks that the counts
// balance when the code runs.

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

// The front end generates the destroy function with a linkage name, so that it is part of the
// module that defines the class. Its body only frees the object.
//
// LOWER: [export("_SD{{.*}}4Node")]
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

// The first store to a variable overwrites the null it starts out with, so nothing is loaded or
// released for it.
//
// IR-LABEL: nameHint("assignVariable")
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

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = borrowField() + assignVariable() + readThroughVariable();
}
