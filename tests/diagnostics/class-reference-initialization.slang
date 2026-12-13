//TEST:SIMPLE(diag=CHECK): -no-codegen

// A class reference is never null, so every constructor initializes each field that holds a class
// reference on every path, and does not read that field or use `this` before then. An `out`
// parameter that holds a class reference is assigned on every path. A reference that may be
// absent is an `Optional`; it is `none` or refers to an object, so the same rules keep it from
// being left uninitialized.

class Counter
{
    int value = 3;
}

// A field initializer, or an assignment on every path, initializes the field.
class AssignedOnEveryPath
{
    Counter first = new Counter();
    Counter second;
    __init(bool flag)
    {
        if (flag)
            second = new Counter();
        else
            second = new Counter();
    }
}

class AssignedOnOnePath
{
    Counter counter;
    __init(bool flag)
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
    {
        if (flag)
            counter = new Counter();
    }
}

// Without an explicit constructor, only a field initializer can initialize the field.
class WithoutConstructor
{
    Counter counter;
//CHECK:    ^^^^^^^ field that holds a class reference has no initializer
//CHECK:    ^^^^^^^ field 'counter' holds a class reference, but it has no initializer and the synthesized constructor of 'WithoutConstructor' does not assign it
}

class ReadBeforeInitialization
{
    Counter counter;
    __init()
    {
        counter.value = 1;
//CHECK:        ^^^^^ field that holds a class reference is used before it is initialized
//CHECK:        ^^^^^ field 'counter' holds a class reference and is used before the constructor initializes it
        counter = new Counter();
    }
}

// A method called on `this` could read a field that is not initialized yet.
class MethodCallBeforeInitialization
{
    Counter counter;
    int read() { return counter.value; }
    __init()
    {
        let value = read();
//CHECK:                ^ value under construction is used before a field that holds a class reference is initialized
//CHECK:                ^ 'this' is used before the constructor initializes field 'counter', which holds a class reference
        counter = new Counter();
    }
}

// Storing `this` lets it escape as well, even into one of its own fields.
class SelfReference
{
    SelfReference next;
    __init() { next = this; }
//CHECK:            ^ value under construction is used before a field that holds a class reference is initialized
//CHECK:            ^ 'this' is used before the constructor initializes field 'next', which holds a class reference
}

// An optional reference has `none` as a value, so it needs no class object.
class OptionalSelfReference
{
    Optional<OptionalSelfReference> next;
    __init() { next = none; }
}

// The default constructor of `Optional` gives a field that is a single optional reference an
// initializer, which every constructor runs, so the field starts as `none` without an assignment.
class OptionalField
{
    Optional<Counter> spare;
    __init() {}
}

// An array of optional references has no such initializer, so a constructor must assign it.
class OptionalArrayField
{
    Optional<Counter> spares[2];
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'spares', which holds a class reference
*/
}

class OptionalArrayFieldWithoutConstructor
{
    Optional<Counter> spares[2];
//CHECK:              ^^^^^^ field that holds a class reference has no initializer
//CHECK:              ^^^^^^ field 'spares' holds a class reference, but it has no initializer and the synthesized constructor of 'OptionalArrayFieldWithoutConstructor' does not assign it
}

class OptionalArrayFieldInitialized
{
    Optional<Counter> spares[2] = { none, none };
    Optional<Counter> assigned[2];
    __init() { assigned = { none, none }; }
}

// A struct field holding a class reference follows the same rule; the synthesized member-wise
// constructor assigns it.
struct Holder
{
    Counter counter;
}

struct HolderWithConstructor
{
    Counter counter;
    int count;
    __init() { count = 0; }
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
}

// A field that the synthesized constructor cannot reach, such as a private field, needs an
// initializer.
public struct HolderWithPrivateField
{
    private Counter counter;
//CHECK:            ^^^^^^^ field that holds a class reference has no initializer
//CHECK:            ^^^^^^^ field 'counter' holds a class reference, but it has no initializer and the synthesized constructor of 'HolderWithPrivateField' does not assign it
    public int count = 0;
}

// A field of a generic struct type holds a class reference when its type argument is a class,
// and is assigned one field at a time like any other struct.
struct Box<T>
{
    T item;
    int count;
}

class HoldsBox
{
    Box<Counter> box;
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'box.item', which holds a class reference
*/
}

class HoldsBoxAssignedByField
{
    Box<Counter> box;
    Box<int> plain;
    __init() { box.item = new Counter(); }
}

void fillBox(out Box<Counter> box) { box.item = new Counter(); }

void fillCountOfBox(out Box<Counter> box) { box.count = 1; }
//CHECK:                                                   ^ out parameter that holds a class reference is not assigned
//CHECK:                                                   ^ returning without assigning out parameter 'box.item', which holds a class reference

void assignOnOnePath(out Counter counter, bool flag)
{
    if (flag)
        counter = new Counter();
}
/*CHECK:
^ out parameter that holds a class reference is not assigned
^ returning without assigning out parameter 'counter', which holds a class reference
*/

void assign(out Counter counter) { counter = new Counter(); }

// An `out` parameter that holds an optional reference is assigned on every path as well.
void assignOptionalOnOnePath(out Optional<Counter> counter, bool flag)
{
    if (flag)
        counter = none;
}
/*CHECK:
^ out parameter that holds a class reference is not assigned
^ returning without assigning out parameter 'counter', which holds a class reference
*/

void assignOptional(out Optional<Counter> counter) { counter = none; }

void forward(out Counter counter) { assign(counter); }

// A struct is assigned one field at a time, whether it is an `out` parameter or a field of the
// value under construction. Assigning only some of its class references leaves the rest
// unassigned, and the error names the first one that is.
struct Pair
{
    Counter first;
    Counter second;
    int count;
}

void fillPair(out Pair pair)
{
    pair.first = new Counter();
    pair.second = new Counter();
    pair.count = 2;
}

void fillHalfOfPair(out Pair pair)
{
    pair.first = new Counter();
    pair.count = 1;
}
/*CHECK:
^ out parameter that holds a class reference is not assigned
^ returning without assigning out parameter 'pair.second', which holds a class reference
*/

class HoldsPair
{
    Pair pair;
    __init()
    {
        pair.first = new Counter();
        pair.second = pair.first;
        pair.count = 2;
    }
}

// An array is assigned as a whole, from an initializer list or another array, rather than one
// element at a time.
class HoldsArray
{
    Counter counters[2];
    __init()
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counters', which holds a class reference
*/
    {
        counters[0] = new Counter();
//CHECK:        ^ an array that holds a class reference must be initialized as a whole
//CHECK:        ^ 'counters' is an array that holds a class reference; assign the whole array, for example from an initializer list, instead of its elements
        counters[1] = new Counter();
//CHECK:        ^ an array that holds a class reference must be initialized as a whole
//CHECK:        ^ 'counters' is an array that holds a class reference; assign the whole array, for example from an initializer list, instead of its elements
    }
}

class HoldsArrayAssignedAsWhole
{
    Counter counters[2];
    __init() { counters = { new Counter(), new Counter() }; }
}

// A struct constructor that never assigns its class reference leaves it uninitialized, even when
// its body is empty.
struct EmptyConstructor
{
    Counter counter;
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
}

// A non-copyable type returns the value it constructs through a hidden parameter, which the check
// treats as the value under construction.
[__NonCopyableType]
struct NonCopyableHolder
{
    Counter counter;
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
}

// A generic constructor of a generic type is checked like any other constructor.
__generic<T>
class GenericClass
{
    Counter counter;
    T value;
    __init<U>(U input, T v) { value = v; }
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
}

__generic<T>
struct GenericStruct
{
    Counter counter;
    __init<U>(U input) {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
}

// A struct that inherits from another struct holds the class references of its base.
struct Base
{
    Counter counter;
    __init() { counter = new Counter(); }
}

struct Derived : Base
//CHECK:         ^^^^ support for inheritance is unstable and will be removed in future language versions, consider using composition instead
{
    int extra;
}

void leaveDerived(out Derived derived) {}
//CHECK:                                ^ out parameter that holds a class reference is not assigned
//CHECK:                                ^ returning without assigning out parameter 'derived.base.counter', which holds a class reference

// A branch on a constant condition takes only one edge, so `if (false)` never assigns the field.
class AssignedUnderFalse
{
    Counter counter;
    __init() { if (false) counter = new Counter(); }
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'counter', which holds a class reference
*/
}
