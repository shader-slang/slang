//TEST:SIMPLE(diag=CHECK): -target host-cpp -stage compute -entry computeMain

// A generic holds a reference to an object wherever one of its type arguments is a class-only
// interface type, as it does where the argument is a class. Semantic checking cannot require an
// initializer for `T value;`, because `T` may be `int`, so the rules for class references are
// applied to each specialization (`checkSpecializedClassReferenceInitialization`).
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

struct Box<T>
{
    T value;
    int count;
}

int countOf<T>(Box<T> box)
{
    return box.count;
}

// `box.value` is not assigned, which is an error when `T` is `IShape` and not when it is `int`.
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
    IShape circle = new Circle();
    IShape square = new Square();
    outputBuffer[0] = makeAndCount<IShape>(1) + makeAndCount<int>(1);
//CHECK:                                  ^ see call to 'makeAndCount'
    IShape made = makeDefault<IShape>();
//CHECK:                             ^ see call to 'makeDefault'
    int number = makeDefault<int>();
    outputBuffer[1] = countAssigned(circle) + countAssigned(square) + countAssigned(number);
}
