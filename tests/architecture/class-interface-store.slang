// A class field can hold an interface value. Check the store produced by lowering, then
// require specialization to handle that same program. Run slangc separately so a crash
// in the consumer fails its test without taking down the test runner.
//TEST:COMMAND_LINE_SIMPLE(filecheck=FRONT): -no-codegen -validate-ir -dump-ir
//TEST:COMMAND_LINE_SIMPLE(filecheck=SPECIALIZED): -target host-cpp -stage compute -entry computeMain -validate-ir -dump-ir-after finalizeSpecialization

interface IShape
{
    int area();
}

struct Circle : IShape
{
    int radius;
    int area() { return radius * radius * 3; }
}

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

// FRONT: ### LOWER-TO-IR:
// FRONT: let [[ADDR:%[^ ]+]] : Ptr(%IShape) = get_field_addr({{.*}}, %shape)
// FRONT: let [[VALUE:%[^ ]+]] : %IShape = makeExistential(
// FRONT: store([[ADDR]], [[VALUE]])

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let holder = new Holder(3);
    outputBuffer[0] = holder.shape.area();
}

// The concrete type may be known here or dispatch may still be dynamic.
// SPECIALIZED: ### AFTER finalizeSpecialization:
// SPECIALIZED: func %computeMain
// SPECIALIZED: [[AREA:%[^ ]+]] : Int = call
// SPECIALIZED: store({{[^,]+}}, [[AREA]])
