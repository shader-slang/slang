// A module that declares a class-only interface and a class that implements it, for
// `class-only-interface-import.slang` to import.

module "class-only-interface-module";

public interface IShape : IClass
{
    public float area();
}

public class Square : IShape
{
    public float side;
    public __init(float s) { side = s; }
    public float area() { return side * side; }
}

[noinline]
public float areaOf(IShape shape)
{
    return shape.area();
}

[noinline]
public IShape makeSquare(float side)
{
    return new Square(side);
}
