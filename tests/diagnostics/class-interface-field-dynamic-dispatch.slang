//TEST:SIMPLE(diag=CHECK): -target host-cpp -stage compute -entry computeMain

// A field of a class may have an interface type. When values of more than one type are stored
// into the field, a call through the field is dispatched dynamically, and dynamic dispatch packs
// the value into ordinary bytes. A class reference cannot be packed that way, so storing both an
// instance of a class and a struct into the same field is an error.
// `tests/cpu-program/class-interface-field.slang` runs the accepted forms.

interface IShape
{
    int area();
}

class Square : IShape
//CHECK:       ^^^^^^ type cannot be packed for dynamic dispatch
//CHECK:       ^^^^^^ type 'Square' contains fields that cannot be packed into ordinary bytes for dynamic dispatch.
{
    int side;

    __init(int s) { side = s; }

    int area() { return side * side; }
}

struct Circle : IShape
{
    int r;
    int area() { return r * r * 3; }
}

// Both a reference to a `Square` and a `Circle` value are stored into `shape`.
class Holder
{
    IShape shape;

    __init(int s)
    {
        if (s > 0)
        {
            shape = new Square(s);
        }
        else
        {
            Circle c;
            c.r = 2;
            shape = c;
        }
    }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let first = new Holder(3);
    let second = new Holder(0);
    outputBuffer[0] = first.shape.area() + second.shape.area();
}
