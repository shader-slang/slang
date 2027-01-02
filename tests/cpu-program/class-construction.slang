//TEST:EXECUTABLE(targets=cpu+llvm):

// Every construction of a class goes through a constructor, which allocates the object and runs
// the field initializers before the constructor's own body. A class reference is never null, so
// it is initialized wherever it is declared; a reference that may be absent is an `Optional`.

// A class without an explicit constructor gets a synthesized default constructor.
class Counter
{
    int value = 3;
    int step = 2;
}

// An explicit constructor runs the field initializers before its body.
class Configured
{
    int base = 7;
    int scale;

    __init(int s) { scale = s * base; }
}

// A generic constructor runs the field initializers too, in a class and in a struct. The struct
// also has a synthesized member-wise constructor, so the test passes an argument that only the
// generic constructor accepts.
class Owner
{
    Counter child = new Counter();
    int extra = 5;
    __init<T>(T input) {}
}

struct GenericallyConstructed
{
    int base = 4;
    int scale;
    __init<T>(T input) { scale = 2; }
}

// A constructor initializes each class reference on every path.
class Pair
{
    Counter first = new Counter();
    Counter second;
    Optional<Counter> spare;

    __init(bool shareFirst)
    {
        if (shareFirst)
            second = first;
        else
            second = new Counter();
        spare = none;
    }
}

// An explicit default constructor lets a struct that holds a class reference be declared without
// an initializer.
struct Holder
{
    Counter counter;
    __init() { counter = new Counter(); }
}

void makeCounter(int value, out Counter counter)
{
    counter = new Counter();
    counter.value = value;
}

// An array of optional references is initialized explicitly, here by a field initializer.
class Slots
{
    Optional<Counter> slots[2] = { none, none };
}

int countFilled(Optional<Counter> slots[2])
{
    int filled = 0;
    for (int i = 0; i < 2; i++)
    {
        if (slots[i].hasValue)
            filled++;
    }
    return filled;
}

void findCounter(bool found, out Optional<Counter> result)
{
    if (found)
        result = new Counter();
    else
        result = none;
}

export __extern_cpp int main()
{
    var counter = new Counter();
    counter.value += counter.step;
    printf("synthesized default constructor: %d %d\n", counter.value, counter.step);

    // Each `new` creates a separate object.
    let other = new Counter();
    printf("separate object: %d\n", other.value);

    let configured = new Configured(5);
    printf("explicit constructor: %d %d\n", configured.base, configured.scale);

    var shared = new Pair(true);
    shared.first.value = 10;
    var separate = new Pair(false);
    separate.first.value = 10;
    printf("fields: %d %d\n", shared.second.value, separate.second.value);

    shared.spare = counter;
    int spareValue = 0;
    if (let spare = shared.spare)
        spareValue = spare.value;
    printf("optional field: %d %d\n", spareValue, separate.spare.hasValue ? 1 : 0);

    Holder holder;
    printf("default-constructed struct: %d\n", holder.counter.value);

    // A local is initialized at its declaration even when an `out` argument replaces it.
    Counter made = other;
    makeCounter(9, made);
    printf("out parameter: %d\n", made.value);

    // A single optional reference starts as `none`; an array of them starts as written.
    Optional<Counter> absent;
    Optional<Counter> pair[2] = { none, none };
    pair[1] = counter;
    let slots = new Slots();
    printf(
        "optional references: %d %d %d\n",
        absent.hasValue ? 1 : 0,
        countFilled(pair),
        countFilled(slots.slots));

    let owner = new Owner(1.0f);
    let generic = GenericallyConstructed(new Counter());
    printf(
        "generic constructor: %d %d %d\n",
        owner.child.value,
        owner.extra,
        generic.base * generic.scale);

    Optional<Counter> found = none;
    findCounter(true, found);
    Optional<Counter> missing = counter;
    findCounter(false, missing);
    printf("optional out parameter: %d %d\n", found.hasValue ? 1 : 0, missing.hasValue ? 1 : 0);
    return 0;
}
