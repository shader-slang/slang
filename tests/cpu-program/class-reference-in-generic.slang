//TEST:EXECUTABLE(targets=cpu+llvm):

// A generic holds a class reference wherever one of its type arguments is a class, so the rules
// for class references are checked again on the specialized code
// (`checkSpecializedClassReferenceInitialization`). Every generic here assigns each class
// reference before it reads it, so the file compiles and runs when its type parameters are
// classes; `tests/diagnostics/class-reference-in-generic.slang` covers the rejected forms.

interface IValue
{
    int get();
}

class Counter : IValue
{
    int value;
    __init(int v) { value = v; }
    int get() { return value; }
}

// A class with a default constructor can be created through an interface requirement.
interface IMakeable : IValue
{
    __init();
}

class Fresh : IMakeable
{
    int value;
    __init() { value = 6; }
    int get() { return value; }
}

struct Box<T : IValue>
{
    T item;
    int count;
}

struct Holder<T : IValue>
{
    T item;

    [mutating]
    void replace(T value) { item = value; }
}

// A struct constructor assigns the fields that hold a class reference one at a time.
struct Pair<T : IValue>
{
    T first;
    T second;
    __init(T a, T b)
    {
        first = a;
        second = b;
    }
}

// A class constructor assigns a field of a type parameter and an array of them, and the
// initializer of `spare` runs before the body.
__generic<T : IValue>
class Node
{
    T item;
    T both[2];
    Optional<T> spare = none;
    __init(T value)
    {
        item = value;
        both = { value, value };
    }
}

interface IFactory
{
    associatedtype Product : IValue;
    Product make(int value);
}

struct CounterFactory : IFactory
{
    typealias Product = Counter;
    Counter make(int value) { return new Counter(value); }
}

// A variable of a type parameter is assigned on every path before it is read.
T pick<T : IValue>(bool first, T a, T b)
{
    T result;
    if (first)
        result = a;
    else
        result = b;
    return result;
}

T last<T : IValue>(T items[3])
{
    T result = items[0];
    for (int i = 1; i < 3; i++)
        result = items[i];
    return result;
}

// An `out` parameter of a type parameter is assigned before the function returns, here by
// passing it on to another `out` parameter.
void fill<T : IValue>(out T result, T value)
{
    result = value;
}

void fillThrough<T : IValue>(out T result, T value)
{
    fill(result, value);
}

// A struct is assigned one field at a time.
Box<T> makeBox<T : IValue>(T value)
{
    Box<T> box;
    box.item = value;
    box.count = 1;
    return box;
}

// An array is assigned as a whole, after which its elements can be replaced.
T[2] makeArray<T : IValue>(T a, T b)
{
    T result[2] = { a, a };
    result[1] = b;
    return result;
}

// A variable declared in a loop is assigned in every iteration.
int sumBoxes<T : IValue>(T value, int count)
{
    int sum = 0;
    for (int i = 0; i < count; i++)
    {
        Box<T> box;
        box.item = value;
        box.count = i;
        sum += box.item.get() + box.count;
    }
    return sum;
}

int replaceItem<T : IValue>(T a, T b)
{
    Holder<T> holder = Holder<T>(a);
    holder.replace(b);
    return holder.item.get();
}

// An optional reference of a type parameter starts as `none`.
int countPresent<T : IValue>(T value)
{
    Optional<T> absent;
    Optional<T> present = value;
    return (absent.hasValue ? 1 : 0) + (present.hasValue ? 1 : 0);
}

int viaTuple<T : IValue>(T value)
{
    Tuple<T, int> tuple = makeTuple(value, 2);
    return tuple._0.get() * tuple._1;
}

int viaFactory<F : IFactory>(F factory)
{
    F.Product product = factory.make(5);
    return product.get();
}

// `{}` and `T()` call the constructor that the interface requires, which creates an object.
int makeFresh<T : IMakeable>()
{
    T fromList = {};
    T fromCall = T();
    return fromList.get() + fromCall.get();
}

export __extern_cpp int main()
{
    let one = new Counter(1);
    let two = new Counter(2);

    printf("variable: %d %d\n", pick<Counter>(true, one, two).get(), pick<Counter>(false, one, two).get());

    Counter items[3] = { one, two, new Counter(3) };
    printf("loop: %d\n", last<Counter>(items).get());

    Counter filled = one;
    fillThrough<Counter>(filled, two);
    printf("out parameter: %d\n", filled.get());

    let box = makeBox<Counter>(two);
    printf("struct by field: %d %d\n", box.item.get(), box.count);

    let pair = Pair<Counter>(one, two);
    printf("struct constructor: %d %d\n", pair.first.get(), pair.second.get());

    let node = new Node<Counter>(two);
    printf(
        "class constructor: %d %d %d\n",
        node.item.get(),
        node.both[1].get(),
        node.spare.hasValue ? 1 : 0);

    let array = makeArray<Counter>(one, two);
    printf("array: %d %d\n", array[0].get(), array[1].get());

    printf("variable in loop: %d\n", sumBoxes<Counter>(two, 3));
    printf("mutating method: %d\n", replaceItem<Counter>(one, two));
    printf("optional: %d\n", countPresent<Counter>(one));
    printf("tuple: %d\n", viaTuple<Counter>(two));

    CounterFactory factory;
    printf("associated type: %d\n", viaFactory(factory));
    printf("required constructor: %d\n", makeFresh<Fresh>());
    return 0;
}
