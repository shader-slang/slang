//TEST:SIMPLE(diag=CHECK): -lang slang -std 2026 -no-codegen

// Checks how `dyn` and class-only interfaces combine in Slang 2026. A class-only interface may
// be declared `dyn`, and the rules for the declaration of a `dyn` interface then apply to it.
// The rules for the types that conform to a `dyn` interface exist because a value of the
// interface type holds a copy of a value of the conforming type. They do not apply to a class
// that conforms to a class-only interface, because a value of that interface type holds a
// reference to the object instead.

dyn interface IShape : IClass
{
    float area();
}

// A class that holds a resource conforms to the `dyn` class-only interface.
class TexturedShape : IShape
{
    Texture2D texture;
    float area() { return 2.0f; }
}

// A class also conforms to it through an extension.
class PlainShape
{
}

extension PlainShape : IShape
{
    float area() { return 3.0f; }
}

// The same two conformances to an ordinary `dyn` interface are errors.
dyn interface IValue
{
    float area();
}

struct TexturedValue : IValue
{
    Texture2D texture;
//CHECK:      ^^^^^^^ opaque member with dyn interface inheritance
//CHECK:      ^^^^^^^ cannot have opaque member 'texture' when inheriting from dyn interface 'IValue'.
    float area() { return 2.0f; }
}

struct PlainValue
{
}

extension PlainValue : IValue
//CHECK:  ^^^^^^^^^^ extension cannot conform to dyn interface
//CHECK:  ^^^^^^^^^^ cannot use a extension to conform to a dyn interface 'IValue'.
{
    float area() { return 3.0f; }
}

// A class-only interface that is not `dyn` may declare an associated type, and a `dyn` one may
// not.
interface IContainer : IClass
{
    associatedtype Element;
}

dyn interface IDynContainer : IClass
{
    associatedtype Element;
//CHECK:           ^^^^^^^ dyn interfaces cannot have associatedType members
//CHECK:           ^^^^^^^ dyn interfaces cannot have associatedType members.
}

float areaOf(dyn IShape shape)
{
    return shape.area();
}

int useObject(dyn IClass object)
{
    return 0;
}
