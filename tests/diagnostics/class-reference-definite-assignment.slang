//TEST:SIMPLE(diag=CHECK): -no-codegen

// A local variable that holds a class reference, whether or not the reference is wrapped in
// `Optional<>`, may be declared without an initializer, but every path has to assign it before
// the function reads it. A struct is assigned as a whole or one field at a time, and only its
// fields that hold a class reference are tracked; an array is assigned as a whole.
// `tests/cpu-program/class-reference-definite-assignment.slang` runs the accepted forms.

class Counter
{
    int value = 3;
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

int use(Counter counter) { return counter.value; }
int usePair(Pair pair) { return pair.first.value + pair.second.value; }
void replace(inout Counter counter) { counter = new Counter(); }
void assign(out Counter counter) { counter = new Counter(); }
void fillPair(out Pair pair, Counter a) { pair.first = a; pair.second = a; pair.count = 2; }

// The accepted forms: an assignment on every path, a struct assigned by field in any order, a
// field read once it is assigned, a variable assigned through an `out` parameter, and a variable
// that is never read. A field that holds no class reference, such as `count`, is not tracked.
int accepted(bool flag, Counter a, Counter b)
{
    Counter counter;
    if (flag)
        counter = a;
    else
        counter = b;

    Pair pair;
    pair.second = b;
    int sum = pair.second.value;
    pair.first = a;
    sum += usePair(pair);

    Box<Counter> box;
    box.item = a;

    Outer outer;
    outer.inner.counter = a;
    outer.box = box;

    Spare spare;
    spare.spare = none;

    Counter assigned;
    assign(assigned);

    Pair filled;
    fillPair(filled, a);

    Counter counters[2];
    counters = { a, b };

    Counter unused;
    Pair unusedPair;
    unusedPair.first = a;

    return sum + use(counter) + use(outer.box.item) + use(outer.inner.counter) + use(assigned) +
           usePair(filled) + use(counters[1]) + (spare.spare.hasValue ? 1 : 0);
}

int neverAssigned()
{
    Counter counter;
    return use(counter);
//CHECK:      ^ variable that holds a class reference is used before it is assigned
//CHECK:      ^ variable 'counter' holds a class reference and is used before it is assigned
}

int assignedOnOnePath(bool flag, Counter a)
{
    Counter counter;
    if (flag)
        counter = a;
    return use(counter);
//CHECK:      ^ variable that holds a class reference is used before it is assigned
//CHECK:      ^ variable 'counter' holds a class reference and is used before it is assigned
}

// The check follows paths and not values: the first iteration never reads `last`, but a path
// leads from the declaration to the read.
int readInLoop(Counter a)
{
    Counter last;
    int sum = 0;
    for (int i = 0; i < 3; i++)
    {
        if (i > 0)
            sum += last.value;
//CHECK:                ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:                ^^^^^ variable 'last' holds a class reference and is used before it is assigned
        last = a;
    }
    return sum;
}

Counter returned()
{
    Counter counter;
    return counter;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'counter' holds a class reference and is used before it is assigned
*/
}

// Passing a variable to an `inout` parameter reads it, while an `out` parameter assigns it.
int passedToInOut()
{
    Counter counter;
    replace(counter);
//CHECK:   ^ variable that holds a class reference is used before it is assigned
//CHECK:   ^ variable 'counter' holds a class reference and is used before it is assigned
    return 0;
}

// The error names the first field that is unassigned.
int oneFieldOfPair(Counter a)
{
    Pair pair;
    pair.first = a;
    pair.count = 1;
    return usePair(pair);
//CHECK:          ^ variable that holds a class reference is used before it is assigned
//CHECK:          ^ variable 'pair.second' holds a class reference and is used before it is assigned
}

int neitherFieldOfPair()
{
    Pair pair;
    pair.count = 0;
    return usePair(pair);
//CHECK:          ^ variable that holds a class reference is used before it is assigned
//CHECK:          ^ variable 'pair.first' holds a class reference and is used before it is assigned
}

// Reading one field does not require the others, but it does require that field.
int readsUnassignedField(Counter a)
{
    Pair pair;
    pair.first = a;
    return pair.second.value;
//CHECK:               ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:               ^^^^^ variable 'pair.second' holds a class reference and is used before it is assigned
}

// A field of a generic struct holds a class reference when its type argument is a class.
int genericStruct()
{
    Box<Counter> box;
    return box.item.value;
//CHECK:            ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:            ^^^^^ variable 'box.item' holds a class reference and is used before it is assigned
}

int nestedStruct(Counter a)
{
    Outer outer;
    outer.inner.counter = a;
    outer.inner.count = 1;
    return outer.box.item.value;
//CHECK:                  ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:                  ^^^^^ variable 'outer.box.item' holds a class reference and is used before it is assigned
}

// A variable runs no field initializer, so a field that holds an optional reference is not
// `none` until the function assigns it.
int optionalField()
{
    Spare spare;
    spare.count = 1;
    if (let counter = spare.spare)
//CHECK:                         ^ variable that holds a class reference is used before it is assigned
//CHECK:                         ^ variable 'spare.spare' holds a class reference and is used before it is assigned
        return counter.value;
    return spare.count;
}

int optionalArray()
{
    Optional<Counter> spares[2];
    if (let counter = spares[0])
//CHECK:                    ^ variable that holds a class reference is used before it is assigned
//CHECK:                    ^ variable 'spares' holds a class reference and is used before it is assigned
        return counter.value;
    return 0;
}

// An array is assigned as a whole, so writing its elements one at a time leaves it unassigned.
int arrayByElement(Counter a)
{
    Counter counters[2];
    counters[0] = a;
//CHECK:    ^ an array that holds a class reference must be initialized as a whole
//CHECK:    ^ 'counters' is an array that holds a class reference; assign the whole array, for example from an initializer list, instead of its elements
    counters[1] = a;
//CHECK:    ^ an array that holds a class reference must be initialized as a whole
//CHECK:    ^ 'counters' is an array that holds a class reference; assign the whole array, for example from an initializer list, instead of its elements
    return counters[0].value;
//CHECK:           ^ variable that holds a class reference is used before it is assigned
//CHECK:           ^ variable 'counters' holds a class reference and is used before it is assigned
}

// Fields that are assigned on some paths only are unassigned where the paths join.
int fieldsOnDifferentPaths(bool flag, Counter a)
{
    Pair pair;
    if (flag)
        pair.first = a;
    else
        pair.second = a;
    pair.count = 0;
    return usePair(pair);
//CHECK:          ^ variable that holds a class reference is used before it is assigned
//CHECK:          ^ variable 'pair.first' holds a class reference and is used before it is assigned
}

// A struct that inherits from another struct holds the class references of its base.
struct Derived : Inner
//CHECK:         ^^^^^ support for inheritance is unstable and will be removed in future language versions, consider using composition instead
{
    int extra;
}

int baseField()
{
    Derived derived;
    derived.extra = 1;
    return derived.counter.value;
//CHECK:                   ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:                   ^^^^^ variable 'derived.base.counter' holds a class reference and is used before it is assigned
}

// A tuple is assigned as a whole.
int tupleElement()
{
    Tuple<Counter, int> tuple;
    return tuple._0.value;
//CHECK:         ^^ variable that holds a class reference is used before it is assigned
//CHECK:         ^^ variable 'tuple' holds a class reference and is used before it is assigned
}

// A generic function is checked where its variable certainly holds a class reference.
int inGeneric<T>(T value)
{
    Counter counter;
    Box<Counter> box;
    return counter.value + box.item.value;
//CHECK:           ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:           ^^^^^ variable 'counter' holds a class reference and is used before it is assigned
//CHECK:                            ^^^^^ variable that holds a class reference is used before it is assigned
//CHECK:                            ^^^^^ variable 'box.item' holds a class reference and is used before it is assigned
}
