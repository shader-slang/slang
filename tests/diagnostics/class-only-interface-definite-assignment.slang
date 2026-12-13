//TEST:SIMPLE(diag=CHECK): -target host-cpp -entry main -stage compute

// Checks that a value of a class-only interface type, which is a reference to an object and
// cannot be null, has to be assigned before it is read, under the rules that apply to a value
// of a class type.

interface IShape : IClass
{
    float area();
}

class Circle : IShape
{
    float radius;
    __init(float r) { radius = r; }
    float area() { return radius; }
}

struct Holder
{
    IShape shape;
    int tag;
}

class Owner
{
    IShape shape;

    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'shape', which holds a class reference
*/
}

float readLocal()
{
    IShape shape;
    return shape.area();
//CHECK:             ^ variable that holds a class reference is used before it is assigned
//CHECK:             ^ variable 'shape' holds a class reference and is used before it is assigned
}

float readField()
{
    Holder holder;
    holder.tag = 1;
    return holder.shape.area();
//CHECK:                    ^ variable that holds a class reference is used before it is assigned
//CHECK:                    ^ variable 'holder.shape' holds a class reference and is used before it is assigned
}

void produce(out IShape shape)
{
}
/*CHECK:
^ out parameter that holds a class reference is not assigned
^ returning without assigning out parameter 'shape', which holds a class reference
*/

float readAssigned(bool flag)
{
    IShape shape;
    if (flag)
        shape = new Circle(1.0f);
    else
        shape = new Circle(2.0f);
    return shape.area();
}

void main()
{
}
