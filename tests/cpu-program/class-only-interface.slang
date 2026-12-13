//TEST:EXECUTABLE:

// Checks class-only interfaces: interfaces that inherit from `IClass`, which only classes can
// implement. A value of such an interface type is a reference to an object, and a call through
// it runs the method of the class that the object was created from. Each case prints what it
// computes, and `main` prints the number of objects that are still alive after every case,
// which must be zero.

int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

//
// Dynamic dispatch, and values that share one object.
//

interface IShape : IClass
{
    float area();
    void scale(float factor);
}

// An interface that inherits from a class-only interface is class-only as well.
interface IPolygon : IShape
{
    int sides();
}

class Circle : IShape
{
    float radius;
    __init(float r) { radius = r; }
    float area() { return 3.0f * radius * radius; }
    void scale(float factor) { radius *= factor; }
}

class Rect : IPolygon
{
    float width;
    float height;
    __init(float w, float h) { width = w; height = h; }
    float area() { return width * height; }
    void scale(float factor) { width *= factor; height *= factor; }
    int sides() { return 4; }
}

// A class that lists `IClass` among its bases is accepted, and the entry has no effect.
class Triangle : IClass, IPolygon
{
    float base;
    float height;
    __init(float b, float h) { base = b; height = h; }
    float area() { return 0.5f * base * height; }
    void scale(float factor) { base *= factor; height *= factor; }
    int sides() { return 3; }
}

[noinline]
float totalArea(IShape shapes[3])
{
    return shapes[0].area() + shapes[1].area() + shapes[2].area();
}

[noinline]
void testDispatch()
{
    let circle = new Circle(1.0f);
    IShape shapes[3] = { circle, new Rect(2.0f, 3.0f), new Triangle(2.0f, 4.0f) };

    // `first`, `shapes[0]` and `circle` refer to one object.
    let first = shapes[0];
    first.scale(2.0f);
    printf("total area %.1f, radius %.1f\n", totalArea(shapes), circle.radius);

    // Assigning a value of the interface type copies the reference, not the object.
    IShape a = shapes[1];
    IShape b = a;
    b.scale(2.0f);
    printf("area through both references %.1f %.1f\n", a.area(), b.area());
}

//
// Conversions, `is` and `as`.
//

[noinline]
void describe(IShape shape)
{
    if (shape is Circle)
        printf("a circle");
    if (let rect = shape as Rect)
        printf("a rect %.1f x %.1f", rect.width, rect.height);
    if (let triangle = shape as Triangle)
        printf("a triangle with base %.1f", triangle.base);
    printf(", area %.1f\n", shape.area());
}

// A variable of type `IClass` can refer to an object of any class.
class Unrelated
{
    int value;
    __init(int v) { value = v; }
}

[noinline]
void describeObject(IClass object)
{
    if (let circle = object as Circle)
        printf("object is a circle of radius %.1f\n", circle.radius);
    else if (object is Unrelated)
        printf("object is unrelated to shapes\n");
    else
        printf("object is something else\n");
}

// A value of a derived class-only interface converts to the interface it inherits from.
[noinline]
float areaPerSide(IPolygon polygon)
{
    IShape shape = polygon;
    return shape.area() / float(polygon.sides());
}

// The class that `as` converts to can be a type parameter, and so can the type of its operand.
[noinline]
Optional<T> tryCast<T : IShape>(IShape shape)
{
    return shape as T;
}

[noinline]
float widthOrZero<T : IShape>(T shape)
{
    if (let rect = shape as Rect)
        return rect.width;
    return 0.0f;
}

[noinline]
void testConversions()
{
    describe(new Circle(1.0f));
    describe(new Rect(2.0f, 3.0f));
    describe(new Triangle(2.0f, 4.0f));
    describeObject(new Circle(5.0f));
    describeObject(new Unrelated(1));
    describeObject(new Rect(1.0f, 1.0f));
    printf("area per side %.1f %.1f\n",
        areaPerSide(new Rect(2.0f, 4.0f)),
        areaPerSide(new Triangle(3.0f, 4.0f)));

    let rect = new Rect(7.0f, 1.0f);
    printf("cast to a type parameter %d %d, from a type parameter %.1f %.1f\n",
        int(tryCast<Rect>(rect).hasValue),
        int(tryCast<Circle>(rect).hasValue),
        widthOrZero(rect),
        widthOrZero(new Circle(1.0f)));
}

//
// The members that a class-only interface can declare, and their receivers.
//

// An ordinary interface that a class-only interface inherits from.
interface INamed
{
    int nameCode();
}

interface IStack : IClass, INamed
{
    void push(int value);
    int pop();
    property int size { get; }
    __subscript(int index) -> int { get; set; }
    static int capacity();

    // A method with a default implementation.
    int top()
    {
        return this[size - 1];
    }
}

class SmallStack : IStack
{
    int data[4];
    int count;
    __init() { count = 0; data = { 0, 0, 0, 0 }; }
    void push(int value) { data[count] = value; count++; }
    int pop() { count--; return data[count]; }
    property int size { get { return count; } }
    __subscript(int index) -> int
    {
        get { return data[index]; }
        set { data[index] = newValue; }
    }
    static int capacity() { return 4; }
    int nameCode() { return 1; }
}

// A class of a different size, which stores ten times what is pushed.
class ScalingStack : IStack
{
    int data[8];
    int count;
    __init() { count = 0; data = { 0, 0, 0, 0, 0, 0, 0, 0 }; }
    void push(int value) { data[count] = value * 10; count++; }
    int pop() { count--; return data[count]; }
    property int size { get { return count; } }
    __subscript(int index) -> int
    {
        get { return data[index]; }
        set { data[index] = newValue; }
    }
    static int capacity() { return 8; }
    int nameCode() { return 2; }
    override int top() { return -1; }
}

[noinline]
IStack makeStack(int kind)
{
    if (kind == 0)
        return new SmallStack();
    return new ScalingStack();
}

// The parameter is an immutable reference, and the calls through it change the object.
[noinline]
void fill(IStack stack)
{
    let s = stack;
    s.push(1);
    s.push(2);
    s[0] = 7;
}

[noinline]
int capacityOf<T : IStack>(T stack)
{
    return T.capacity();
}

[noinline]
void testMembers()
{
    for (int kind = 0; kind < 2; kind++)
    {
        let stack = makeStack(kind);
        fill(stack);
        printf("size %d, top %d, first %d, name %d", stack.size, stack.top(), stack[0], stack.nameCode());
        printf(", popped %d\n", stack.pop());
    }
    printf("capacity %d %d\n", capacityOf(new SmallStack()), capacityOf(new ScalingStack()));
}

//
// Where a value of a class-only interface type can be stored, and what keeps an object alive.
//

interface ICounter : IClass
{
    void increment();
    property int count { get; set; }
}

class Counter : ICounter
{
    int value;
    __init(int v) { value = v; }
    void increment() { value++; }
    property int count
    {
        get { return value; }
        set { value = newValue; }
    }
    __deinit { printf("  destroy Counter %d\n", value); }
}

class DoubleCounter : ICounter
{
    int value;
    __init(int v) { value = v; }
    void increment() { value += 2; }
    property int count
    {
        get { return value; }
        set { value = newValue * 2; }
    }
    __deinit { printf("  destroy DoubleCounter %d\n", value); }
}

[noinline]
ICounter makeCounter(int kind, int value)
{
    if (kind == 0)
        return new Counter(value);
    return new DoubleCounter(value);
}

struct Slot
{
    ICounter counter;
    int tag;
}

// A class whose fields have the interface type that the class itself implements.
class CounterPair : ICounter
{
    ICounter first;
    Optional<ICounter> second;
    int increments;
    __init(ICounter f) { first = f; second = none; increments = 0; }
    void increment() { increments++; }
    property int count
    {
        get { return increments; }
        set { increments = newValue; }
    }

    // A deinitializer can call through a field of the interface type.
    __deinit { printf("  destroy CounterPair, first %d\n", first.count); }
}

[noinline]
int sumOfPair(CounterPair pair)
{
    int result = pair.first.count;
    if (let s = pair.second)
        result += s.count;
    return result;
}

static Optional<ICounter> gCounter = none;

[noinline]
void replaceCounter(inout ICounter counter, int value)
{
    counter = makeCounter(1, value);
}

[noinline]
void produceCounter(out ICounter counter, int value)
{
    counter = makeCounter(0, value);
}

[noinline]
int sumCounts(ICounter counters[3])
{
    int total = 0;
    for (int i = 0; i < 3; i++)
        total += counters[i].count;
    return total;
}

[noinline]
void testStorage()
{
    // A temporary keeps its object alive until the end of the full expression that creates it.
    printf("temporary %d\n", makeCounter(1, 5).count);

    // Local variables and function results.
    ICounter a = makeCounter(0, 1);
    ICounter b = makeCounter(1, 1);
    a.increment();
    b.increment();
    b.count = 5;
    printf("locals %d %d\n", a.count, b.count);

    // A field of a struct.
    Slot slot = { a, 7 };
    slot.counter.increment();
    printf("struct field %d %d\n", a.count, slot.tag);

    // An element of a tuple.
    let pair = makeTuple<ICounter, ICounter>(a, b);
    let second = pair._1;
    second.increment();
    printf("tuple element %d\n", b.count);

    // An element of an array.
    ICounter counters[3] = { a, b, makeCounter(0, 100) };
    printf("array elements %d\n", sumCounts(counters));

    // `inout` and `out` parameters.
    printf("replacing a counter\n");
    replaceCounter(a, 50);
    ICounter c;
    produceCounter(c, 60);
    printf("inout %d, out %d\n", a.count, c.count);

    // The fields of a class.
    let both = new CounterPair(a);
    both.second = Optional<ICounter>(c);
    both.first.increment();
    printf("class fields %d\n", sumOfPair(both));

    // A global variable.
    gCounter = Optional<ICounter>(both);
    if (let g = gCounter)
        g.increment();
    printf("global %d\n", both.count);
    printf("clearing the global\n");
    gCounter = none;
    printf("leaving the scope\n");
}

//
// `Optional` of a class-only interface type.
//

[noinline]
Optional<ICounter> pickCounter(int kind)
{
    if (kind == 0)
        return Optional<ICounter>(makeCounter(0, 10));
    if (kind == 1)
        return Optional<ICounter>(makeCounter(1, 20));
    return none;
}

[noinline]
void testOptional()
{
    for (int kind = 0; kind < 3; kind++)
    {
        let picked = pickCounter(kind);
        if (let counter = picked)
        {
            counter.increment();
            printf("picked %d\n", counter.count);
        }
        else
        {
            printf("picked none\n");
        }
    }
}

//
// Generics.
//

[noinline]
int incrementTwice<T : ICounter>(T counter)
{
    // The receiver is a reference, so the calls change the object that the caller passed.
    counter.increment();
    counter.increment();
    ICounter asInterface = counter;
    return asInterface.count;
}

[noinline]
int isCounter<T : IClass>(T object)
{
    IClass asObject = object;
    return (asObject is Counter) ? 1 : 0;
}

// An extension of a class can add a conformance to a class-only interface.
interface IResettable : IClass
{
    void reset();
}

extension Counter : IResettable
{
    void reset() { value = 0; }
}

[noinline]
void resetIt(IResettable resettable)
{
    resettable.reset();
}

[noinline]
void testGenerics()
{
    let counter = new Counter(1);
    let doubleCounter = new DoubleCounter(1);
    printf("generic %d %d\n", incrementTwice(counter), incrementTwice(doubleCounter));
    printf("counts after the calls %d %d\n", counter.value, doubleCounter.value);
    printf("is a counter %d %d\n", isCounter(counter), isCounter(doubleCounter));
    resetIt(counter);
    printf("after reset %d\n", counter.value);
}

//
// A class-only interface next to an ordinary interface and a COM interface.
//

// A class-only interface inherits the members of an ordinary interface with the receivers that
// the ordinary interface declares for them: `rename` takes the reference by `inout`.
interface IRenamable
{
    [mutating] void rename(int code);
    int nameCode();
}

interface ILabel : IClass, IRenamable
{
}

class Label : ILabel
{
    int code = 1;
    void rename(int c) { code = c; }
    int nameCode() { return code; }
}

class WideLabel : ILabel
{
    int code = 2;
    void rename(int c) { code = c * 100; }
    int nameCode() { return code; }
}

[noinline]
ILabel makeLabel(int kind)
{
    if (kind == 0)
        return new Label();
    return new WideLabel();
}

// A class can implement a COM interface and a class-only interface.
[COM("6F1D2A0B-3C4E-4D5F-8A9B-0C1D2E3F4A5C")]
interface IComValue
{
    int getValue();
}

interface IScaled : IClass
{
    int scaled(int factor);
}

class ScaledValue : IComValue, IScaled
{
    int value;
    __init(int v) { value = v; }
    int getValue() { return value; }
    int scaled(int factor) { return value * factor; }
}

class Unit : IScaled
{
    int scaled(int factor) { return factor; }
}

// A method of a COM interface, which is called through the virtual table of the object, can
// call through a class-only interface.
class LabelReader : IComValue
{
    ILabel label;
    __init(ILabel l) { label = l; }
    int getValue() { return label.nameCode(); }
}

[noinline]
int valueOf(IComValue value)
{
    return value.getValue();
}

// A function that code outside the program can call takes a reference to an object of any
// class that conforms to the interface.
export __extern_cpp int exportedNameCode(ILabel label)
{
    return label.nameCode();
}

// A class implements an ordinary interface as before.
interface IMeasured
{
    float measure();
}

class Ruler : IMeasured
{
    float length;
    __init(float l) { length = l; }
    float measure() { return length; }
}

[noinline]
float measureOrZero(int kind)
{
    Optional<IMeasured> measured = none;
    if (kind > 0)
        measured = Optional<IMeasured>(new Ruler(5.0f));
    if (let m = measured)
        return m.measure();
    return 0.0f;
}

[noinline]
int scaledByThree(IScaled scaled)
{
    return scaled.scaled(3);
}

[noinline]
void testOtherInterfaces()
{
    ILabel first = makeLabel(0);
    ILabel second = makeLabel(1);
    first.rename(7);
    second.rename(7);
    printf("renamed %d %d\n", first.nameCode(), second.nameCode());

    // The references of both interface types refer to one object.
    let both = new ScaledValue(5);
    IComValue asComValue = both;
    IScaled asScaled = both;
    printf("com and class-only %d %d %d\n",
        valueOf(asComValue),
        scaledByThree(asScaled),
        scaledByThree(new Unit()));

    IComValue reader = new LabelReader(second);
    printf("com method %d, exported function %d\n", valueOf(reader), exportedNameCode(first));
    printf("ordinary interface %.1f %.1f\n", measureOrZero(0), measureOrZero(1));
}

export __extern_cpp int main()
{
    printf("dispatch\n");
    testDispatch();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("conversions\n");
    testConversions();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("members\n");
    testMembers();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("storage\n");
    testStorage();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("optional\n");
    testOptional();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("generics\n");
    testGenerics();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("other interfaces\n");
    testOtherInterfaces();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
