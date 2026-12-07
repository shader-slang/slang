//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

// A class object is created only by `new`, which calls a constructor that allocates the object.
// An initializer list, a constructor call without `new`, and a variable declared without an
// initializer would each produce a handle that refers to no object, so they are rejected.

class Counter
/*CHECK:
      ^^^^^^^ candidate: Counter.init()
*/
{
    int value = 3;
}

class WithInit
{
    int value;
    __init() { value = 1; }
}

// A field is exempt from the initializer requirement, because a constructor of its enclosing
// type assigns it. The compiler does not construct such a field implicitly either: for `next`,
// that would construct another `Node` without end.
class Node
{
    Node next;
    __init() { next = this; }
}

struct Holder
{
    Counter counter;
}

// A global shader parameter gets its value from the application, so it needs no initializer.
// Type layout rejects a class shader parameter, which is outside this `-no-codegen` test.
Counter shaderParameter;

static Counter global;
//CHECK:       ^^^^^^ a variable of class type must be initialized
//CHECK:       ^^^^^^ variable 'global' of class type 'Counter' must be initialized, for example with `new`

void use()
{
    Counter fromEmptyList = {};
    /*CHECK:
                            ^ class can only be initialized by `new`
                            ^ a class can only be initialized by a `new` clause
    */
    Counter fromList = {5};
    /*CHECK:
                       ^ class can only be initialized by `new`
                       ^ a class can only be initialized by a `new` clause
    */
    WithInit bypassingInit = {};
    /*CHECK:
                             ^ class can only be initialized by `new`
                             ^ a class can only be initialized by a `new` clause
    */
    let withoutNew = Counter();
    /*CHECK:
                            ^ class can only be initialized by `new`
                            ^ a class can only be initialized by a `new` clause
    */
    Counter uninitialized;
    /*CHECK:
            ^^^^^^^^^^^^^ a variable of class type must be initialized
            ^^^^^^^^^^^^^ variable 'uninitialized' of class type 'Counter' must be initialized, for example with `new`
    */
    WithInit uninitializedWithInit;
    /*CHECK:
             ^^^^^^^^^^^^^^^^^^^^^ a variable of class type must be initialized
             ^^^^^^^^^^^^^^^^^^^^^ variable 'uninitializedWithInit' of class type 'WithInit' must be initialized, for example with `new`
    */

    // A class without an explicit constructor gets only a default constructor.
    let withArgument = new Counter(5);
    /*CHECK:
                       ^^^ too many arguments to call
                       ^^^ too many arguments to call (got 1, expected 0)
    */

    let fine = new Counter();
    let alsoFine = new WithInit();
}
