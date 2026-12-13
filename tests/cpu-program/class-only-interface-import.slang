//TEST:EXECUTABLE:

// Checks that a class can implement a class-only interface that another module declares, and
// that a call through the interface reaches the class of the object whichever module declares
// that class: `areaOf` is compiled in the imported module and runs `Circle.area` of this one.

import "class-only-interface-module";

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

class Circle : IShape
{
    float radius;
    __init(float r) { radius = r; }
    float area() { return 3.0f * radius * radius; }
}

[noinline]
void testImportedInterface()
{
    IShape shapes[2] = { new Circle(1.0f), makeSquare(2.0f) };
    printf("areas %.1f %.1f\n", areaOf(shapes[0]), areaOf(shapes[1]));
    if (let square = shapes[1] as Square)
        printf("square of side %.1f\n", square.side);
    if (shapes[0] is Square)
        printf("the circle is a square\n");
}

export __extern_cpp int main()
{
    testImportedInterface();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
