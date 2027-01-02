//TEST:EXECUTABLE(targets=cpu+llvm):

// A local variable that holds a class reference may be declared without an initializer, as long
// as every path assigns it before the function reads it. A struct is assigned as a whole or one
// field at a time. Assignments that initialize every field become one store of the whole value
// (`foldFieldwiseInitialization`) when they are the first accesses of the variable in the block
// that declares it, as in `byField`; elsewhere, as in `byFieldOnEveryPath`, they stay separate
// stores. `main` prints the number of instances that are still alive after every case, which
// must be zero.
// `tests/diagnostics/class-reference-definite-assignment.slang` covers the rejected forms.

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

class Counter
{
    int value;
    __init(int v) { value = v; }
}

struct Pair
{
    Counter first;
    Counter second;
    int count;
}

struct Box<T>
{
    T item;
}

struct Inner
{
    Counter counter;
    int count;
}

struct Outer
{
    Inner inner;
    Box<Counter> box;
}

struct Spare
{
    Optional<Counter> spare;
    int count;
}

struct Table
{
    Counter slot;
    int counts[2];
}

int declareThenAssign()
{
    Counter counter;
    counter = new Counter(1);
    return counter.value;
}

int assignOnEveryPath(bool flag, Counter a, Counter b)
{
    Counter counter;
    if (flag)
        counter = a;
    else
        counter = b;
    return counter.value;
}

int assignInLoop(Counter a, int count)
{
    int sum = 0;
    for (int i = 0; i < count; i++)
    {
        Counter counter;
        counter = new Counter(a.value + i);
        sum += counter.value;
    }
    return sum;
}

int byField(Counter a, Counter b)
{
    Pair pair;
    pair.first = a;
    pair.second = b;
    pair.count = 2;
    return pair.first.value + pair.second.value + pair.count;
}

Pair makePair(Counter a, Counter b)
{
    Pair pair;
    pair.second = b;
    pair.count = 5;
    pair.first = a;
    return pair;
}

int byFieldOnEveryPath(bool flag, Counter a, Counter b)
{
    Pair pair;
    pair.count = 0;
    if (flag)
    {
        pair.first = a;
        pair.second = b;
    }
    else
    {
        pair.first = b;
        pair.second = a;
    }
    return pair.first.value * 10 + pair.second.value;
}

int genericStruct(Counter a)
{
    Box<Counter> box;
    box.item = a;
    return box.item.value;
}

int nestedStruct(Counter a, Counter b)
{
    Outer outer;
    outer.inner.counter = a;
    outer.inner.count = 3;
    outer.box.item = b;
    return outer.inner.counter.value + outer.inner.count + outer.box.item.value;
}

int wholeFieldOfStruct(Counter a, Counter b)
{
    Outer outer;
    Inner inner;
    inner.counter = a;
    inner.count = 4;
    outer.inner = inner;
    Box<Counter> box;
    box.item = b;
    outer.box = box;
    return outer.inner.counter.value + outer.inner.count + outer.box.item.value;
}

int optionalField(Counter a, bool present)
{
    Spare spare;
    spare.count = 1;
    if (present)
        spare.spare = a;
    else
        spare.spare = none;
    if (let counter = spare.spare)
        return counter.value + spare.count;
    return spare.count;
}

void fill(out Pair pair, Counter a, Counter b)
{
    pair.first = a;
    pair.second = b;
    pair.count = 7;
}

int throughOutParameter(Counter a, Counter b)
{
    Pair pair;
    fill(pair, a, b);
    return pair.first.value + pair.second.value + pair.count;
}

void fillBox(out Box<Counter> box, Counter a)
{
    box.item = a;
}

int genericStructThroughOutParameter(Counter a)
{
    Box<Counter> box;
    fillBox(box, a);
    return box.item.value;
}

int wholeArray(Counter a, Counter b)
{
    Counter counters[2];
    counters = { a, b };
    Optional<Counter> spares[2];
    spares = { none, b };
    int sum = counters[0].value + counters[1].value;
    if (let counter = spares[1])
        sum += counter.value;
    return sum;
}

int reassigned(Counter a, Counter b)
{
    Pair pair;
    pair.first = a;
    pair.second = a;
    pair.count = 0;
    pair.second = b;
    pair.first = pair.second;
    return pair.first.value + pair.second.value;
}

class Node
{
    Box<Counter> box;
    Inner inner;
    __init(Counter a)
    {
        box.item = a;
        inner.counter = a;
        inner.count = 1;
    }
}

// The second assignment to `first` overwrites the first one, which ends the initialization, so
// these assignments stay separate stores.
int assignedTwiceInARow(Counter a, Counter b)
{
    Pair pair;
    pair.first = a;
    pair.first = b;
    pair.second = a;
    pair.count = 1;
    return pair.first.value * 10 + pair.second.value + pair.count;
}

// A field of `outer.inner` is assigned after `outer.inner` as a whole, so the assignments are
// not one value of `Outer`.
int fieldAfterWhole(Counter a, Counter b)
{
    Inner inner;
    inner.counter = a;
    inner.count = 4;
    Outer outer;
    outer.inner = inner;
    outer.inner.count = 9;
    outer.box.item = b;
    return outer.inner.counter.value + outer.inner.count + outer.box.item.value;
}

// The variable of a loop body is assigned by field in every iteration.
int byFieldInLoop(Counter a, Counter b, int count)
{
    int sum = 0;
    for (int i = 0; i < count; i++)
    {
        Pair pair;
        pair.first = a;
        pair.second = b;
        pair.count = i;
        if (i > 0)
            pair.first = pair.second;
        sum += pair.first.value + pair.second.value + pair.count;
    }
    return sum;
}

void replaceFirst(inout Pair pair, Counter counter)
{
    pair.first = counter;
}

int byFieldThenInOut(Counter a, Counter b)
{
    Pair pair;
    pair.first = a;
    pair.second = a;
    pair.count = 3;
    replaceFirst(pair, b);
    return pair.first.value * 10 + pair.second.value + pair.count;
}

// A read between the assignments sees the fields that are assigned so far.
int readBetweenFields(Counter a, Counter b)
{
    Pair pair;
    pair.first = a;
    int first = use(pair.first);
    pair.second = b;
    pair.count = first;
    return pair.first.value + pair.second.value + pair.count;
}

int use(Counter counter)
{
    return counter.value;
}

// A read through a pointer to a part of the variable also comes between the assignments, even
// though the pointer is taken before the first of them.
int readThroughPointerBetweenFields(Counter a, Counter b)
{
    Table table;
    int* count = &table.counts[0];
    table.counts = { b.value, b.value };
    int seen = *count;
    table.slot = a;
    return seen * 10 + table.slot.value;
}

// Assignments that overwrite the fields of an initialized variable stay separate: each of them
// releases the instance that its field referred to, before the code that follows it runs.
int overwrittenByField(Counter a, Counter b)
{
    Pair pair;
    pair.first = new Counter(5);
    pair.second = new Counter(6);
    pair.count = 0;
    let before = liveObjectCount();
    pair.first = a;
    let between = liveObjectCount();
    pair.second = b;
    pair.count = 1;
    let after = liveObjectCount();
    return int(before - between) * 10 + int(between - after);
}

void runCases()
{
    let one = new Counter(1);
    let two = new Counter(2);

    printf("declare then assign: %d\n", declareThenAssign());
    printf("every path: %d %d\n", assignOnEveryPath(true, one, two), assignOnEveryPath(false, one, two));
    printf("in loop: %d\n", assignInLoop(two, 3));
    printf("by field: %d\n", byField(one, two));
    let pair = makePair(one, two);
    printf("returned: %d %d %d\n", pair.first.value, pair.second.value, pair.count);
    printf(
        "by field on every path: %d %d\n",
        byFieldOnEveryPath(true, one, two),
        byFieldOnEveryPath(false, one, two));
    printf("generic struct: %d\n", genericStruct(two));
    printf("nested struct: %d\n", nestedStruct(one, two));
    printf("whole field of struct: %d\n", wholeFieldOfStruct(one, two));
    printf("optional field: %d %d\n", optionalField(two, true), optionalField(two, false));
    printf("out parameter: %d\n", throughOutParameter(one, two));
    printf("generic struct through out parameter: %d\n", genericStructThroughOutParameter(two));
    printf("whole array: %d\n", wholeArray(one, two));
    printf("reassigned: %d\n", reassigned(one, two));
    let node = new Node(two);
    printf("constructor: %d %d\n", node.box.item.value, node.inner.counter.value + node.inner.count);
    printf("assigned twice in a row: %d\n", assignedTwiceInARow(one, two));
    printf("field after whole: %d\n", fieldAfterWhole(one, two));
    printf("by field in loop: %d\n", byFieldInLoop(one, two, 3));
    printf("by field then inout: %d\n", byFieldThenInOut(one, two));
    printf("read between fields: %d\n", readBetweenFields(one, two));
    printf("read through pointer between fields: %d\n", readThroughPointerBetweenFields(one, two));
    printf("overwritten by field: %d\n", overwrittenByField(one, two));
}

export __extern_cpp int main()
{
    runCases();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
