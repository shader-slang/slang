//TEST:SIMPLE(diag=CHECK): -target host-cpp -stage compute -entry computeMain

// A class-only interface type cannot be a type argument of a generic that the program declares
// (`tests/diagnostics/class-only-interface-generic-argument.slang`), but a type that holds a
// value of one can, as `Slot` and `Optional<IShape>` here. The generic then holds a reference
// to an object wherever its type argument does. Semantic checking cannot require an initializer
// for `T value;`, because `T` may be `int`, so the rules for class references are applied to
// each specialization (`checkSpecializedClassReferenceInitialization`).
// `tests/diagnostics/class-reference-in-generic.slang` covers those rules for a type argument
// that is a class.

interface IShape : IClass
{
    float area();
}

class Circle : IShape
{
    float radius = 1.0f;
    float area() { return 3.0f * radius * radius; }
}

class Square : IShape
{
    float side = 2.0f;
    float area() { return side * side; }
}

// A type argument that holds a reference to an object of any class that conforms to `IShape`.
struct Slot
{
    IShape shape;
}

struct Box<T>
{
    T value;
    int count;
}

int countOf<T>(Box<T> box)
{
    return box.count;
}

// `box.value` is not assigned, which is an error when `T` is `Slot` and not when it is `int`.
int makeAndCount<T>(int count)
{
    Box<T> box;
    box.count = count;
    return countOf(box);
//CHECK:          ^ variable that holds a class reference is used before it is assigned
//CHECK:          ^ variable 'box.value' holds a class reference and is used before it is assigned
}

// A variable of type `T` is read before it is assigned.
T makeDefault<T>()
{
    T result;
    return result;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'result' holds a class reference and is used before it is assigned
*/
}

// An optional reference has no value either until it is assigned.
T makeUnassigned<T>()
{
    T result;
    return result;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'result' holds a class reference and is used before it is assigned
*/
}

// `{}` has no value to give to the reference that `Slot` holds.
T makeEmpty<T>()
{
    T result = {};
/*CHECK:
               ^ a value that holds a class reference cannot be default-initialized
               ^ a value of type 'Slot' is default-initialized here, but it holds a class reference
*/
    return result;
}

// Every part of `box` is assigned, so the function is accepted for every type argument.
int countAssigned<T>(T value)
{
    Box<T> box;
    box.value = value;
    box.count = 2;
    return countOf(box);
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Slot circle = Slot(new Circle());
    Slot square = Slot(new Square());
    outputBuffer[0] = makeAndCount<Slot>(1) + makeAndCount<int>(1);
//CHECK:                                ^ see call to 'makeAndCount'
    Slot made = makeDefault<Slot>();
//CHECK:                         ^ see call to 'makeDefault'
    int number = makeDefault<int>();
    Optional<IShape> unassigned = makeUnassigned<Optional<IShape>>();
//CHECK:                                                          ^ see call to 'makeUnassigned'
    Slot empty = makeEmpty<Slot>();
//CHECK:                        ^ see call to 'makeEmpty'

    // The default value of an optional reference is `none`.
    Optional<IShape> absent = makeEmpty<Optional<IShape>>();
    outputBuffer[1] = countAssigned(circle) + countAssigned(square) + countAssigned(number);
}
