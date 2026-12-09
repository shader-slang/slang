//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

// A class handle passed as an input, either the `this` of a class member or an input parameter of
// class type, is an immutable reference to a mutable object. Rebinding it could only change a
// local copy that the caller never observes, so the compiler rejects the assignment. Property and
// subscript setters follow the same rule as ordinary methods.

class Counter
{
    int value;

    void reset()
    {
        this = new Counter();
//CHECK:^^^^ 'this' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:     ^ left of '=' is not an l-value
//CHECK:     ^ left of '=' is not an l-value.
    }

    property Counter self
    {
        get { return this; }
        set { this = newValue; }
//CHECK:      ^^^^ 'this' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:           ^ left of '=' is not an l-value
//CHECK:           ^ left of '=' is not an l-value.
    }

    __subscript(int index) -> Counter
    {
        get { return this; }
        set { this = newValue; }
//CHECK:      ^^^^ 'this' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:           ^ left of '=' is not an l-value
//CHECK:           ^ left of '=' is not an l-value.
    }
}

extension Counter
{
    void resetFromExtension()
    {
        this = new Counter();
//CHECK:^^^^ 'this' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:     ^ left of '=' is not an l-value
//CHECK:     ^ left of '=' is not an l-value.
    }
}

// An input parameter of class type is an immutable reference to a mutable object: its fields
// can be assigned, but the parameter cannot be rebound. An `inout` parameter is a mutable
// reference, so rebinding it is allowed and visible to the caller.
void useInput(Counter counter)
{
    counter.value = 1;
    counter = new Counter();
    /*CHECK:
    ^^^^^^^ 'counter' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
            ^ left of '=' is not an l-value
            ^ left of '=' is not an l-value.
    */
}

void useExplicitInput(in Counter counter)
{
    counter.value = 1;
    counter = new Counter();
    /*CHECK:
    ^^^^^^^ 'counter' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
            ^ left of '=' is not an l-value
            ^ left of '=' is not an l-value.
    */
}

// A parameter whose type names the class through an alias is a class handle as well.
typealias CounterAlias = Counter;
struct Wrapper<T>
{
    typealias Element = T;
}

void useAliasedInput(CounterAlias counter, in Wrapper<Counter>.Element element)
{
    counter.value = 1;
    counter = new Counter();
    /*CHECK:
    ^^^^^^^ 'counter' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
            ^ left of '=' is not an l-value
            ^ left of '=' is not an l-value.
    */
    element.value = 1;
    element = new Counter();
    /*CHECK:
    ^^^^^^^ 'element' is an immutable reference to a class object and cannot be reassigned; the object's fields can be assigned instead
            ^ left of '=' is not an l-value
            ^ left of '=' is not an l-value.
    */
}

void useInOut(inout Counter counter)
{
    counter.value = 1;
    counter = new Counter();
}

// A struct receiver still gets the `[mutating]` suggestion, including when the assigned field
// holds a class handle.
struct Holder
{
    Counter counter;

    void replace()
    {
        this.counter = new Counter();
//CHECK:     ^^^^^^^ attempting to assign to a const variable or immutable member; use '[mutating]' attribute on the containing method to allow modification
//CHECK:             ^ left of '=' is not an l-value
//CHECK:             ^ left of '=' is not an l-value.
    }
}
