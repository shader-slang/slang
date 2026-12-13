//TEST:SIMPLE(diag=CHECK): -no-codegen

// Checks the rules of class-only interfaces, which are the interfaces that inherit from
// `IClass`: only a class can implement one, its members take a reference to the object as
// their receiver, and it is neither a COM interface nor an interface with a size bound.

interface IShape : IClass
{
    float area();

    [mutating] void grow();
/*CHECK:
     ^^^^^^^^ receiver-mode specifier is not allowed on a member of a class-only interface
     ^^^^^^^^ receiver-mode specifier 'mutating' is not allowed on a member of a class-only interface; its receiver is a reference to an object and always uses the `in` parameter-passing mode.
*/
}

interface IPolygon : IShape
{
}

class Circle : IShape
{
    float radius;
    float area() { return radius; }
    void grow() { radius += 1.0f; }
}

// A class may list `IClass`, and an extension of a class may add a class-only interface.
class Empty : IClass
{
}

extension Empty : IPolygon
{
    float area() { return 0.0f; }
    void grow() {}
}

struct Point : IShape
//CHECK:       ^^^^^^ type 'Point' cannot conform to class-only interface 'IShape'
//CHECK:       ^^^^^^ type 'Point' cannot conform to 'IShape': only a class can conform to a class-only interface, which is `IClass` or an interface that inherits from it
{
    float area() { return 0.0f; }
    void grow() {}
}

struct Marker : IClass
//CHECK:        ^^^^^^ type 'Marker' cannot conform to class-only interface 'IClass'
//CHECK:        ^^^^^^ type 'Marker' cannot conform to 'IClass': only a class can conform to a class-only interface, which is `IClass` or an interface that inherits from it
{
}

enum Color : IClass
//CHECK:     ^^^^^^ type 'Color' cannot conform to class-only interface 'IClass'
//CHECK:     ^^^^^^ type 'Color' cannot conform to 'IClass': only a class can conform to a class-only interface, which is `IClass` or an interface that inherits from it
{
    Red,
}

struct Plain
{
}

extension Plain : IPolygon
//CHECK:          ^^^^^^^^ type 'Plain' cannot conform to class-only interface 'IPolygon'
//CHECK:          ^^^^^^^^ type 'Plain' cannot conform to 'IPolygon': only a class can conform to a class-only interface, which is `IClass` or an interface that inherits from it
{
    float area() { return 0.0f; }
    void grow() {}
}

[COM("0A0A0A0A-0000-0000-0000-000000000001")]
interface IComShape : IShape
//CHECK:              ^^^^^^ a [COM] interface cannot inherit from a class-only interface
//CHECK:              ^^^^^^ a [COM] interface cannot inherit from class-only interface 'IShape'
{
}

// A class-only interface cannot inherit from a COM interface either: an interface that does must
// be a COM interface itself.
[COM("0A0A0A0A-0000-0000-0000-000000000002")]
interface IComBase
{
}

interface IMixed : IClass, IComBase
//CHECK:                   ^^^^^^^^ non-COM interface inheriting from COM interface
//CHECK:                   ^^^^^^^^ an interface type that inherits from a [COM] interface must itself be a [COM] interface
{
}

[anyValueSize(16)]
/*CHECK:
 ^^^^^^^^^^^^ 'anyValueSize' is not allowed on a class-only interface
 ^^^^^^^^^^^^ 'anyValueSize' is not allowed on class-only interface 'ISized': a value of its type is a reference to an object, whatever the size of the object
*/
interface ISized : IClass
{
}

T requireClass<T : IClass>(T value)
{
    return value;
}

struct Value
{
}

extension Value : IClass
//CHECK:          ^^^^^^ type 'Value' cannot conform to class-only interface 'IClass'
//CHECK:          ^^^^^^ type 'Value' cannot conform to 'IClass': only a class can conform to a class-only interface, which is `IClass` or an interface that inherits from it
{
}

// A class-only interface may inherit from an ordinary interface, whose members keep the
// receivers that it declares for them.
interface IRenamable
{
    [mutating] void rename(int code);
}

interface INamedShape : IClass, IRenamable
{
}

// An array of optional references has no default value, so it needs an initializer.
static Optional<IShape> gShape;
static Optional<IShape> gShapes[2];
//CHECK:                ^^^^^^^ a variable that holds an optional class reference must be initialized
//CHECK:                ^^^^^^^ variable 'gShapes' of type 'Optional<IShape>[2]' holds an optional class reference, which is neither 'none' nor a reference to an object until it is initialized; add an initializer

void test(IShape shape, Value value, Circle circle, INamedShape named)
{
    // `rename` has the `[mutating]` receiver of `IRenamable`, which an immutable reference
    // cannot be passed to.
    named.rename(1);
//CHECK:        ^ mutating method cannot be called on immutable value
//CHECK:        ^ mutating method 'rename' cannot be called on an immutable value
    INamedShape renamed = named;
    renamed.rename(2);

    // The parameter is an immutable reference to the object.
    shape = circle;
/*CHECK:
    ^^^^^ 'shape' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
          ^ left of '=' is not an l-value
          ^ left of '=' is not an l-value.
*/

    requireClass(circle);
    requireClass(value);

    // A value of the interface type always refers to an object, so the type has no default
    // value, and `none` is not a value of it.
    IShape made = IShape();
//CHECK:                ^ cannot initialize an interface variable with defaults
//CHECK:                ^ initializing an interface variable with defaults is not supported. Please provide a compatible initializer or leave the variable uninitialized

    IShape missing = none;
//CHECK:             ^^^^ type mismatch in expression
//CHECK:             ^^^^ expected an expression of type 'IShape', got '__none_t'

    IShape* pointer;
//CHECK:  ^ pointer to managed resource invalid
//CHECK:  ^ pointer to a managed resource is invalid, use `NativeRef<T>` instead
}
