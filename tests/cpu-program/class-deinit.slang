//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks when an object of a class that declares `__deinit` is destroyed, and what destroying
// it does. `Guard` prints when it is created and when its deinitializer runs, and every case
// prints what it does in between, so the expected output is the order of the events. `main`
// prints the number of instances that are alive once the cases that release every object are
// done, which must be zero.
//
// `class-deinit-escape.slang` checks the error for a deinitializer that stores `this`,
// `class-deinit-import.slang` a class that another module defines, and `class-deinit-ir.slang`
// the instructions that the compiler generates.

__extern_cpp int64_t _slang_rt_get_live_object_count();

int64_t liveObjectCount()
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "slang_getLiveObjectCount()";
    case llvm:
        return _slang_rt_get_live_object_count();
    }
}

static int gDeinitCount = 0;

class Guard
{
    int id;

    __init(int i)
    {
        id = i;
        printf("  init %d\n", id);
    }

    __deinit
    {
        gDeinitCount++;
        printf("  deinit %d\n", id);
    }

    int getId()
    {
        return id;
    }
}

// ## Local variables

// The variables of a scope are released when the scope ends, the one declared last first.
[noinline]
void testScopeEnd()
{
    let a = new Guard(1);
    let b = new Guard(2);
    printf("  work\n");
}

// A variable is released where a `defer` statement after its declaration would run.
[noinline]
void testDefer()
{
    let a = new Guard(1);
    defer { printf("  defer A\n"); }
    let b = new Guard(2);
    defer { printf("  defer B\n"); }
    printf("  work\n");
}

// The operand of a `return` is evaluated before the variables are released.
[noinline]
int testReturnOperand()
{
    let a = new Guard(1);
    return gDeinitCount;
}

// Returning a variable hands its reference to the caller, so the object is not destroyed.
[noinline]
Guard makeGuard(int id)
{
    let g = new Guard(id);
    printf("  made %d\n", g.id);
    return g;
}

[noinline]
void testReturnedVariable()
{
    let g = makeGuard(1);
    printf("  work\n");
}

// An assignment evaluates its right-hand side, stores the result, and then releases what the
// variable held before, also when the variable is written in parentheses.
[noinline]
void testAssignment()
{
    var g = new Guard(1);
    printf("  before assignment\n");
    g = new Guard(2);
    printf("  after assignment\n");
    (g) = new Guard(3);
    printf("  after parenthesized assignment\n");
}

// Assigning one variable to another releases only what the target held. Assigning a variable
// to itself destroys nothing.
[noinline]
void testAssignmentFromVariable()
{
    var a = new Guard(1);
    var b = new Guard(2);
    printf("  before assignment\n");
    a = b;
    printf("  after assignment\n");
    a = a;
    printf("  after self assignment\n");
}

struct Pair
{
    Guard first;
    Guard second;
}

// Assigning to a field or an element of a variable releases what that part held.
[noinline]
void testPartialAssignment()
{
    Pair pair = Pair(new Guard(1), new Guard(2));
    Guard list[2] = { new Guard(3), new Guard(4) };
    printf("  before assignment\n");
    pair.second = new Guard(5);
    list[0] = new Guard(6);
    printf("  after assignment\n");
}

// An optional variable releases its object when it is assigned `none`, or else when the scope
// ends. An optional variable that is `none` holds nothing to release.
[noinline]
void testOptional(bool some)
{
    Optional<Guard> cleared = none;
    Optional<Guard> kept = none;
    if (some)
    {
        cleared = new Guard(1);
        kept = new Guard(2);
    }
    printf("  work\n");
    cleared = none;
    printf("  after none\n");
}

// Each assignment in a branch releases the previous object before the code after it runs.
[noinline]
int testAssignmentInBranches(bool first)
{
    var g = new Guard(1);
    int result = 0;
    if (first)
    {
        g = new Guard(2);
        result = gDeinitCount;
    }
    else
    {
        g = new Guard(3);
        result = gDeinitCount;
    }
    return result;
}

// Two variables that refer to one object keep it alive until both are released.
[noinline]
void testCopies()
{
    let a = new Guard(1);
    {
        let b = a;
        printf("  inner work\n");
    }
    printf("  outer work\n");
}

// ## Global variables and fields

class Slot
{
    Optional<Watcher> watcher;

    __init()
    {
        watcher = none;
    }
}

static Optional<Watcher> gWatcher = none;
static Optional<Slot> gSlot = none;

// The deinitializer of a `Watcher` prints what `gWatcher` and the field of `gSlot` hold while
// it runs.
class Watcher
{
    int id;

    __init(int i)
    {
        id = i;
    }

    __deinit
    {
        int globalId = 0;
        if (let watcher = gWatcher)
            globalId = watcher.id;
        int fieldId = 0;
        if (let slot = gSlot)
        {
            if (let watcher = slot.watcher)
                fieldId = watcher.id;
        }
        printf("  deinit watcher %d, global %d, field %d\n", id, globalId, fieldId);
    }
}

// An assignment to a global variable or to a field stores the new value before it releases
// the old one, so the deinitializer of the old object finds the new value there.
[noinline]
void testStoredValue()
{
    gWatcher = new Watcher(1);
    gWatcher = new Watcher(2);
    printf("  after global assignment\n");
    gWatcher = none;
    printf("  after global none\n");

    let slot = new Slot();
    gSlot = slot;
    slot.watcher = new Watcher(3);
    slot.watcher = new Watcher(4);
    printf("  after field assignment\n");
    slot.watcher = none;
    printf("  after field none\n");
    gSlot = none;
}

// ## Scopes

// A block is a scope, and so is each iteration of a loop body, whether the iteration ends
// normally, with `continue`, or with `break`.
[noinline]
void testNestedScopes(int count)
{
    let outer = new Guard(1);
    {
        let inner = new Guard(2);
        printf("  inner work\n");
    }
    printf("  outer work\n");
    for (int i = 0; i < count; i++)
    {
        let perIteration = new Guard(10 + i);
        if (i == 0)
            continue;
        printf("  iteration %d\n", i);
        if (i == 2)
            break;
    }
    printf("  after loop\n");
}

// A `return` releases the variables of every scope it leaves, the innermost scope first.
[noinline]
int testEarlyReturn(bool early)
{
    let a = new Guard(1);
    {
        let b = new Guard(2);
        if (early)
        {
            let c = new Guard(3);
            return 1;
        }
        printf("  not early\n");
    }
    let d = new Guard(4);
    return 2;
}

// A variable that a `for` statement declares lives until the loop is left.
[noinline]
void testForInitializer()
{
    for (Guard g = new Guard(5); g.id < 7; g = new Guard(g.id + 1))
    {
        printf("  body %d\n", g.id);
    }
    printf("  after loop\n");
}

[noinline]
Optional<Guard> maybeGuard(int id)
{
    if (id > 0)
        return new Guard(id);
    return none;
}

// The object that `if (let ...)` tests is released when the `if` statement ends.
[noinline]
void testIfLet(int id)
{
    if (let g = maybeGuard(id))
    {
        printf("  has %d\n", g.id);
    }
    else
    {
        printf("  none\n");
    }
    printf("  after if\n");
}

[noinline]
void testWhileAndSwitch(int which)
{
    int i = 0;
    while (i < 2)
    {
        let g = new Guard(20 + i);
        i++;
    }
    printf("  after while\n");
    switch (which)
    {
    case 0:
        {
            let g = new Guard(30);
            printf("  case 0\n");
            break;
        }
    default:
        {
            let g = new Guard(31);
            printf("  default\n");
        }
    }
    printf("  after switch\n");
}

// The variables of a function that the compiler inlines are released where the function
// would have returned.
[ForceInline]
void inlinedCallee()
{
    let g = new Guard(40);
    printf("  callee work\n");
}

[noinline]
void testInlinedCallee()
{
    inlinedCallee();
    printf("  caller work\n");
}

// ## Errors

enum GuardError
{
    Failed,
}

[noinline]
void mayThrow(bool fail) throws GuardError
{
    if (fail)
        throw GuardError.Failed;
}

// An error that leaves a function releases the variables on its way out.
[noinline]
void testThrow(bool fail) throws GuardError
{
    let a = new Guard(1);
    defer { printf("  defer\n"); }
    let b = new Guard(2);
    try mayThrow(fail);
    printf("  not thrown\n");
}

// A variable of a `do` body is released where a `defer` in that body would run: when control
// leaves the body, which is at its end, or before the handler runs when an error leaves it.
[noinline]
void testDoCatch(bool fail)
{
    do
    {
        let inner = new Guard(3);
        try mayThrow(fail);
        printf("  not thrown\n");
    }
    catch (GuardError e)
    {
        let handler = new Guard(4);
        printf("  caught\n");
    }
    printf("  after do\n");
}

// ## Temporaries and parameters

[noinline]
void useGuard(Guard g)
{
    printf("  use %d\n", g.id);
}

// A value that no variable holds is a temporary. It is released when the full expression that
// created it has been evaluated: before the next statement runs, and before the body of an
// `if` whose condition created it. A temporary that is an argument stays alive for the whole
// call.
[noinline]
void testTemporaries()
{
    useGuard(new Guard(1));
    printf("  after call\n");
    useGuard(makeGuard(5));
    printf("  after call with the result of a call\n");
    makeGuard(2);
    printf("  after ignored result\n");
    int id = makeGuard(3).getId();
    printf("  after method call %d\n", id);
    if (makeGuard(4).getId() > 0)
        printf("  in body\n");
}

[noinline]
int useId(int id)
{
    printf("  use id %d\n", id);
    return id;
}

// Every read of `fresh` and every subscript creates an object.
struct GuardSource
{
    int first;

    property Guard fresh
    {
        get { return new Guard(first); }
    }

    __subscript(int offset) -> Guard
    {
        get { return new Guard(first + offset); }
    }
}

[noinline]
int idOrDefault(int id = makeGuard(6).id)
{
    printf("  in callee\n");
    return id;
}

// A temporary stays alive until the end of the full expression, also when its last use comes
// earlier: `useId` runs after the id has been read from the object, and before the object is
// destroyed. The temporaries of a full expression are released in the reverse order of their
// creation. The object that a `new` expression creates, the value that a getter returns and
// the value of a default argument are temporaries like the result of any other call.
[noinline]
void testTemporariesUntilEndOfFullExpression()
{
    useId(makeGuard(1).id);
    printf("  after field of a temporary\n");
    useId((new Guard(7)).id);
    printf("  after field of a new object\n");
    useId(Pair(new Guard(8), new Guard(9)).second.id);
    printf("  after field of a new struct\n");
    useId(makeGuard(2).getId() + makeGuard(3).getId());
    printf("  after two temporaries\n");
    let source = GuardSource(4);
    useId(source.fresh.id + source[1].id);
    printf("  after property and subscript\n");
    useId(idOrDefault());
    printf("  after default argument\n");
}

// The initial value of a variable and an assignment are full expressions. The variable takes
// over the value that it is given, which is therefore no temporary. An assignment releases the
// old value of the variable before the temporaries of the statement are released.
[noinline]
void testTemporariesOfInitializersAndAssignments()
{
    let first = makeGuard(makeGuard(1).id + 1);
    printf("  declared %d\n", first.id);
    var second = makeGuard(makeGuard(3).id + 1);
    printf("  declared %d\n", second.id);
    second = makeGuard(makeGuard(5).id + 1);
    printf("  assigned %d\n", second.id);
    static int id = useId(makeGuard(7).id);
    printf("  static %d\n", id);
}

// The temporaries of the operand of `return` are released once the value to return has been
// computed, which is before the `defer` statements run and the variables are released. A
// statement in the body of a `defer` is a full expression of its own.
[noinline]
int testTemporaryOfReturnOperand()
{
    let local = new Guard(1);
    defer { useId(makeGuard(5).id); printf("  deferred\n"); }
    return useId(makeGuard(2).id);
}

[noinline]
GuardError errorFor(int id)
{
    printf("  error for %d\n", id);
    return GuardError.Failed;
}

// The same holds for the operand of `throw`.
[noinline]
void testTemporaryOfThrowOperand() throws GuardError
{
    let local = new Guard(3);
    throw errorFor(makeGuard(4).id);
}

// An error source whose `error` property prints when its getter runs. The property has a
// setter as well, which makes lowering defer the call of the getter to the place that needs
// the value.
struct ErrorSource
{
    int code;

    property GuardError error
    {
        get
        {
            printf("  error of %d\n", code);
            return GuardError.Failed;
        }
        set
        {
            code = 0;
        }
    }
}

// The operand of `throw` is evaluated once, as part of the full expression: a property that
// the operand reads runs its getter one time.
[noinline]
void testPropertyAsThrowOperand() throws GuardError
{
    ErrorSource source;
    source.code = 7;
    throw source.error;
}

// The condition of `if`, `while`, `do`, `for` and `switch`, and the step of a `for`, are full
// expressions: their temporaries are released before the body or the next iteration runs.
[noinline]
void testTemporariesOfConditions()
{
    if (useId(makeGuard(1).id) > 0)
        printf("  if body\n");
    int count = 0;
    while (useId(makeGuard(10 + count).id) < 11)
    {
        printf("  while body\n");
        count++;
    }
    do
    {
        printf("  do body\n");
    } while (useId(makeGuard(20).id) < 0);
    for (int i = 0; useId(makeGuard(30 + i).id) < 31; i += useId(makeGuard(1).id))
        printf("  for body\n");
    switch (useId(makeGuard(40).id))
    {
    case 40:
        printf("  case\n");
        break;
    default:
        break;
    }
}

// An operand of `?:`, `&&` or `||` that is not evaluated creates no temporary. The temporaries
// of one that is evaluated are released like every other temporary, when the full expression
// has been evaluated, whether the type of the temporary is a class or an `Optional`. A full
// expression in a loop starts every iteration without temporaries.
[noinline]
void testTemporariesOfConditionalOperands(bool flag)
{
    useId(flag ? makeGuard(1).id : 0);
    printf("  after ?:\n");
    if (flag && useId(makeGuard(2).id) > 0 && useId(3) > 0)
        printf("  in body\n");
    printf("  after &&\n");
    if (flag || useId(makeGuard(4).id) > 0)
        printf("  in body\n");
    printf("  after ||\n");
    useId(flag ? (flag ? makeGuard(5).id : 0) : useId(makeGuard(6).id));
    printf("  after nested ?:\n");
    useId(flag ? (maybeGuard(7).hasValue ? 1 : 0) : 0);
    printf("  after optional\n");
    for (int i = 0; i < 3; i++)
        useId(flag && i == 1 ? makeGuard(8).id : i);
    printf("  after loop\n");
}

// The object that an operand of `?:` creates is a temporary of the full expression, also when
// it is the value of the `?:`. A caller or a variable that takes the value over keeps the
// object alive after that.
[noinline]
Guard pickGuard(bool flag, Guard other)
{
    useId((flag ? makeGuard(1) : other).id);
    printf("  after ?:\n");
    return flag ? makeGuard(2) : other;
}

[noinline]
void testValueOfConditionalOperands()
{
    let other = new Guard(9);
    let made = pickGuard(true, other);
    printf("  picked %d\n", made.id);
    let same = pickGuard(false, other);
    printf("  picked %d\n", same.id);
}

[noinline]
int idOrThrow(int id, bool fail) throws GuardError
{
    if (fail)
        throw GuardError.Failed;
    return id;
}

[noinline]
Guard makeGuardOrThrow(int id, bool fail) throws GuardError
{
    if (fail)
        throw GuardError.Failed;
    return makeGuard(id);
}

// The result of a `try` call is a temporary like the result of any other call. When a call
// throws, the temporaries that the full expression has created so far are released on the way
// out.
[noinline]
void testTemporariesAndErrors(bool fail) throws GuardError
{
    useId((try makeGuardOrThrow(3, false)).id);
    printf("  after try\n");
    useId(makeGuard(1).id + try idOrThrow(2, fail));
    printf("  no error\n");
}

[noinline]
int countValues<each T>(expand each T values)
{
    return countof(T);
}

// The pattern of an `expand` is evaluated once for each element of the pack. The temporaries
// that each evaluation creates are temporaries of the full expression that contains the
// `expand`, whether the pattern uses them up or they are the elements themselves.
[noinline]
void testTemporariesOfExpand<each T : IInteger>(expand each T ids)
{
    useId(countValues(expand makeGuard((each ids).toInt()).id));
    printf("  after ids of temporaries\n");
    useId(countValues(expand makeGuard((each ids).toInt())));
    printf("  after temporaries as elements\n");
}

[noinline]
Pair makePair(int id)
{
    return Pair(new Guard(id), new Guard(id + 1));
}

[noinline]
Tuple<int, Guard> makeGuardTuple(int id)
{
    return makeTuple(id, new Guard(id));
}

[noinline]
Guard[2] makeGuardArray(int id)
{
    Guard guards[2] = { new Guard(id), new Guard(id + 1) };
    return guards;
}

struct Entry
{
    int count;
    Optional<Pair> pair;
}

[noinline]
Entry makeEntry(int id)
{
    return Entry(2, makePair(id));
}

// A temporary of a struct, a tuple, an array or an `Optional` type keeps every object that
// it refers to alive until the end of the full expression.
[noinline]
void testTemporariesOfAggregateTypes()
{
    useId(makePair(1).first.id);
    printf("  after struct\n");
    useId(makeGuardTuple(3)._1.id);
    printf("  after tuple\n");
    useId(makeGuardArray(4)[1].id);
    printf("  after array\n");
    useId(maybeGuard(6).value.id);
    printf("  after optional\n");
    useId(makeEntry(7).count);
    printf("  after nested struct\n");
}

// The rules are the same in generic code, where the type of a temporary is an associated type.
[noinline]
int areaOfTemporaries<F : IShapeFactory>(F factory, bool flag)
{
    return useId(factory.make(2).area()) + useId(flag ? factory.make(3).area() : 0);
}

[noinline]
void replaceThroughOut(out Guard g)
{
    g = new Guard(9);
}

[noinline]
void replaceThroughInout(inout Guard g)
{
    printf("  replacing %d\n", g.id);
    g = new Guard(g.id + 1);
    printf("  replaced\n");
}

// A function does not release its parameters: the caller keeps the argument. A store through
// an `inout` parameter releases what the caller's variable held, and the caller releases what
// the argument of an `out` parameter holds before the call.
[noinline]
void testParameters()
{
    Guard g = new Guard(8);
    useGuard(g);
    printf("  after borrow\n");
    replaceThroughOut(g);
    printf("  after out %d\n", g.id);
    replaceThroughInout(g);
    printf("  after inout %d\n", g.id);
}

class Box
{
    Guard guard;

    __init(int id)
    {
        guard = new Guard(id);
    }
}

[noinline]
void replaceGuardOfBox(Box box, Guard g)
{
    box.guard = new Guard(g.id + 1);
    printf("  still %d\n", g.id);
}

// An argument stays alive for the whole call, even when the call overwrites the field that
// the argument was read from.
[noinline]
void testArguments()
{
    let box = new Box(1);
    replaceGuardOfBox(box, box.guard);
    printf("  after call\n");
}

// A parameter that a function receives by value is a local variable of the function, declared
// before the variables of the body. What the function stores in it is released when the
// function returns: after the variables of the body, and the last parameter first.
[noinline]
void assignParameters(Pair first, Pair second)
{
    let local = new Guard(60);
    first.first = new Guard(61);
    second = Pair(new Guard(62), new Guard(63));
    printf("  end of body\n");
}

[noinline]
int assignParameterAndReturn(Pair pair, bool early)
{
    pair.first = new Guard(64);
    if (early)
        return pair.first.id;
    let local = new Guard(65);
    return pair.first.id + local.id;
}

[noinline]
void assignParameterAndThrow(Pair pair) throws GuardError
{
    pair.second = new Guard(66);
    try mayThrow(true);
    printf("  not thrown\n");
}

[noinline]
void testAssignedParameters()
{
    Pair pair = Pair(new Guard(51), new Guard(52));
    assignParameters(pair, pair);
    printf("  after call\n");
    printf("  returned %d\n", assignParameterAndReturn(pair, true));
    printf("  returned %d\n", assignParameterAndReturn(pair, false));
    do
    {
        try assignParameterAndThrow(pair);
    }
    catch (GuardError e)
    {
        printf("  caught\n");
    }
}

// ## Variables of generic and interface types

interface IShape
{
    int area();
}

class Square : IShape
{
    int side;

    __init(int s)
    {
        side = s;
    }

    int area()
    {
        return side * side;
    }

    __deinit
    {
        printf("  deinit square %d\n", side);
    }
}

interface IShapeFactory
{
    associatedtype Shape : IShape;
    Shape make(int side);
}

struct SquareFactory : IShapeFactory
{
    typealias Shape = Square;

    Square make(int side)
    {
        return new Square(side);
    }
}

// A variable or a by-value parameter whose type depends on a generic parameter is released like
// any other: at the end of its scope, and when it is assigned.
[noinline]
void useAssociatedType<F : IShapeFactory>(F factory, F.Shape shape)
{
    F.Shape first = factory.make(1);
    let second = factory.make(2);
    printf("  area %d\n", first.area());
    first = factory.make(3);
    printf("  after assignment\n");
    shape = factory.make(4);
    printf("  end of body\n");
}

// `old` is not used after its declaration, and still holds the object that `slot` referred to
// until the function returns.
[noinline]
void replace<T>(inout T slot, T replacement)
{
    T old = slot;
    slot = replacement;
    printf("  end of body\n");
}

interface ILockable
{
    associatedtype Lock;
    Lock lock();
}

class MutexLock
{
    __init()
    {
        printf("  lock\n");
    }

    __deinit
    {
        printf("  unlock\n");
    }
}

struct Mutex : ILockable
{
    typealias Lock = MutexLock;

    MutexLock lock()
    {
        return new MutexLock();
    }
}

struct NoLock
{
}

struct Unlocked : ILockable
{
    typealias Lock = NoLock;

    NoLock lock()
    {
        return NoLock();
    }
}

// A guard whose type the function does not know keeps the lock until the end of the scope, even
// though nothing uses the guard. The same function works for a lock type that holds no
// reference.
[noinline]
void runLocked<M : ILockable>(M mutex, M other)
{
    let guard = mutex.lock();
    mutex = other;
    printf("  critical section\n");
}

// A variable of a type parameter needs no initializer. Its first assignment replaces no object,
// and a path that leaves its scope before assigning it releases none.
[noinline]
T chooseOrFallback<T>(bool useFirst, T first, T fallback)
{
    T chosen;
    if (useFirst)
    {
        chosen = first;
        printf("  assigned\n");
        return chosen;
    }
    printf("  not assigned\n");
    return fallback;
}

[noinline]
void testUnassignedGenericVariable()
{
    let first = new Guard(72);
    let fallback = new Guard(73);
    printf("  chose %d\n", chooseOrFallback(true, first, fallback).id);
    printf("  chose %d\n", chooseOrFallback(false, first, fallback).id);
}

[noinline]
void testGenericVariables()
{
    SquareFactory factory;
    useAssociatedType(factory, factory.make(9));
    printf("  after call\n");

    var g = new Guard(70);
    replace(g, new Guard(71));
    printf("  after replace %d\n", g.id);

    Mutex mutex;
    runLocked(mutex, mutex);
    printf("  after locked\n");
    Unlocked unlocked;
    runLocked(unlocked, unlocked);
    printf("  after unlocked\n");
}

// A variable of an interface type is released like any other.
[noinline]
void testInterfaceVariables()
{
    IShape first = new Square(5);
    IShape second = new Square(6);
    printf("  area %d\n", first.area());
    first = new Square(7);
    printf("  after assignment\n");
    printf("  end of scope\n");
}

// The result of a call through an interface, whose type is an associated type of the type that
// the interface value holds, is released at the end of its scope.
[noinline]
int areaOfMadeShape(IShapeFactory factory)
{
    let shape = factory.make(8);
    printf("  made a shape\n");
    return shape.area();
}

// ## Destroying an object

// Destroying an object runs its deinitializer, which can still read every field, and then
// releases the fields in the order of their declarations.
class Owner
{
    Guard first;
    Guard second;
    Guard third;

    __init(int base)
    {
        first = new Guard(base + 1);
        second = new Guard(base + 2);
        third = new Guard(base + 3);
    }

    __deinit
    {
        printf("  deinit owner of %d %d %d\n", first.id, second.id, third.id);
    }
}

[noinline]
void testFields()
{
    let owner = new Owner(0);
    printf("  work\n");
}

class Branch
{
    int id;
    Guard leaf;

    __init(int i)
    {
        id = i;
        leaf = new Guard(i * 10);
    }

    __deinit
    {
        printf("  deinit branch %d\n", id);
    }
}

class Tree
{
    Branch left;
    Branch right;

    __init()
    {
        left = new Branch(1);
        right = new Branch(2);
    }

    __deinit
    {
        printf("  deinit tree\n");
    }
}

// The release of a field destroys the object that the field held, and everything that this
// object held in turn, before the next field is released. That order holds for owners that
// are nested as shallowly as these; `testChain` covers the nesting that the runtime bounds.
[noinline]
void testNestedOwners()
{
    let tree = new Tree();
    printf("  work\n");
}

// A field or a variable of a struct, a tuple, an array or an optional type releases every
// reference inside it.
class Aggregates
{
    Guard single;
    Pair pair;
    Guard list[2];
    Tuple<Guard, int, Guard> tuple;
    Optional<Guard> maybe;

    __init()
    {
        single = new Guard(1);
        pair = Pair(new Guard(2), new Guard(3));
        list = { new Guard(4), new Guard(5) };
        tuple = makeTuple(new Guard(6), 0, new Guard(7));
        maybe = new Guard(8);
    }
}

[noinline]
void testAggregateFields()
{
    let aggregates = new Aggregates();
    printf("  work\n");
}

[noinline]
void testAggregateVariables()
{
    Pair pair = Pair(new Guard(1), new Guard(2));
    Guard list[3] = { new Guard(3), new Guard(4), new Guard(5) };
    let tuple = makeTuple(new Guard(6), 0, new Guard(7));
    printf("  work\n");
}

class Tracked
{
    int value;

    __init(int v)
    {
        value = v;
    }

    [noinline]
    int twice()
    {
        return value * 2;
    }

    // The deinitializer may use `this` like any method does, and may even store it, as long
    // as no reference to the object is left when it returns. The global variable holds one
    // for the duration of the call, so the count of the object goes up and down again while
    // the object is being destroyed, and the object is still destroyed once.
    __deinit
    {
        gBeingDestroyed = this;
        printf(
            "  deinit tracked %d %d %d\n",
            valueOfObjectBeingDestroyed(),
            twice(),
            readThroughCopy(this));
        gBeingDestroyed = none;
    }
}

static Optional<Tracked> gBeingDestroyed = none;

[noinline]
int valueOfObjectBeingDestroyed()
{
    if (let tracked = gBeingDestroyed)
        return tracked.value;
    return -1;
}

[noinline]
int readThroughCopy(Tracked tracked)
{
    Tracked copy = tracked;
    return copy.value;
}

[noinline]
void testThisInDeinit()
{
    let tracked = new Tracked(21);
    printf("  work\n");
}

// A deinitializer can release other objects. At a nesting as shallow as this one, they are
// destroyed before the deinitializer goes on.
class Parent
{
    Guard child;

    __init(int id)
    {
        child = new Guard(id);
    }

    __deinit
    {
        printf("  deinit parent of %d\n", child.id);
        child = new Guard(child.id + 100);
        printf("  deinit parent done\n");
    }
}

[noinline]
void testReleaseInDeinit()
{
    let parent = new Parent(1);
    printf("  work\n");
}

class Link
{
    int id;
    Optional<Link> next;

    __init(int i)
    {
        id = i;
        next = none;
    }

    // The deinitializer hands `this` to an object that it releases again. Deep inside a long
    // chain the host runtime puts off the destruction of that object, and catches up on it
    // before it checks that the deinitializer left no reference to the link behind.
    __deinit
    {
        gDeinitCount++;
        let visitor = new LinkVisitor(this);
        if (visitor.visited.id < 3)
            printf("  deinit link %d\n", id);
    }
}

class LinkVisitor
{
    Link visited;

    __init(Link link)
    {
        visited = link;
    }
}

[noinline]
Link makeChain(int length)
{
    Link head = new Link(length - 1);
    for (int i = length - 2; i >= 0; i--)
    {
        Link link = new Link(i);
        link.next = head;
        head = link;
    }
    return head;
}

// An object is destroyed before the objects that only it refers to, and a chain of any length
// is destroyed completely by the release of its head.
[noinline]
void testChain(int length)
{
    int before = gDeinitCount;
    {
        let head = makeChain(length);
        printf("  built\n");
    }
    printf("  deinitializers: %d\n", gDeinitCount - before);
}

// ## COM references

[COM("3E9B7C52-4A1D-4F6E-9B0A-7C2D5E8F1A34")]
interface ICounter
{
    int getValue();
}

class Counter : ICounter
{
    int value;

    __init(int v)
    {
        value = v;
    }

    int getValue()
    {
        return value;
    }

    __deinit
    {
        printf("  deinit counter %d\n", value);
    }
}

[noinline]
ICounter makeCounter(int value)
{
    return new Counter(value);
}

// The release of the last COM reference to an object destroys the object.
[noinline]
void testComReference()
{
    ICounter counter = makeCounter(7);
    printf("  value %d\n", counter.getValue());
}

class CounterHolder
{
    ICounter counter;
    int tag;

    __init(int v)
    {
        counter = makeCounter(v);
        tag = v;
    }
}

// Destroying an object that holds a COM reference can run a deinitializer, so a variable that
// refers to such an object keeps it until the scope ends.
[noinline]
void testComField()
{
    let holder = new CounterHolder(8);
    printf("  work\n");
}

// ## Objects that are never destroyed

class Ring
{
    Optional<Ring> other;

    __init()
    {
        other = none;
    }

    __deinit
    {
        printf("  deinit ring\n");
    }
}

// Returns the address of `ring`, which is not a reference to the object.
Ptr<void> addressOf(Ring ring)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "((void*)($0))";
    case llvm:
        __intrinsic_asm "%result = getelementptr i8, $0, i64 0";
    }
}

// The address of one of the two objects that `testCycle` leaves behind. The program holds it
// until it ends, so a leak checker finds both objects in use at that time and reports no leak,
// which lets the test run under one.
static Ptr<void> gRingAddress;

// Two objects that refer to each other are never destroyed.
[noinline]
void testCycle()
{
    let a = new Ring();
    let b = new Ring();
    a.other = b;
    b.other = a;
    gRingAddress = addressOf(a);
}

// ## Initializers of global variables

// The initial value of a global variable is a full expression, so the temporaries of an
// initializer are released when the value has been computed. The initializers run before
// `main`, so what they print comes first in the output.
static int gIdOfTemporary = useId(makeGuard(70).getId());
static bool gConditionalOperand = gIdOfTemporary == 70 && useId(makeGuard(71).getId()) == 71;

// A global variable takes over the result of the call that initializes it, and one that is
// initialized from another variable holds a reference of its own.
static Optional<Guard> gFirst = makeGuard(72);
static Optional<Guard> gSecond = gFirst;

void testGlobalVariables()
{
    printf("  id of the temporary: %d\n", gIdOfTemporary);
    printf("  conditional operand: %d\n", int(gConditionalOperand));
    gFirst = none;
    printf("  the second variable keeps the object alive\n");
    gSecond = none;
}

static Optional<Guard> gGuard = none;

export __extern_cpp int main()
{
    printf("scope end\n");
    testScopeEnd();
    printf("defer\n");
    testDefer();
    printf("return operand\n");
    int before = gDeinitCount;
    int seen = testReturnOperand();
    printf("  deinitializers before the return: %d, after: %d\n", seen - before, gDeinitCount - before);
    printf("returned variable\n");
    testReturnedVariable();
    printf("assignment\n");
    testAssignment();
    printf("assignment from variable\n");
    testAssignmentFromVariable();
    printf("partial assignment\n");
    testPartialAssignment();
    printf("optional\n");
    testOptional(false);
    testOptional(true);
    printf("assignment in branches\n");
    before = gDeinitCount;
    seen = testAssignmentInBranches(true);
    printf("  deinitializers before the read: %d\n", seen - before);
    before = gDeinitCount;
    seen = testAssignmentInBranches(false);
    printf("  deinitializers before the read: %d\n", seen - before);
    printf("copies\n");
    testCopies();
    printf("stored value\n");
    testStoredValue();
    printf("nested scopes\n");
    testNestedScopes(5);
    printf("early return\n");
    testEarlyReturn(true);
    testEarlyReturn(false);
    printf("for initializer\n");
    testForInitializer();
    printf("if let\n");
    testIfLet(1);
    testIfLet(0);
    printf("while and switch\n");
    testWhileAndSwitch(0);
    testWhileAndSwitch(1);
    printf("inlined callee\n");
    testInlinedCallee();
    printf("throw\n");
    do
    {
        try testThrow(false);
        try testThrow(true);
    }
    catch (GuardError e)
    {
        printf("  caught\n");
    }
    printf("do catch\n");
    testDoCatch(false);
    testDoCatch(true);
    printf("temporaries\n");
    testTemporaries();
    printf("temporaries until the end of the full expression\n");
    testTemporariesUntilEndOfFullExpression();
    printf("temporaries of initializers and assignments\n");
    testTemporariesOfInitializersAndAssignments();
    printf("temporaries of return and throw\n");
    printf("  returned %d\n", testTemporaryOfReturnOperand());
    do
    {
        try testTemporaryOfThrowOperand();
    }
    catch (GuardError e)
    {
        printf("  caught\n");
    }
    do
    {
        try testPropertyAsThrowOperand();
    }
    catch (GuardError e)
    {
        printf("  caught\n");
    }
    printf("temporaries of conditions\n");
    testTemporariesOfConditions();
    printf("temporaries of conditional operands\n");
    testTemporariesOfConditionalOperands(true);
    testTemporariesOfConditionalOperands(false);
    testValueOfConditionalOperands();
    printf("temporaries and errors\n");
    do
    {
        try testTemporariesAndErrors(false);
        try testTemporariesAndErrors(true);
    }
    catch (GuardError e)
    {
        printf("  caught\n");
    }
    printf("temporaries of expand\n");
    testTemporariesOfExpand(1, 2, 3);
    testTemporariesOfExpand();
    printf("temporaries of aggregate types\n");
    testTemporariesOfAggregateTypes();
    printf("temporaries in generic code\n");
    printf("  area %d\n", areaOfTemporaries(SquareFactory(), true));
    printf("parameters\n");
    testParameters();
    printf("arguments\n");
    testArguments();
    printf("assigned parameters\n");
    testAssignedParameters();
    printf("generic variables\n");
    testGenericVariables();
    printf("unassigned generic variable\n");
    testUnassignedGenericVariable();
    printf("interface variables\n");
    testInterfaceVariables();
    printf("call through an interface\n");
    printf("  area %d\n", areaOfMadeShape(SquareFactory()));
    printf("fields\n");
    testFields();
    printf("nested owners\n");
    testNestedOwners();
    printf("aggregate fields\n");
    testAggregateFields();
    printf("aggregate variables\n");
    testAggregateVariables();
    printf("this in deinit\n");
    testThisInDeinit();
    printf("release in deinit\n");
    testReleaseInDeinit();
    printf("chain\n");
    testChain(3);
    testChain(200000);
    printf("COM reference\n");
    testComReference();
    printf("COM field\n");
    testComField();
    printf("global variables\n");
    testGlobalVariables();
    printf("live objects: %d\n", int(liveObjectCount()));

    printf("cycle\n");
    testCycle();
    printf("live objects: %d\n", int(liveObjectCount()));
    printf("address held: %d\n", gRingAddress != nullptr ? 1 : 0);
    printf("global\n");
    gGuard = new Guard(99);
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
