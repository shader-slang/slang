//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK): -no-codegen

// A class object is created only by `new`, which calls a constructor that allocates the object,
// and a class reference is never null. An initializer list, a constructor call without `new`,
// and a variable declared without an initializer would each produce a reference to no object,
// so they are rejected. An optional reference is `none` or refers to an object, so a variable
// that holds one is not left uninitialized either.
// `tests/diagnostics/class-reference-initialization.slang` covers fields and `out` parameters,
// which constructors and functions must assign.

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

// The synthesized member-wise constructor of `Holder` has a `counter` parameter without a default
// value, because a class reference has no default.
struct Holder
/*CHECK:
       ^ candidate: Holder.init(Counter)
*/
{
    Counter counter;
}

// An explicit default constructor initializes the class reference, so a variable of this type
// is default-constructed when it has no initializer.
struct HolderWithDefault
{
    Counter counter;
    __init() { counter = new Counter(); }
}

// The default constructor of `Optional` initializes a single optional reference to `none`, as it
// does for the `counter` field here, but a struct with only synthesized constructors is not
// default-constructed implicitly.
struct OptionalHolder
{
    Optional<Counter> counter;
    int count;
}

// A generic constructor is an explicit constructor, so the class gets no default constructor.
class WithGenericInit
{
    int value;
    __init<T>(T input) { value = 7; }
    /*CHECK:
    ^^^^^^ see declaration of WithGenericInit.init<T>
    */
}

// A static member has no constructor to initialize it, so it needs an initializer, while an
// instance field is checked against the constructors of its type.
struct WithStaticMember
{
    static Counter missing;
//CHECK:           ^^^^^^^ a variable that holds a class reference must be initialized
//CHECK:           ^^^^^^^ variable 'missing' of type 'Counter' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent
    static Counter shared = new Counter();
    int value;
}

// A global shader parameter gets its value from the application, so it needs no initializer.
// Type layout rejects a class shader parameter, which is outside this `-no-codegen` test.
Counter shaderParameter;

static Counter global;
//CHECK:       ^^^^^^ a variable that holds a class reference must be initialized
//CHECK:       ^^^^^^ variable 'global' of type 'Counter' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent

static Optional<Counter> globalOptionals[2];
//CHECK:                 ^^^^^^^^^^^^^^^ a variable that holds an optional class reference must be initialized
//CHECK:                 ^^^^^^^^^^^^^^^ variable 'globalOptionals' of type 'Optional<Counter>[2]' holds an optional class reference, which is neither 'none' nor a reference to an object until it is initialized; add an initializer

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
            ^^^^^^^^^^^^^ a variable that holds a class reference must be initialized
            ^^^^^^^^^^^^^ variable 'uninitialized' of type 'Counter' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent
    */
    WithInit uninitializedWithInit;
    /*CHECK:
             ^^^^^^^^^^^^^^^^^^^^^ a variable that holds a class reference must be initialized
             ^^^^^^^^^^^^^^^^^^^^^ variable 'uninitializedWithInit' of type 'WithInit' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent
    */

    // An array or a struct that holds a class reference needs an initializer as well.
    Counter counters[2];
    /*CHECK:
            ^^^^^^^^ a variable that holds a class reference must be initialized
            ^^^^^^^^ variable 'counters' of type 'Counter[2]' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent
    */
    Holder uninitializedHolder;
    /*CHECK:
           ^^^^^^^^^^^^^^^^^^^ a variable that holds a class reference must be initialized
           ^^^^^^^^^^^^^^^^^^^ variable 'uninitializedHolder' of type 'Holder' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent
    */
    Holder holderFromEmptyList = {};
    /*CHECK:
                                 ^ not enough arguments to call
                                 ^ not enough arguments to call (got 0, expected 1)
    */

    // An array, a tuple or a struct of optional references has no default constructor that
    // would make its references `none`, so it needs an initializer as well.
    Optional<Counter> optionalCounters[2];
    /*CHECK:
                      ^^^^^^^^^^^^^^^^ a variable that holds an optional class reference must be initialized
                      ^^^^^^^^^^^^^^^^ variable 'optionalCounters' of type 'Optional<Counter>[2]' holds an optional class reference, which is neither 'none' nor a reference to an object until it is initialized; add an initializer
    */
    OptionalHolder uninitializedOptionalHolder;
    /*CHECK:
                   ^^^^^^^^^^^^^^^^^^^^^^^^^^^ a variable that holds an optional class reference must be initialized
                   ^^^^^^^^^^^^^^^^^^^^^^^^^^^ variable 'uninitializedOptionalHolder' of type 'OptionalHolder' holds an optional class reference, which is neither 'none' nor a reference to an object until it is initialized; add an initializer
    */
    Tuple<Optional<Counter>, int> optionalTuple;
    /*CHECK:
                                  ^^^^^^^^^^^^^ a variable that holds an optional class reference must be initialized
                                  ^^^^^^^^^^^^^ variable 'optionalTuple' of type 'Tuple<Optional<Counter>, int>' holds an optional class reference, which is neither 'none' nor a reference to an object until it is initialized; add an initializer
    */

    // A type that holds both kinds is reported for its required reference: the second `Holder`
    // is one even though the first occurrence of the same struct is optional.
    Tuple<Optional<Holder>, Holder> mixedTuple;
    /*CHECK:
                                    ^^^^^^^^^^ a variable that holds a class reference must be initialized
                                    ^^^^^^^^^^ variable 'mixedTuple' of type 'Tuple<Optional<Holder>, Holder>' holds a class reference, which cannot be null; initialize it, or use 'Optional' for a reference that may be absent
    */

    // A class without an explicit constructor gets only a default constructor.
    let withArgument = new Counter(5);
    /*CHECK:
                       ^^^ too many arguments to call
                       ^^^ too many arguments to call (got 1, expected 0)
    */

    let withoutGenericArgument = new WithGenericInit();
    /*CHECK:
                                 ^^^ generic parameter could not be inferred
                                 ^^^ could not infer generic argument for parameter 'T'
    */

    let fine = new Counter();
    let withGenericArgument = new WithGenericInit(1);
    Holder holderFromList = { new Counter() };
    WithStaticMember withStaticMember = {};
    let alsoFine = new WithInit();
    let holder = Holder(new Counter());
    HolderWithDefault defaultConstructed;
    Optional<Counter> absent;
    Counter counterPair[2] = { new Counter(), new Counter() };
    Optional<Counter> optionalPair[2] = { none, none };
    OptionalHolder optionalHolder = {};
    Tuple<Optional<Counter>, int> initializedTuple = Tuple<Optional<Counter>, int>(none, 1);
}
