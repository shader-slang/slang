//TEST:EXECUTABLE:

// Checks that a call through an interface-typed variable dispatches on the value that the
// variable holds at the call, when the function writes the variable after it first used it:
// through an `out` or `inout` argument, through a pointer to the variable, or through a write
// that a loop, a `defer` statement or the pattern of an `expand` runs before a use that comes
// earlier in the source.
//
// The compiler opens a `var` in place, without a temporary, while the variable is known to
// hold the value that its declaration gave it, so that `obj.Element x = obj.get();
// obj.set(x);` agree on one type `obj.Element` (#10004). The last tests check that the type
// stays the one of that first value, and that a variable that a loop body declares is still
// opened in place.

interface IShape
{
    int id();
}

struct Circle : IShape
{
    int id() { return 1; }
}

struct Square : IShape
{
    int side;
    int area;
    int id() { return 2; }
}

[noinline]
IShape pick(int k)
{
    if (k == 1)
        return Circle();
    Square square;
    square.side = 3;
    square.area = 9;
    return square;
}

[noinline]
void fill(int k, out IShape shape)
{
    shape = pick(k);
}

[noinline]
void exchange(int k, inout IShape shape)
{
    shape = pick(k);
}

void testOutArgument()
{
    IShape shape;
    fill(1, shape);
    printf("out: %d", shape.id());
    fill(2, shape);
    printf(" %d\n", shape.id());
}

void testOutArgumentAfterInitializer()
{
    IShape shape = pick(1);
    printf("out after initializer: %d", shape.id());
    fill(2, shape);
    printf(" %d\n", shape.id());
}

void testInOutArgument()
{
    IShape shape = pick(1);
    printf("inout: %d", shape.id());
    exchange(2, shape);
    printf(" %d\n", shape.id());
}

void testParenthesizedArgument()
{
    IShape shape = pick(1);
    printf("parenthesized: %d", shape.id());
    fill(2, (shape));
    printf(" %d\n", shape.id());
}

// The assignment through the pointer changes `shape`.
void testAddressTaken()
{
    IShape shape = pick(1);
    printf("address taken: %d", shape.id());
    IShape* pointer = __getAddress(shape);
    *pointer = pick(2);
    printf(" %d\n", shape.id());
}

// The second iteration runs `shape.id()` after the assignment that follows it in the source.
void testAssignmentInLoop()
{
    IShape shape = pick(1);
    printf("loop: %d", shape.id());
    for (int i = 0; i < 2; i++)
    {
        printf(" %d", shape.id());
        shape = pick(2);
    }
    printf("\n");
}

// A loop runs its condition again after the body has assigned the variable.
void testWhileCondition()
{
    IShape shape = pick(1);
    printf("while condition: %d", shape.id());
    int steps = 0;
    while (shape.id() == 1 && steps < 4)
    {
        shape = pick(2);
        steps++;
        printf(" step");
    }
    printf("\n");
}

void testForConditionAndSideEffect()
{
    IShape shape = pick(1);
    printf("for condition and side effect: %d", shape.id());
    for (int i = 0; shape.id() == 1 && i < 4; printf(" %d", shape.id()))
    {
        shape = pick(2);
        i++;
    }
    printf("\n");
}

void testDoWhile()
{
    IShape shape = pick(1);
    printf("do-while: %d", shape.id());
    int i = 0;
    do
    {
        printf(" %d", shape.id());
        shape = pick(2);
        i++;
    } while (shape.id() == 2 && i < 2);
    printf("\n");
}

// The body of the `defer` statement runs after the assignment.
void testDefer()
{
    IShape shape = pick(1);
    printf("defer: %d", shape.id());
    {
        defer { printf(" %d\n", shape.id()); }
        shape = pick(2);
    }
}

void testCompileTimeLoop()
{
    IShape shape = pick(1);
    printf("compile-time loop: %d", shape.id());
    $for (i in Range(0, 2))
    {
        printf(" %d", shape.id());
        shape = pick(2);
    }
    printf("\n");
}

// Every iteration of a compile-time loop declares a `shape` of its own.
void testVariableInCompileTimeLoop()
{
    printf("variable in compile-time loop:");
    $for (i in Range(1, 3))
    {
        let shape = pick(i);
        printf(" %d", shape.id());
    }
    printf("\n");
}

[noinline]
void printAndReplace<T>(T value, int id, inout IShape shape)
{
    printf(" %d", id);
    shape = pick(2);
}

// The pattern runs once for each element of `values`, and the call for the first element
// replaces `shape` before the second element evaluates `shape.id()`.
void testExpand<each T>(expand each T values)
{
    IShape shape = pick(1);
    printf("expand:");
    expand printAndReplace(each values, shape.id(), shape);
    printf("\n");
}

// The first use in the source is in a branch that does not run when `k` is 1, so the later
// uses cannot rely on anything that the branch computed.
void testFirstUseInBranch(int k)
{
    IShape shape = pick(k);
    printf("first use in branch:");
    if (k == 2)
        printf(" %d", shape.id());
    printf(" %d", shape.id());
    fill(3 - k, shape);
    printf(" %d\n", shape.id());
}

// A `static` variable keeps the value that an earlier call assigned, so it does not hold its
// initial value when the function runs again.
[noinline]
void useStaticVariable(int k)
{
    static IShape held = pick(1);
    if (k == 1)
        printf(" %d", held.id());
    printf(" %d", held.id());
    held = pick(2);
}

void testStaticVariable()
{
    printf("static variable:");
    useStaticVariable(1);
    useStaticVariable(2);
    printf("\n");
}

namespace Registry
{
    static IShape held;

    void test()
    {
        printf("namespace variable: %d", held.id());
        replace(2);
        printf(" %d\n", held.id());
    }

    [noinline]
    void replace(int k)
    {
        held = pick(k);
    }
}

interface IAccumulator
{
    [mutating]
    void add(int value);
    int total();
}

struct Sum : IAccumulator
{
    int sum;
    [mutating]
    void add(int value) { sum += value; }
    int total() { return sum; }
}

[noinline]
IAccumulator makeSum()
{
    Sum result;
    result.sum = 0;
    return result;
}

// A `[mutating]` method that a loop calls on a variable from outside the loop changes that
// variable, not a copy of it.
void testMutatingCallInLoop()
{
    IAccumulator accumulator = makeSum();
    for (int i = 1; i <= 3; i++)
        accumulator.add(i);
    printf("mutating call in loop: %d\n", accumulator.total());
}

interface IValue
{
    float asFloat();
}

struct IntValue : IValue
{
    int value;
    float asFloat() { return float(value); }
}

struct FloatValue : IValue
{
    float value;
    float padding;
    float asFloat() { return value; }
}

interface IContainer
{
    associatedtype Element : IValue;
    Element get();
    [mutating]
    void set(Element element);
}

struct IntContainer : IContainer
{
    typealias Element = IntValue;
    IntValue stored;
    IntValue get() { return stored; }
    [mutating]
    void set(IntValue element) { stored.value = element.value + 1; }
}

struct FloatContainer : IContainer
{
    typealias Element = FloatValue;
    FloatValue stored;
    FloatValue get() { return stored; }
    [mutating]
    void set(FloatValue element) { stored.value = element.value + 0.5; }
}

[noinline]
IContainer makeContainer(int k)
{
    if (k == 1)
    {
        IntContainer result;
        result.stored.value = 7;
        return result;
    }
    FloatContainer result;
    result.stored.value = 2.5;
    result.stored.padding = 0;
    return result;
}

[noinline]
float show<T : IValue>(T value)
{
    return value.asFloat();
}

// `x` keeps the type `container.Element` of the first container after `container` is assigned
// a container with another element type.
void testAssociatedTypeAfterAssignment()
{
    IContainer container = makeContainer(1);
    var x = container.get();
    container = makeContainer(2);
    var y = container.get();
    printf("associated type after assignment: %.1f %.1f\n", show(x), show(y));
}

// A variable that the body of a loop declares holds its first value until the body assigns it.
void testAssociatedTypeInLoop()
{
    printf("associated type in loop:");
    for (int k = 1; k <= 2; k++)
    {
        IContainer container = makeContainer(k);
        container.Element x = container.get();
        container.set(x);
        printf(" %.1f", show(container.get()));
    }
    printf("\n");
}

export __extern_cpp int main()
{
    testOutArgument();
    testOutArgumentAfterInitializer();
    testInOutArgument();
    testParenthesizedArgument();
    testAddressTaken();
    testAssignmentInLoop();
    testWhileCondition();
    testForConditionAndSideEffect();
    testDoWhile();
    testDefer();
    testCompileTimeLoop();
    testVariableInCompileTimeLoop();
    testExpand(1, 2.0f);
    testFirstUseInBranch(1);
    testFirstUseInBranch(2);
    testStaticVariable();
    Registry.replace(1);
    Registry.test();
    testMutatingCallInLoop();
    testAssociatedTypeAfterAssignment();
    testAssociatedTypeInLoop();
    return 0;
}
