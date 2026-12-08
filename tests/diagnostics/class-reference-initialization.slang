//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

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

// A field of a generic struct type holds a class reference when its type argument is a class.
struct Box<T>
{
    T item;
}

class HoldsBox
{
    Box<Counter> box;
    __init() {}
/*CHECK:
    ^^^^^^ constructor returns without initializing a field that holds a class reference
    ^^^^^^ constructor returns without initializing field 'box', which holds a class reference
*/
}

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
