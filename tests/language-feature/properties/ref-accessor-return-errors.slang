//TEST:SIMPLE(diag=CHECK):

// Checks what a `ref` accessor may return. The caller writes through the returned location
// after the accessor has returned, so the location has to be storage that still exists then:
// a value, or a local variable or a parameter of the accessor, is rejected.

// The object that `Holder` refers to.
class Storage
{
    int value = 0;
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

    // A value is no location at all.
    property int sum
    {
        get { return stored; }

        [mutating]
        ref
        {
            return stored + 1;
//CHECK:                  ^ a 'ref' accessor must return a storage location
//CHECK:                  ^ this expression does not name a storage location that can be written
        }
    }

    // Without `[mutating]`, `this` is immutable and so are its fields.
    property int immutable
    {
        get { return stored; }
        ref { return stored; }
//CHECK:             ^^^^^^ a 'ref' accessor must return a storage location
//CHECK:             ^^^^^^ this expression does not name a storage location that can be written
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
}
