//TEST:SIMPLE(diag=CHECK): -target host-cpp -stage compute -entry computeMain

// A generic holds a class reference wherever one of its type arguments is a class. Semantic
// checking cannot require an initializer for `T value;`, because `T` may be `int`, so the rules
// for class references are applied to each specialization
// (`checkSpecializedClassReferenceInitialization`). Every generic here is used with the class
// `Counter`, which is an error unless the comment on the generic says otherwise, and with the
// struct `Plain`, which is not; `tests/cpu-program/class-reference-in-generic.slang` covers the
// accepted forms.

interface IValue
{
    int get();
}

class Counter : IValue
{
    int value = 3;
    int get() { return value; }
}

class Other : IValue
{
    int value = 5;
    int get() { return value; }
}

struct Plain : IValue
{
    int value = 4;
    int get() { return value; }
}

struct Box<T : IValue>
{
    T item;
/*CHECK:
    ^ a value that holds a class reference cannot be default-initialized
    ^ a value of type 'Counter' is default-initialized here, but it holds a class reference, which cannot be null; give the value explicitly, or use 'Optional' for a reference that may be absent
*/
    int count;
}

struct Pair<T : IValue>
{
    T first;
    T second;
}

struct Mixed<T : IValue>
{
    T item;
    Counter fixed;
}

interface IFactory
{
    associatedtype Product : IValue;
}

struct CounterFactory : IFactory
{
    typealias Product = Counter;
}

struct PlainFactory : IFactory
{
    typealias Product = Plain;
}

// A class reference has no default value.
int defaultFromList<T : IValue>()
{
    T value = {};
//CHECK:      ^ a value that holds a class reference cannot be default-initialized
//CHECK:      ^ a value of type 'Counter' is default-initialized here, but it holds a class reference, which cannot be null; give the value explicitly, or use 'Optional' for a reference that may be absent
    return value.get();
}

int defaultFromIntrinsic<T : IValue>()
{
    T value = __default<T>();
//CHECK:                  ^ a value that holds a class reference cannot be default-initialized
//CHECK:                  ^ a value of type 'Counter' is default-initialized here, but it holds a class reference, which cannot be null; give the value explicitly, or use 'Optional' for a reference that may be absent
    return value.get();
}

int omittedElement<T : IValue>(T first)
{
    T values[2] = { first };
//CHECK:          ^ a value that holds a class reference cannot be default-initialized
//CHECK:          ^ a value of type 'Counter' is default-initialized here, but it holds a class reference, which cannot be null; give the value explicitly, or use 'Optional' for a reference that may be absent
    return values[1].get();
}

int defaultBox<T : IValue>()
{
    Box<T> box = {};
    return box.item.get();
}

// A variable is assigned before it is read, on every path.
int unassigned<T : IValue>()
{
    T value;
    return value.get();
//CHECK:            ^ variable that holds a class reference is used before it is assigned
//CHECK:            ^ variable 'value' holds a class reference and is used before it is assigned
}

T conditional<T : IValue>(bool flag, T a)
{
    T result;
    if (flag)
        result = a;
    return result;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'result' holds a class reference and is used before it is assigned
*/
}

// The check follows paths and not values: the first iteration never reads `last`, but a path
// leads from the declaration to the read.
int earlierValues<T : IValue>(T a)
{
    T last;
    int sum = 0;
    for (int i = 0; i < 3; i++)
    {
        if (i > 0)
            sum += last.get();
//CHECK:                   ^ variable that holds a class reference is used before it is assigned
//CHECK:                   ^ variable 'last' holds a class reference and is used before it is assigned
        last = a;
    }
    return sum;
}

int unassignedField<T : IValue>(T a)
{
    Pair<T> pair;
    pair.first = a;
    return pair.second.get();
//CHECK:                  ^ variable that holds a class reference is used before it is assigned
//CHECK:                  ^ variable 'pair.second' holds a class reference and is used before it is assigned
}

// Two fields that are unassigned at the same use are one error, which names the first of them.
Pair<T> unassignedPair<T : IValue>()
{
    Pair<T> pair;
    return pair;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'pair.first' holds a class reference and is used before it is assigned
*/
}

int unassignedTuple<T : IValue>()
{
    Tuple<T, int> tuple;
    return tuple._0.get();
//CHECK:         ^^ use of uninitialized variable
//CHECK:         ^^ use of uninitialized variable 'tuple'
//CHECK:         ^^ variable that holds a class reference is used before it is assigned
//CHECK:         ^^ variable 'tuple' holds a class reference and is used before it is assigned
}

int unassignedAssociated<F : IFactory>()
{
    F.Product product;
    return product.get();
//CHECK:              ^ use of uninitialized variable
//CHECK:              ^ use of uninitialized variable 'product'
//CHECK:              ^ variable that holds a class reference is used before it is assigned
//CHECK:              ^ variable 'product' holds a class reference and is used before it is assigned
}

// A use that the type arguments make unreachable is not an error. In `guarded<Counter>` the
// type test is true, so the function returns before it reads `fallback`; in `guarded<Other>` it
// does not.
T guarded<T : IValue>(T a)
{
    if (a is Counter)
        return a;
    T fallback;
    return fallback;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'fallback' holds a class reference and is used before it is assigned
*/
}

// The check is part of the body of the function, so a call that is inlined before
// specialization brings it along. The inliner gives the instructions that it copies the
// location of the call, which is where the error is then reported.
[__unsafeForceInlineEarly]
T inlinedEarly<T : IValue>(bool flag, T a)
{
    T result;
    if (flag)
        result = a;
    return result;
}

// The initializer of a global variable is code as well, and a call that is inlined into it
// brings its check along.
static Counter gSeed = new Counter();
static Counter gUnassigned = inlinedEarly<Counter>(false, gSeed);
//CHECK:                                          ^ variable that holds a class reference is used before it is assigned
//CHECK:                                          ^ variable 'result' holds a class reference and is used before it is assigned

// An array is assigned as a whole.
T[2] byElement<T : IValue>(T a)
{
    T result[2];
    result[0] = a;
//CHECK:  ^ an array that holds a class reference must be initialized as a whole
//CHECK:  ^ 'result' is an array that holds a class reference; assign the whole array, for example from an initializer list, instead of its elements
    result[1] = a;
//CHECK:  ^ an array that holds a class reference must be initialized as a whole
//CHECK:  ^ 'result' is an array that holds a class reference; assign the whole array, for example from an initializer list, instead of its elements
    return result;
/*CHECK:
    ^^^^^^ variable that holds a class reference is used before it is assigned
    ^^^^^^ variable 'result' holds a class reference and is used before it is assigned
*/
}

// An `out` parameter is assigned before the function reads it or returns.
void notAssigned<T : IValue>(out T result)
{
}
/*CHECK:
^ returning without initializing out parameter
^ returning without initializing out parameter 'result'
^ out parameter that holds a class reference is not assigned
^ returning without assigning out parameter 'result', which holds a class reference
*/

void readFirst<T : IValue>(out T result, T value)
{
    int before = result.get();
//CHECK:                   ^ use of uninitialized out parameter
//CHECK:                   ^ use of uninitialized out parameter 'result'
//CHECK:                   ^ out parameter that holds a class reference is used before it is assigned
//CHECK:                   ^ out parameter 'result' holds a class reference and is used before it is assigned
    result = value;
}

// A struct is assigned one field at a time, and every field that holds a class reference has
// to be assigned: `item` holds one in `Mixed<Counter>` and none in `Mixed<Plain>`. The error
// names the field that is left unassigned.
void fillFixedOnly<T : IValue>(out Mixed<T> mixed, Counter counter)
{
    mixed.fixed = counter;
}
/*CHECK:
^ out parameter that holds a class reference is not assigned
^ returning without assigning out parameter 'mixed.item', which holds a class reference
*/

// The type of the parameter is concrete here, so the fields that hold a class reference are
// known without specialization: `Mixed<Plain>` holds one only in `fixed`.
void fillFixedOnlyOfPlain(out Mixed<Plain> mixed, Counter counter)
{
    mixed.fixed = counter;
}

// A constructor initializes every field.
__generic<T : IValue>
class Node
{
    T item;
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'item', which holds a class reference
*/
}

__generic<T : IValue>
class Synthesized
{
    T item;
/*CHECK:
      ^^^^ field that holds a class reference has no initializer
      ^^^^ field 'item' holds a class reference, but it has no initializer and the synthesized constructor of 'Synthesized' does not assign it
*/
    int count = 1;
}

struct Maker<T : IValue>
{
    T item;
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'item', which holds a class reference
*/
}

struct Half<T : IValue>
{
    T first;
    T second;
    __init(T value) { first = value; }
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'second', which holds a class reference
*/
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    let counter = new Counter();
    Plain plain = Plain();
    int sum = 0;

    sum += defaultFromList<Counter>();
//CHECK:                           ^ see call to 'defaultFromList'
    sum += defaultFromList<Plain>();

    sum += defaultFromIntrinsic<Counter>();
//CHECK:                                ^ see call to 'defaultFromIntrinsic'
    sum += defaultFromIntrinsic<Plain>();

    sum += omittedElement<Counter>(counter);
//CHECK:                          ^ see call to 'omittedElement'
    sum += omittedElement<Plain>(plain);

    sum += defaultBox<Counter>();
//CHECK:                      ^ see call to 'defaultBox'
    sum += defaultBox<Plain>();

    sum += unassigned<Counter>();
//CHECK:                      ^ see call to 'unassigned'
    sum += unassigned<Plain>();

    sum += conditional<Counter>(true, counter).get();
//CHECK:                       ^ see call to 'conditional'
    sum += conditional<Plain>(true, plain).get();

    let other = new Other();
    sum += guarded<Counter>(counter).get();
    sum += guarded<Other>(other).get();
//CHECK:                 ^ see call to 'guarded'
    sum += guarded<Plain>(plain).get();

    sum += inlinedEarly<Counter>(true, counter).get();
//CHECK:                        ^ variable that holds a class reference is used before it is assigned
//CHECK:                        ^ variable 'result' holds a class reference and is used before it is assigned
    sum += inlinedEarly<Plain>(true, plain).get();
    sum += gUnassigned.get();

    sum += earlierValues<Counter>(counter);
//CHECK:                         ^ see call to 'earlierValues'
    sum += earlierValues<Plain>(plain);

    sum += unassignedField<Counter>(counter);
//CHECK:                           ^ see call to 'unassignedField'
    sum += unassignedField<Plain>(plain);

    sum += unassignedPair<Counter>().first.get();
//CHECK:                          ^ see call to 'unassignedPair'
    sum += unassignedPair<Plain>().first.get();

    sum += unassignedTuple<Counter>();
//CHECK:                           ^ see call to 'unassignedTuple'
    sum += unassignedTuple<Plain>();

    sum += unassignedAssociated<CounterFactory>();
//CHECK:                                       ^ see call to 'unassignedAssociated'
    sum += unassignedAssociated<PlainFactory>();

    sum += byElement<Counter>(counter)[0].get();
//CHECK:                     ^ see call to 'byElement'
//CHECK:                     ^ see call to 'byElement'
//CHECK:                     ^ see call to 'byElement'
    sum += byElement<Plain>(plain)[0].get();

    Counter assigned = counter;
    notAssigned<Counter>(assigned);
//CHECK:                ^ see call to 'notAssigned'
    readFirst<Counter>(assigned, counter);
//CHECK:              ^ see call to 'readFirst'
    Plain plainAssigned = plain;
    notAssigned<Plain>(plainAssigned);
    readFirst<Plain>(plainAssigned, plain);
    sum += assigned.get() + plainAssigned.get();

    Mixed<Counter> mixed = Mixed<Counter>(counter, counter);
    fillFixedOnly<Counter>(mixed, counter);
//CHECK:                  ^ see call to 'fillFixedOnly'
    Mixed<Plain> mixedPlain = Mixed<Plain>(plain, counter);
    fillFixedOnly<Plain>(mixedPlain, counter);
    fillFixedOnlyOfPlain(mixedPlain, counter);
    sum += mixed.item.get() + mixedPlain.item.get();

    sum += (new Node<Counter>()).item.get();
//CHECK:    ^^^ see call to 'Node.$init'
    sum += (new Node<Plain>()).item.get();

    sum += (new Synthesized<Counter>()).item.get();
//CHECK:    ^^^ see call to 'Synthesized.$init'
    sum += (new Synthesized<Plain>()).item.get();

    sum += Maker<Counter>().item.get();
//CHECK:                 ^ see call to 'Maker.$init'
    sum += Maker<Plain>().item.get();

    sum += Half<Counter>(counter).second.get();
//CHECK:                ^ see call to 'Half.$init'
    sum += Half<Plain>(plain).second.get();

    // The omitted element of an array of a class is default-initialized too.
    Counter counters[2] = { counter };
//CHECK:                  ^ a value that holds a class reference cannot be default-initialized
//CHECK:                  ^ a value of type 'Counter' is default-initialized here, but it holds a class reference, which cannot be null; give the value explicitly, or use 'Optional' for a reference that may be absent
    sum += counters[1].get();

    outputBuffer[0] = sum;
}
