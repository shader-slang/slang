//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK,exit-code=0): -no-codegen

// Each declaration here initializes every class reference it holds, so the file compiles without
// diagnostics. The file has no errors, so lowering and `checkClassReferenceInitialization` run on
// every constructor and function in it; `class-construction-requires-new.slang` covers the
// rejected forms, whose front-end errors stop compilation before lowering.

class Counter
{
    int value = 3;
}

class WithInit
{
    int value;
    __init() { value = 1; }
}

struct Holder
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

struct OptionalHolder
{
    Optional<Counter> counter;
    int count;
}

class WithGenericInit
{
    int value;
    __init<T>(T input) { value = 7; }
}

struct WithStaticMember
{
    static Counter shared = new Counter();
    int value;
}

// A global shader parameter gets its value from the application, so it needs no initializer.
Counter shaderParameter;

static Counter global = new Counter();

// A branch on a constant condition takes only one edge, so each of these constructors assigns
// `counter` on every path that it can take.
class AssignedUnderTrue
{
    Counter counter;
    __init() { if (true) counter = new Counter(); }
}

class AssignedInElseOfFalse
{
    Counter counter;
    __init()
    {
        if (false) {}
        else
            counter = new Counter();
    }
}

class AssignedInInfiniteLoop
{
    Counter counter;
    __init()
    {
        while (true)
        {
            counter = new Counter();
            break;
        }
    }
}

void use()
{
    let counter = new Counter();
    let withInit = new WithInit();
    let withGenericArgument = new WithGenericInit(1);
    Holder holderFromList = { new Counter() };
    let holder = Holder(new Counter());
    WithStaticMember withStaticMember = {};
    HolderWithDefault defaultConstructed;
    Optional<Counter> absent;
    Counter counterPair[2] = { new Counter(), new Counter() };
    Optional<Counter> optionalPair[2] = { none, none };
    OptionalHolder optionalHolder = {};
    Tuple<Optional<Counter>, int> initializedTuple = Tuple<Optional<Counter>, int>(none, 1);
}
