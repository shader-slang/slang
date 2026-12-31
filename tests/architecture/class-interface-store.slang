// A class field can hold an interface value. Check the store produced by lowering, then
// require specialization to handle that same program. Run slangc separately so a crash
// in the consumer fails its test without taking down the test runner.
//TEST:COMMAND_LINE_SIMPLE(filecheck=FRONT): -no-codegen -validate-ir -dump-ir
//TEST:COMMAND_LINE_SIMPLE(filecheck=SPECIALIZED): -target host-cpp -stage compute -entry computeMain -validate-ir -dump-ir-after finalizeSpecialization

// The stored value must provide an area calculation.
interface IShape
{
    int area();
}

// The radius is the payload used by the concrete area implementation.
struct Circle : IShape
{
    int radius;
    int area() { return radius * radius * 3; }
}

// The interface field keeps the circle and its witness together on the object.
class Holder
{
    IShape shape;

    __init(int radius)
    {
        Circle circle;
        circle.radius = radius;
        shape = circle;
    }
}

// The constructor must pair the circle it initialized with the conformance for
// Circle and store that pair on the object it returns.
// FRONT: {{^}}### LOWER-TO-IR:
// FRONT: {{^}}witness_table [[WITNESS:%[^ ]+]] : witness_table_t(%IShape)(%Circle)
// FRONT-LABEL: {{^}}func {{%[^ ]+}} : Func(ClassRef(%Holder), Int)
// FRONT: param [[RADIUS:%[^ ]+]] : Int
// FRONT: [[HOLDER:%[^ ]+]] : ClassRef(%Holder) = allocObj
// FRONT: [[CIRCLE:%[^ ]+]] : Ptr(%Circle) = var
// FRONT: [[MEMBER:%[^ ]+]] : Ptr(Int) = get_field_addr([[CIRCLE]], %radius)
// FRONT: store([[MEMBER]], [[RADIUS]])
// FRONT: [[ADDR:%[^ ]+]] : Ptr(%IShape) = get_field_addr([[HOLDER]], %shape)
// FRONT: [[DATA:%[^ ]+]] : %Circle = load([[CIRCLE]])
// FRONT: [[VALUE:%[^ ]+]] : %IShape = makeExistential([[DATA]], [[WITNESS]])
// FRONT: store([[ADDR]], [[VALUE]])
// FRONT: return_val([[HOLDER]])
// FRONT-LABEL: }

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let holder = new Holder(3);
    outputBuffer[0] = holder.shape.area();
}

// Follow the payload from the field to the method call. A call on a newly
// constructed circle could still have the right type and feed the same store.
// SPECIALIZED: {{^}}### AFTER finalizeSpecialization:
// SPECIALIZED-LABEL: {{^}}func %computeMain
// SPECIALIZED: [[OBJECT:%[^ ]+]] : ClassRef(%Holder) = call
// SPECIALIZED: [[FIELD:%[^ ]+]] : {{.*}} = get_field_addr([[OBJECT]], %shape)
// SPECIALIZED: [[SHAPE:%[^ ]+]] : {{.*}} = load([[FIELD]])
// SPECIALIZED: [[PAYLOAD:%[^ ]+]] : %Circle = GetValueFromTaggedUnion([[SHAPE]])
// SPECIALIZED: [[AREA:%[^ ]+]] : Int = call [[CALLEE:%[^(]+]]([[PAYLOAD]])
// SPECIALIZED: store({{[^,]+}}, [[AREA]])
// SPECIALIZED-LABEL: }
// Match the called function by its source name without relying on IR name mangling.
// SPECIALIZED: [nameHint("Circle.area")]
// SPECIALIZED-NEXT: func [[CALLEE]] : Func(Int, %Circle)
