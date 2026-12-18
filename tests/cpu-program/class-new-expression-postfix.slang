//TEST:EXECUTABLE:

// A `new` expression ends at its argument list, so the postfix operators that follow it apply to
// the new object, and a statement can start with `new`.

// A class whose constructor prints its `id`, so the output shows which objects were constructed
// and in which order.
class Guard
{
    int id;
    int values[3];

    // Store `i` and three multiples of it, and print the construction trace.
    __init(int i)
    {
        id = i;
        values[0] = i;
        values[1] = i * 10;
        values[2] = i * 100;
        printf("init %d\n", id);
    }

    void hello() { printf("hello %d\n", id); }
    int getId() { return id; }
    Guard next() { return new Guard(id + 1); }

    __subscript(int index) -> int
    {
        get { return values[index]; }
    }
}

// A class nested in a generic type, so the callee of `new` contains a generic application.
struct Pool<T>
{
    class Slot
    {
        T value;
        __init(T v) { value = v; }
        T get() { return value; }
        void hello() { printf("hello slot\n"); }
    }
}

// A class nested in a type, so the callee of `new` is a member expression.
struct Outer
{
    class Inner
    {
        int value;
        __init(int v) { value = v; }
        int get() { return value; }
        void hello() { printf("hello inner %d\n", value); }
    }
}

// A class in a namespace, so the callee of `new` is a `::`-qualified name.
namespace shapes
{
    class Circle
    {
        int radius;
        __init(int r) { radius = r; }
        int get() { return radius; }
        void hello() { printf("hello circle %d\n", radius); }
    }
}

// A class without a constructor, for a `new` expression that has no argument list.
class Empty
{
    int value = 31;
}

// A class with a method that returns a `new` expression, and a method that starts a statement
// with one.
class Factory
{
    int first;
    __init(int f) { first = f; }
    static Factory make(int f) { return new Factory(f); }
    void run() { new Guard(first).hello(); }
}

// A lambda that initializes a global variable. The parser reads its body together with the
// declaration, before any name can be looked up.
static let greet = (int id) => {
    new Guard(id).hello();
    return new Guard(id + 1).getId();
};

export __extern_cpp int main()
{
    // A statement that starts with `new`.
    new Guard(1);
    new Guard(2).hello();
    new Guard(3).next().hello();
    new Pool<int>.Slot(5).hello();
    new Outer.Inner(6).hello();
    new shapes::Circle(7).hello();
    new Empty();
    new Empty;

    if (true)
        new Guard(8).hello();

    for (new Guard(9).hello(); false;)
    {
    }

    // The body of a method, or a body that the parser reads together with the declaration that
    // contains it, does not change such a statement.
    Factory.make(26).run();
    printf("lambda=%d\n", greet(27));

    // The postfix operators after the argument list apply to the new object.
    let method = new Guard(10).getId();
    printf("method=%d\n", method);

    let field = new Guard(11).id;
    printf("field=%d\n", field);

    let element = new Guard(12).values[1];
    printf("element=%d\n", element);

    let subscript = new Guard(13)[2];
    printf("subscript=%d\n", subscript);

    let chained = new Guard(14).next().next().getId();
    printf("chained=%d\n", chained);

    let sum = new Guard(17).getId() + new Guard(18).id;
    printf("sum=%d\n", sum);

    let negated = -new Guard(23).id;
    printf("negated=%d\n", negated);

    let argument = new Guard(new Guard(24).getId() + 1).getId();
    printf("argument=%d\n", argument);

    // The type of the new object can be a generic application or a qualified name.
    let generic = new Pool<int>.Slot(19).get();
    printf("generic=%d\n", generic);

    let nested = new Outer.Inner(20).get();
    printf("nested=%d\n", nested);

    let scoped = new shapes::Circle(21).get();
    printf("scoped=%d\n", scoped);

    // The argument list is optional.
    let withoutArguments = new Empty;
    printf("withoutArguments=%d\n", withoutArguments.value);

    // A parenthesized `new` expression is unchanged.
    let parenthesized = (new Guard(22)).getId();
    printf("parenthesized=%d\n", parenthesized);

    return 0;
}
