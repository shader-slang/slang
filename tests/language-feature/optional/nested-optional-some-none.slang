//TEST:INTERPRET(filecheck=CHECK):

// An `Optional<Optional<T>>` has three kinds of values: `none`, `some(none)` and `some(some(x))`.
// Every case below produces each of them and prints which one it reads back.
// `tests/cpu-program/nested-optional-reference.slang` covers value types that have a null value
// of their own.

// The interface value type of the optionals of an interface below.
interface IShape
{
    int area();
}

// A shape whose area is the square of `side`.
struct Square : IShape
{
    int side;
    int area() { return side * side; }
}

// Prints which of `none`, `some(none)` and `some(some(value))` `outer` holds.
void printInt(Optional<Optional<int>> outer)
{
    if (let inner = outer)
    {
        if (let value = inner)
            printf("some(some(%d))\n", value);
        else
            printf("some(none)\n");
    }
    else
    {
        printf("none\n");
    }
}

// Prints which of `none`, `some(none)` and `some(some(area))` `outer` holds, where `area` is the
// area of the shape.
void printShape(Optional<Optional<IShape>> outer)
{
    if (let inner = outer)
    {
        if (let shape = inner)
            printf("some(some(%d))\n", shape.area());
        else
            printf("some(none)\n");
    }
    else
    {
        printf("none\n");
    }
}

// A value type that converts from an `int` and also from an `Optional<int>`.
struct Boxed
{
    int value;

    __implicit_conversion(100)
    __init(int x) { value = x; }

    __implicit_conversion(100)
    __init(Optional<int> x) { value = -1; }
}

// Prints `none`, or `some(value)` with the `value` of the `Boxed` that `boxed` holds.
void printBoxed(Optional<Boxed> boxed)
{
    if (let b = boxed)
        printf("some(%d)\n", b.value);
    else
        printf("none\n");
}

// Returns `none`, `some(none)` or `some(some(7))` for a `kind` of 0, 1 or 2. Returning `inner`
// converts an `Optional<int>` to an `Optional<Optional<int>>`, which wraps it.
[noinline]
Optional<Optional<int>> makeInt(int kind)
{
    if (kind == 0)
        return none;
    Optional<int> inner = none;
    if (kind == 2)
        inner = 7;
    return inner;
}

// Returns `none`, `some(none)` or `some(some(shape))` for a `kind` of 0, 1 or 2, where the area
// of `shape` is 9.
[noinline]
Optional<Optional<IShape>> makeShape(int kind)
{
    if (kind == 0)
        return none;
    Optional<IShape> inner = none;
    if (kind == 2)
    {
        IShape shape = Square(3);
        inner = shape;
    }
    return inner;
}

// Generic code wraps a `T` the same way when `T` is an optional.
[noinline]
Optional<T> wrap<T>(T value)
{
    return value;
}

// Returns whether `N > 0`, whatever `value` is. The branch on `N` folds when the function is
// specialized, which leaves the `hasValue` of an optional that was just made from `value`.
[noinline]
bool wrappedHasValue<T, let N : int>(T value)
{
    Optional<T> wrapped = none;
    if (N > 0)
        wrapped = value;
    return wrapped.hasValue;
}

void main()
{
    // CHECK: none
    // CHECK-NEXT: some(none)
    // CHECK-NEXT: some(some(7))
    for (int kind = 0; kind < 3; kind++)
        printInt(makeInt(kind));

    // CHECK-NEXT: none
    // CHECK-NEXT: some(none)
    // CHECK-NEXT: some(some(9))
    for (int kind = 0; kind < 3; kind++)
        printShape(makeShape(kind));

    Optional<int> noInt = none;
    Optional<int> someInt = 5;
    Optional<IShape> noShape = none;

    // CHECK-NEXT: some(none)
    printInt(noInt);
    // CHECK-NEXT: some(none)
    printInt(Optional<Optional<int>>(noInt));
    // CHECK-NEXT: some(none)
    printInt(wrap(noInt));
    // CHECK-NEXT: some(some(5))
    printInt(wrap(someInt));
    // CHECK-NEXT: some(none)
    printShape(wrap(noShape));

    // An `Optional<int>` is not a value of type `Boxed`, so it converts to an `Optional<Boxed>`
    // by converting the `int` that it holds, although `Boxed` converts from an `Optional<int>`
    // as well.
    // CHECK-NEXT: some(5)
    printBoxed(someInt);
    // CHECK-NEXT: none
    printBoxed(noInt);

    // CHECK-NEXT: folded: 1 1 0
    printf(
        "folded: %d %d %d\n",
        int(wrappedHasValue<Optional<int>, 1>(noInt)),
        int(wrappedHasValue<Optional<int>, 1>(someInt)),
        int(wrappedHasValue<Optional<int>, 0>(someInt)));

    // The nested optional stores a flag of its own after the inner optional.
    // CHECK-NEXT: sizes: 8 12
    printf("sizes: %d %d\n", int(sizeof(Optional<int>)), int(sizeof(Optional<Optional<int>>)));
}
