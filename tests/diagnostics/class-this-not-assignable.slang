//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

// A class member receives its `this` handle by value, so no class member can rebind it: the
// assignment could only change a local copy that the caller never observes. Property and
// subscript setters follow the same rule as ordinary methods.

class Counter
{
    int value;

    void reset()
    {
        this = new Counter();
//CHECK:^^^^ 'this' in a class member refers to the object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:     ^ left of '=' is not an l-value
//CHECK:     ^ left of '=' is not an l-value.
    }

    property Counter self
    {
        get { return this; }
        set { this = newValue; }
//CHECK:      ^^^^ 'this' in a class member refers to the object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:           ^ left of '=' is not an l-value
//CHECK:           ^ left of '=' is not an l-value.
    }

    __subscript(int index) -> Counter
    {
        get { return this; }
        set { this = newValue; }
//CHECK:      ^^^^ 'this' in a class member refers to the object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:           ^ left of '=' is not an l-value
//CHECK:           ^ left of '=' is not an l-value.
    }
}

extension Counter
{
    void resetFromExtension()
    {
        this = new Counter();
//CHECK:^^^^ 'this' in a class member refers to the object and cannot be reassigned; the object's fields can be assigned instead
//CHECK:     ^ left of '=' is not an l-value
//CHECK:     ^ left of '=' is not an l-value.
    }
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
