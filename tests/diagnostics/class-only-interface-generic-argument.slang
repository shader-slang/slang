//TEST:SIMPLE(diag=CHECK): -no-codegen
//TEST:SIMPLE(diag=CHECK): -no-codegen -std 2025

// Checks that a class-only interface type cannot be a type argument of a generic that the
// program declares, whether the argument is written or inferred, and in every language version.
// The types of the core module that store a reference accept it, and so does a generic whose
// type argument only contains it.

struct Box<T>
{
    T value;
    int tag;
}

// A use that comes before the interface is checked before the bases of the interface are.
void before(Box<IShape> box) {}
//CHECK:    ^^^ cannot specialize generic with existential type
//CHECK:    ^^^ specializing 'Box' with an existential type is not allowed

interface IShape : IClass
{
    float area();
}

class Circle : IShape
{
    float radius = 1.0f;
    float area() { return 3.0f * radius * radius; }
}

interface IHandler<T>
{
    float handle(T value);
}

// An interface that names itself as a type argument among its own bases. The argument is
// checked while the bases of the interface are, and an ordinary interface is allowed there.
interface ISelfHandler : IHandler<ISelfHandler>
{
}

interface ISelfShape : IHandler<ISelfShape>, IClass
//CHECK:               ^^^^^^^^ cannot specialize generic with existential type
//CHECK:               ^^^^^^^^ specializing 'IHandler' with an existential type is not allowed
{
}

// Two interfaces that name each other.
interface IObserver : IHandler<ISubject>
//CHECK:              ^^^^^^^^ cannot specialize generic with existential type
//CHECK:              ^^^^^^^^ specializing 'IHandler' with an existential type is not allowed
{
}

interface ISubject : IObserver, IClass
{
}

typealias BoxOf<T> = Box<T>;
typealias ShapeAlias = IShape;

struct Defaulted<T = IShape>
{
    int tag;
}

T pass<T>(T value)
{
    return value;
}

T first<T>(T values[2])
{
    return values[0];
}

T unwrap<T>(Optional<T> value)
{
    return value.value;
}

float pairArea<T, U>(T a, U b)
{
    return 1.0f;
}

int countAll<each T>(expand each T values)
{
    return countof(T);
}

float areaOf<T : IShape>(T shape)
{
    return shape.area();
}

[Differentiable]
float firstScaled<T>(no_diff T values[2], float x)
{
    return 2.0f * x;
}

// The type of a field, of a parameter and of a result.
struct Scene
{
    Box<IShape> root;
/*CHECK:
    ^^^ cannot specialize generic with existential type
    ^^^ specializing 'Box' with an existential type is not allowed
*/
}

Box<IShape> after(Box<IShape> box)
/*CHECK:
^^^ cannot specialize generic with existential type
^^^ specializing 'Box' with an existential type is not allowed
                  ^^^ cannot specialize generic with existential type
                  ^^^ specializing 'Box' with an existential type is not allowed
*/
{
    return box;
}

// A base, and the type that an extension extends.
class Logger : IHandler<IShape>
//CHECK:       ^^^^^^^^ cannot specialize generic with existential type
//CHECK:       ^^^^^^^^ specializing 'IHandler' with an existential type is not allowed
{
    float handle(IShape value) { return value.area(); }
}

extension Box<IShape>
//CHECK:  ^^^ cannot specialize generic with existential type
//CHECK:  ^^^ specializing 'Box' with an existential type is not allowed
{
    int getTag() { return 0; }
}

void written(IShape shape, IShape shapes[2])
{
    // A generic function, a generic type, and a generic type alias.
    let a = pass<IShape>(shape);
//CHECK:    ^^^^ cannot specialize generic with existential type
//CHECK:    ^^^^ specializing 'pass' with an existential type is not allowed
    Box<IShape> b;
/*CHECK:
    ^^^ cannot specialize generic with existential type
    ^^^ specializing 'Box' with an existential type is not allowed
*/
    BoxOf<IShape> c;
/*CHECK:
    ^^^^^ cannot specialize generic with existential type
    ^^^^^ specializing 'BoxOf' with an existential type is not allowed
*/

    // The argument is an alias of the interface type, or the default of the parameter.
    let d = first<ShapeAlias>(shapes);
//CHECK:    ^^^^^ cannot specialize generic with existential type
//CHECK:    ^^^^^ specializing 'first' with an existential type is not allowed
    Defaulted<> e;
/*CHECK:
    ^^^^^^^^^ cannot specialize generic with existential type
    ^^^^^^^^^ specializing 'Defaulted' with an existential type is not allowed
*/

    // Only some of the arguments are written, and an argument is a pack.
    let f = pairArea<IShape>(shape, 1);
//CHECK:    ^^^^^^^^ cannot specialize generic with existential type
//CHECK:    ^^^^^^^^ specializing 'pairArea' with an existential type is not allowed
    let g = countAll<IShape, int>(shape, 1);
//CHECK:    ^^^^^^^^ cannot specialize generic with existential type
//CHECK:    ^^^^^^^^ specializing 'countAll' with an existential type is not allowed

    // A generic constraint that the interface satisfies changes nothing.
    let h = areaOf<IShape>(shape);
//CHECK:    ^^^^^^ cannot specialize generic with existential type
//CHECK:    ^^^^^^ specializing 'areaOf' with an existential type is not allowed
}

// The argument of a generic type is an alias of the interface type, and a generic type that is
// named without arguments takes the default of its parameter.
void aliasAndDefault(Box<ShapeAlias> box, Defaulted defaulted)
//CHECK:             ^^^ cannot specialize generic with existential type
//CHECK:             ^^^ specializing 'Box' with an existential type is not allowed
//CHECK:                                  ^^^^^^^^^ cannot specialize generic with existential type
//CHECK:                                  ^^^^^^^^^ specializing 'Defaulted' with an existential type is not allowed
{
    Defaulted local;
/*CHECK:
    ^^^^^^^^^ cannot specialize generic with existential type
    ^^^^^^^^^ specializing 'Defaulted' with an existential type is not allowed
*/
}

// The arguments of an array type and of an `Optional` give the interface type to `T`.
void inferred(IShape shapes[2], Optional<IShape> maybeShape)
{
    let a = first(shapes);
//CHECK:         ^ cannot specialize generic with existential type
//CHECK:         ^ specializing 'first' with an existential type is not allowed
    let b = unwrap(maybeShape);
//CHECK:          ^ cannot specialize generic with existential type
//CHECK:          ^ specializing 'unwrap' with an existential type is not allowed

    // A higher-order call infers the arguments of the function that it differentiates.
    let c = fwd_diff(firstScaled)(shapes, diffPair(1.0f, 1.0f));
//CHECK:                         ^ cannot specialize generic with existential type
//CHECK:                         ^ specializing 'firstScaled' with an existential type is not allowed
}

// The uses in the function below are valid.
void accepted(IShape shape, Circle circle, IShape shapes[2], Circle circles[2])
{
    // Types of the core module.
    Optional<IShape> maybeShape = Optional<IShape>(shape);
    Tuple<IShape, int> tuple = Tuple<IShape, int>(shape, 1);
    bool isAbsent = maybeShape == none;
    int count = shapes.getCount();

    // Type arguments that contain the interface type.
    Box<Optional<IShape>> a = { maybeShape, 1 };
    Box<IShape[2]> b = { shapes, 2 };
    let c = pass(maybeShape);
    let d = pass(shapes);

    // A class as the type argument.
    Box<Circle> e = { circle, 3 };
    let f = pass(circle);
    let g = areaOf(circle);
    let h = fwd_diff(firstScaled)(circles, diffPair(1.0f, 1.0f));
}
