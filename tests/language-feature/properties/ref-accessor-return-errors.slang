//TEST:SIMPLE(diag=CHECK): -experimental-feature

// Checks what a `ref` accessor cannot return. The caller writes through the returned location
// after the accessor has returned, so the accessor has to return a location, and the location
// has to be storage that still exists then.

// The object that `Holder` refers to.
class Storage
{
    int value = 0;
}

// A variable that outlives every call.
static int globalCounter = 0;

// A struct whose property keeps its value outside the struct.
struct Counter
{
    property int total
    {
        get { return globalCounter; }
        ref { return globalCounter; }
    }
}

int makeValue()
{
    return 3;
}

// A struct whose accessors return each kind of expression.
struct Holder
{
    int stored = 1;
    int cells[4];
    Storage storage;

    // A local variable ends with the call.
    property int local
    {
        get { return stored; }

        [mutating]
        ref
        {
            int temporary = 1;
            return temporary;
//CHECK:           ^^^^^^^^^ a 'ref' accessor cannot return the location of a local variable or a parameter
//CHECK:           ^^^^^^^^^ 'temporary' does not exist after the accessor returns
        }
    }

    // An element of a local array is a part of the local variable.
    property int localElement
    {
        get { return stored; }

        [mutating]
        ref
        {
            int copies[4] = cells;
            return copies[2];
//CHECK:                 ^ a 'ref' accessor cannot return the location of a local variable or a parameter
//CHECK:                 ^ 'copies' does not exist after the accessor returns
        }
    }

    // A parameter ends with the call as well.
    __subscript(int row, int column) -> int
    {
        get { return cells[row]; }

        [mutating]
        ref { return row; }
//CHECK:             ^^^ a 'ref' accessor cannot return the location of a local variable or a parameter
//CHECK:             ^^^ 'row' does not exist after the accessor returns
    }

    // A `static` local variable outlives the call.
    property int staticLocal
    {
        get { return stored; }

        ref
        {
            static int counter = 0;
            return counter;
        }
    }

    // A property decides itself where its storage is, so a property of a local variable is
    // not taken for a part of the variable.
    property int propertyOfLocal
    {
        get { return stored; }

        ref
        {
            Counter counter;
            return counter.total;
        }
    }

    // A field, an element of a field and a field of an object that a field refers to all
    // outlive the call.
    __subscript(int index) -> int
    {
        get { return cells[index]; }

        [mutating]
        ref { return cells[index]; }
    }

    property int field
    {
        get { return stored; }

        [mutating]
        ref { return stored; }
    }

    property int inObject
    {
        get { return storage.value; }
        ref { return storage.value; }
    }

    // A field of `this` is not an l-value in an accessor without `[mutating]`, and such an
    // accessor is accepted.
    property int fieldOfImmutableThis
    {
        get { return stored; }
        ref { return stored; }
    }

    // A literal, the result of an operator and the result of a call are values, and a value
    // is no location.
    property int literal
    {
        get { return stored; }
        ref { return 0; }
//CHECK:             ^ a 'ref' accessor has to return a location
//CHECK:             ^ this expression is a value, not a location that the caller can write to
    }

    property int sum
    {
        get { return stored; }

        [mutating]
        ref { return stored + 1; }
//CHECK:                    ^ a 'ref' accessor has to return a location
//CHECK:                    ^ this expression is a value, not a location that the caller can write to
    }

    property int callResult
    {
        get { return stored; }
        ref { return makeValue(); }
//CHECK:                      ^ a 'ref' accessor has to return a location
//CHECK:                      ^ this expression is a value, not a location that the caller can write to
    }

    // A property that has only `get` gives a value.
    property int readOnly
    {
        get { return stored; }
    }

    property int viaReadOnly
    {
        get { return stored; }

        [mutating]
        ref { return readOnly; }
//CHECK:             ^^^^^^^^ a 'ref' accessor has to return a location
//CHECK:             ^^^^^^^^ this expression is a value, not a location that the caller can write to
    }
}
