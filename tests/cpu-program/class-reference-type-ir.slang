//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain

// Checks how the IR types a class. The `class` instruction declares the data of one instance,
// which lives on the heap, and every value that refers to an instance has the type `ClassRef`
// of that instruction.

interface ICounter
{
    int get();
}

// A field that refers to another instance holds a reference, including a reference to an
// instance of the class that declares the field.
//
// LOWER: class %Node
// LOWER: field(%next, Optional(ClassRef(%Node)))
//
// CPP: struct Node{{[_0-9]*}} : SlangObjectHeader
// CPP: Node{{[_0-9]*}}* next{{[_0-9]*}};
class Node : ICounter
{
    int value;
    Optional<Node> next;

    // The receiver of a method is a reference to the instance.
    //
    // LOWER: func %Node{{.*}}get{{.*}}: Func(Int, ClassRef(%Node))
    // LOWER: param %this{{.*}}: ClassRef(%Node)
    int get() { return value; }

    // The type that conforms to the interface is the type of the values that are passed for
    // it, which is the reference.
    //
    // LOWER: witness_table {{.*}}: witness_table_t(%ICounter)(ClassRef(%Node))

    // A constructor allocates the instance, and addresses its fields through the reference
    // that `allocObj` returns.
    //
    // LOWER: func %Node{{.*}}init{{.*}}: Func(ClassRef(%Node), Int)
    // LOWER: [[OBJ:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Node){{.*}}= allocObj
    // LOWER: : Ptr(Int){{.*}}= get_field_addr([[OBJ]], %value)
    __init(int v)
    {
        value = v;
        next = none;
    }
}

// A struct holds the reference, not the instance.
//
// LOWER: struct %Holder
// LOWER: field(%node, ClassRef(%Node))
struct Holder
{
    Node node;
    int count;
}

// A class nested in a generic is a `specialize` of that generic until specialization, and a
// value of it is already known to be a reference. Specialization gives `Outer<int>.Box` a
// `class` instruction of its own.
//
// IR: class %Outer{{.*}}Box
//
// LOWER: func %Outer{{.*}}Box{{.*}}init{{.*}}: Func(ClassRef(specialize(%{{[0-9a-zA-Z_]+}}, %T{{[0-9]*}})), %T{{[0-9]*}})
// LOWER: : ClassRef(specialize(%{{[0-9a-zA-Z_]+}}, %T{{[0-9]*}})){{.*}}= allocObj
struct Outer<T>
{
    class Box
    {
        T item;
        __init(T v) { item = v; }
    }
}

// A parameter of class type is a reference, and a field is read through it.
//
// LOWER: func %readNode{{.*}}: Func(Int, ClassRef(%Node))
// LOWER: param %n{{.*}}: ClassRef(%Node)
// LOWER: get_field_addr(%n, %value)
int readNode(Node n)
{
    return n.value;
}

int useCounter<T : ICounter>(T counter)
{
    return counter.get();
}

RWStructuredBuffer<int> outputBuffer;

// The result of a constructor is a reference to the instance that the constructor allocated.
//
// IR-LABEL: nameHint("computeMain")
// IR: : ClassRef(%Node){{.*}}= call %Node{{.*}}init
// IR: : ClassRef(%Outer{{.*}}Box){{.*}}= call %Outer{{.*}}Box{{.*}}init
//
// CPP: Node{{[_0-9]*}}* {{.*}} = slang_allocObject<Node{{[_0-9]*}}, &Node{{.*}}destroy{{[_0-9]*}}, {{[0-9]+}}U>();
[numthreads(1, 1, 1)]
void computeMain()
{
    Node n = new Node(3);
    Holder h = Holder(n, 1);
    Outer<int>.Box b = new Outer<int>.Box(5);
    outputBuffer[0] = readNode(n) + readNode(h.node) + b.item + useCounter(n);
}
