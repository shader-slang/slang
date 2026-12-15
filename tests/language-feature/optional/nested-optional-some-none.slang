//TEST:INTERPRET(filecheck=CHECK):

// An `Optional<Optional<T>>` has three kinds of values: `none`, `some(none)` and `some(some(x))`.
// Every case below produces each of them and prints which one it reads back.
// `tests/cpu-program/nested-optional-reference.slang` covers value types that have a null value
// of their own.

interface IShape
{
    int area();
}

struct Square : IShape
{
    int side;
    int area() { return side * side; }
}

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

// Converting an `Optional<int>` to an `Optional<Optional<int>>` wraps it.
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

// The branch on `N` folds when the function is specialized, which leaves the
// `hasValue` of an optional that was just made from `value`.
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

    // An explicit conversion that also converts the value type wraps the optional as well.
    let widened = Optional<Optional<float>>(noInt);
    // CHECK-NEXT: widened: 1
    printf("widened: %d\n", int(widened.hasValue));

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
