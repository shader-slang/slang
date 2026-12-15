//TEST:SIMPLE(diag=CHECK):

// Checks that a `ref` accessor cannot return the location of one of its local variables. The
// caller writes through the returned location after the accessor has returned, so the
// location has to be storage that still exists then.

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
