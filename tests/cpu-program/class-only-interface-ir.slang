//TEST:SIMPLE(filecheck=LOWER):-no-codegen -dump-ir
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after foldRetainRelease
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain

// Checks how the IR represents a value of a class-only interface type. Every class that
// conforms to the interface is a reference type, so the value is one reference to an object:
// an `ObjectRef` when the object can be of more than one class, and a `ClassRef` of the class
// when the program has only one class that conforms. The class of the object behind an
// `ObjectRef` is read from the object's header.

// The front end marks the interface, which is what tells the later passes that its values are
// references.
//
// LOWER: [ClassOnlyInterface]
// LOWER: %IShape{{.*}}= interface(
interface IShape : IClass
{
    float area();
}

interface ILabel : IClass
{
    int label();
}

// Every class conforms to `IClass`.
//
// LOWER: witness_table_t(%IClass)(ClassRef(%Circle))
//
// CPP: struct Circle{{[_0-9]*}} : SlangObjectHeader
class Circle : IShape
{
    float radius;
    __init(float r) { radius = r; }
    float area() { return 3.0f * radius * radius; }
}

class Square : IShape
{
    float side;
    __init(float s) { side = s; }
    float area() { return side * side; }
}

class Tag : ILabel
{
    int value;
    __init(int v) { value = v; }
    int label() { return value; }
}

// A conversion from a class to the interface gives the same reference another type. The
// reference that the constructor returns becomes the result, so the function retains and
// releases nothing.
//
// An allocation records the destroy function and the type ID of the class in the object's
// header.
//
// LOWER-LABEL: nameHint("makeShape")
// LOWER: func %makeShape{{.*}}: Func(%IShape, Int)
// LOWER: makeExistential(
//
// IR-LABEL: nameHint("makeShape")
// IR: func %makeShape{{.*}}: Func(ObjectRef, Int)
// IR: [[CIRCLE:%[0-9a-zA-Z_]+]]{{.*}}: ClassRef(%Circle){{.*}}= call
// IR-NEXT: [[RESULT:%[0-9a-zA-Z_]+]]{{.*}}: ObjectRef{{.*}}= castObjectRef([[CIRCLE]])
// IR-NEXT: return_val([[RESULT]])
//
// CPP: slang_allocObject<Circle{{[_0-9]*}}, &Circle{{.*}}destroy{{[_0-9]*}}, {{[0-9]+}}U>()
// CPP: static SlangObjectHeader* makeShape{{[_0-9]*}}(
// CPP: static_cast<SlangObjectHeader*>(
[noinline]
IShape makeShape(int kind)
{
    if (kind == 0)
        return new Circle(1.0f);
    return new Square(2.0f);
}

// A call through the interface reads the type ID of the object, and each case of the dispatch
// converts the reference to a reference to the class of that case. The order of the cases is
// not fixed, so the checks accept either.
//
// IR-LABEL: nameHint("areaOf")
// IR: param %shape{{.*}}: ObjectRef
// IR: getObjectTypeID(%shape)
// IR: switch(
// IR-DAG: : ClassRef(%Circle){{.*}}= castObjectRef(%shape)
// IR-DAG: call %Circle{{.*}}area(
// IR-DAG: : ClassRef(%Square){{.*}}= castObjectRef(%shape)
// IR-DAG: call %Square{{.*}}area(
//
// CPP: static float areaOf{{[_0-9]*}}(SlangObjectHeader* [[SHAPE:shape[_0-9]*]])
// CPP: slang_getObjectTypeID([[SHAPE]])
// CPP-DAG: Circle_area{{[_0-9]*}}(static_cast<Circle{{[_0-9]*}}*>([[SHAPE]]))
// CPP-DAG: Square_area{{[_0-9]*}}(static_cast<Square{{[_0-9]*}}*>([[SHAPE]]))
[noinline]
float areaOf(IShape shape)
{
    return shape.area();
}

// A type test compares the type ID.
//
// IR-LABEL: nameHint("isCircle")
// IR: getObjectTypeID(
// IR: cmpEQ(
//
// CPP: static bool isCircle{{[_0-9]*}}(SlangObjectHeader*
// CPP: slang_getObjectTypeID(
[noinline]
bool isCircle(IShape shape)
{
    return shape is Circle;
}

// An optional value of the interface type is the same reference, and `none` is the null
// reference.
//
// IR-LABEL: nameHint("findShape")
// IR: func %findShape{{.*}}: Func(ObjectRef, Int)
// IR: return_val(<ptr>)
//
// CPP: static SlangObjectHeader* findShape{{[_0-9]*}}(
// CPP: return nullptr;
[noinline]
Optional<IShape> findShape(int kind)
{
    if (kind < 0)
        return none;
    return Optional<IShape>(makeShape(kind));
}

// `Tag` is the only class that conforms to `ILabel`, so a value of type `ILabel` is a reference
// to a `Tag`, and a call through it is a direct call.
//
// IR-LABEL: nameHint("makeLabel")
// IR: func %makeLabel{{.*}}: Func(ClassRef(%Tag), Int)
//
// CPP: static Tag{{[_0-9]*}}* makeLabel{{[_0-9]*}}(
[noinline]
ILabel makeLabel(int value)
{
    return new Tag(value);
}

// IR-LABEL: nameHint("labelOf")
// IR: param %label{{.*}}: ClassRef(%Tag)
// IR-NOT: getObjectTypeID
// IR: call %Tag{{.*}}label(%label)
//
// CPP: static int32_t labelOf{{[_0-9]*}}(Tag{{[_0-9]*}}* label
[noinline]
int labelOf(ILabel label)
{
    return label.label();
}

RWStructuredBuffer<float> outputBuffer;

// A release of an `ObjectRef` names no class: the destroy function comes from the header of
// the object.
//
// IR-LABEL: nameHint("computeMain")
// IR: [[SHAPE:%[0-9a-zA-Z_]+]]{{.*}}: ObjectRef{{.*}}= call %makeShape(
// IR: release([[SHAPE]])
//
// CPP: SlangObjectHeader* [[MAIN_SHAPE:shape[_0-9]*]] = makeShape
// CPP: slang_releaseObject([[MAIN_SHAPE]]);
[numthreads(1, 1, 1)]
void computeMain()
{
    IShape shape = makeShape(1);
    outputBuffer[0] = areaOf(shape);
    outputBuffer[1] = isCircle(shape) ? 1.0f : 0.0f;
    if (let found = findShape(0))
        outputBuffer[2] = areaOf(found);
    outputBuffer[3] = float(labelOf(makeLabel(7)));
}
