//TEST:EXECUTABLE(targets=cpu+llvm):

// Checks that the references to COM objects are counted where they move between Slang code and
// a COM interface: as an argument, a result, an `out` and an `inout` parameter of a COM method
// and of a `[DllImport]` function, and where Slang code holds them in a variable, a field, a
// struct and an array. Every method is implemented by a Slang class, so each call crosses the
// boundary twice, from the caller into the interface and from the interface into the class.
//
// `Counter` and `CounterFactory` print when their deinitializers run, so the expected output
// tells where the last reference to each object is released. `main` prints the number of
// objects that are alive at the end, which must be zero.
//
// `class-reference-counting.slang` checks the layout and the identity of an object behind a
// COM interface, and `com-reference-counting-ir.slang` the instructions that the compiler
// generates.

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

[COM("8D1F4C0A-52B7-4E3D-9A61-0C7E2F5B8D14")]
interface ICounter
{
    int getValue();

    // Returns the sum of the values of this counter and `other`, and keeps a reference to
    // `other`.
    int link(ICounter other);
}

[COM("B62E9A3F-7C04-4D18-8F25-6A1D3E9C0B57")]
interface ICounterFactory
{
    ICounter create(int value);
    void createInto(int value, out ICounter result);
    void exchange(int value, inout ICounter counter);
}

class Counter : ICounter
{
    int value;
    ICounter linked;

    __init(int v)
    {
        value = v;
    }

    int getValue()
    {
        return value;
    }

    int link(ICounter other)
    {
        linked = other;
        return value + other.getValue();
    }

    __deinit
    {
        printf("  deinit counter %d\n", value);
    }
}

class CounterFactory : ICounterFactory
{
    int base;

    __init(int b)
    {
        base = b;
    }

    ICounter create(int value)
    {
        return new Counter(base + value);
    }

    void createInto(int value, out ICounter result)
    {
        result = new Counter(base + value);
    }

    void exchange(int value, inout ICounter counter)
    {
        counter = new Counter(counter.getValue() + value);
    }

    __deinit
    {
        printf("  deinit factory %d\n", base);
    }
}

// Returns the reference count that an object stores at its start.
int64_t referenceCount(Counter object)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "(*(int64_t*)(void*)($0))";
    case llvm:
        __intrinsic_asm "%result = load i64, $0";
    }
}

// Returns whether `native` is the pointer that `counter` holds.
bool isSamePointer(NativeRef<ICounter> native, ICounter counter)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "((void*)($0) == (void*)($1))";
    case llvm:
        __intrinsic_asm "%result = icmp eq $0, $_1";
    }
}

[noinline]
ICounter makeCounter(int value)
{
    return new Counter(value);
}

[noinline]
ICounterFactory makeFactory(int base)
{
    return new CounterFactory(base);
}

// Converts in a separate function, so that the caller holds a real COM reference rather than a
// class reference the compiler has seen through.
[noinline]
ICounter asCounterInterface(Counter counter)
{
    return counter;
}

[noinline]
int valueOf(ICounter counter)
{
    return counter.getValue();
}

// A COM method borrows its arguments and returns a reference that the caller owns. `link`
// stores its argument in a field, which adds a reference, so `b` lives until `a` is destroyed.
[noinline]
void testArgumentAndResult()
{
    ICounterFactory factory = makeFactory(10);
    ICounter a = factory.create(1);
    ICounter b = factory.create(2);
    printf("  sum %d\n", a.link(b));
    printf("  work\n");
}

// The result of a COM method that the caller does not use is released right after the call.
[noinline]
void testDiscardedResult()
{
    ICounterFactory factory = makeFactory(20);
    factory.create(1);
    printf("  work\n");
}

// A COM method stores a reference that the caller owns into an `out` parameter, and the caller
// releases the reference that the argument holds before the call.
[noinline]
void testOutParameter()
{
    ICounterFactory factory = makeFactory(30);
    ICounter counter;
    factory.createInto(1, counter);
    printf("  first %d\n", valueOf(counter));
    factory.createInto(2, counter);
    printf("  second %d\n", valueOf(counter));
}

// A call of a COM method goes through the reference that the variable holds at the call, also
// after a call has replaced that reference through an `out` parameter.
[noinline]
void testCallAfterOutParameter()
{
    ICounterFactory factory = makeFactory(90);
    ICounter counter;
    factory.createInto(1, counter);
    printf("  first %d\n", counter.getValue());
    factory.createInto(2, counter);
    printf("  second %d\n", counter.getValue());
}

// Calls `factory.createInto` the way native code does: the memory that receives the result
// holds arbitrary bits before the call, and the caller releases the reference that the method
// stores there. Returns the value of the new counter.
int createIntoFromNativeCode(ICounterFactory factory, int value)
{
    __target_switch
    {
    case cpp:
        __intrinsic_asm "([](auto factory, int value) { decltype(factory->create(0)) counter = reinterpret_cast<decltype(factory->create(0))>(size_t(0xCDCDCDCD)); factory->createInto(value, &counter); int result = counter->getValue(); counter->release(); return result; })($0, $1)";
    case llvm:
        // The virtual table of an interface holds the three methods of `ISlangUnknown`, of
        // which `release` is the last, and then the methods of the interface: `createInto` is
        // the second method of `ICounterFactory`, and `getValue` the first of `ICounter`.
        __intrinsic_asm "%counter = alloca ptr\nstore ptr inttoptr (i64 3452816845 to ptr), ptr %counter\n%factoryTable = load ptr, $0\n%createIntoAddress = getelementptr ptr, ptr %factoryTable, i64 4\n%createInto = load ptr, ptr %createIntoAddress\ncall void %createInto($0, $1, ptr %counter)\n%created = load ptr, ptr %counter\n%counterTable = load ptr, ptr %created\n%getValueAddress = getelementptr ptr, ptr %counterTable, i64 3\n%getValue = load ptr, ptr %getValueAddress\n%result = call i32 %getValue(ptr %created)\n%releaseAddress = getelementptr ptr, ptr %counterTable, i64 2\n%release = load ptr, ptr %releaseAddress\n%count = call i32 %release(ptr %created)";
    }
}

// Native code does not initialize the memory that it passes to an `out` parameter, so the
// method stores its result there without releasing what the memory held.
[noinline]
void testOutParameterFromNativeCode()
{
    ICounterFactory factory = makeFactory(110);
    printf("  value %d\n", createIntoFromNativeCode(factory, 1));
    printf("  work\n");
}

enum CounterError
{
    Failed,
}

[noinline]
void makeCounterOrThrow(int value, bool fail, out ICounter result) throws CounterError
{
    if (fail)
        throw CounterError.Failed;
    result = new Counter(value);
}

// A callee that throws before it writes its `out` parameter leaves the argument without an
// object, because the caller released the old one before the call.
[noinline]
void testThrowingOutParameter()
{
    ICounter counter = makeCounter(120);
    do
    {
        try makeCounterOrThrow(121, false, counter);
        printf("  made %d\n", valueOf(counter));
        try makeCounterOrThrow(122, true, counter);
        printf("  not reached\n");
    }
    catch (CounterError e)
    {
        printf("  caught\n");
    }
    printf("  work\n");
}

// A COM method that assigns an `inout` parameter releases the reference it replaces.
[noinline]
void testInOutParameter()
{
    ICounterFactory factory = makeFactory(40);
    ICounter counter = factory.create(1);
    factory.exchange(5, counter);
    printf("  exchanged %d\n", valueOf(counter));
}

// A `NativeRef` is the pointer of a COM reference without a count of its own.
[noinline]
void testNativeRef()
{
    Counter object = new Counter(50);
    ICounter counter = asCounterInterface(object);
    printf("  count %d\n", int(referenceCount(object)));
    NativeRef<ICounter> native = NativeRef<ICounter>(counter);
    printf("  count with a native reference %d\n", int(referenceCount(object)));
    printf("  same pointer %d\n", isSamePointer(native, counter) ? 1 : 0);
}

[noinline]
int useNative(NativeRef<ICounter> native, int value)
{
    printf("  use native %d\n", value);
    return 1;
}

// A temporary COM reference stays alive until the full expression that created it has been
// evaluated: `printf` prints the value before the first counter is destroyed, and the native
// reference that `useNative` receives refers to a live object for the whole call.
[noinline]
void testTemporary()
{
    printf("  value %d\n", valueOf(makeCounter(140)));
    printf("  used %d\n", useNative(NativeRef<ICounter>(makeCounter(141)), 141));
}

[DllExport]
export ICounter makeLinkedCounter(int value, ICounter other)
{
    ICounter result = new Counter(value);
    result.link(other);
    return result;
}

// We import `makeLinkedCounter` from this module, so the call goes through the native
// signatures of both the exported and the imported function.
[DllImport("", "makeLinkedCounter")]
ICounter makeLinkedCounterImported(int value, ICounter other);

// A native function borrows a COM argument and returns a reference that the caller owns.
[noinline]
void testImportedFunction()
{
    ICounter other = makeCounter(61);
    ICounter linked = makeLinkedCounterImported(60, other);
    printf("  linked %d\n", valueOf(linked));
}

[DllExport]
export void makeCounterInto(int value, out ICounter result)
{
    result = new Counter(value);
}

[DllImport("", "makeCounterInto")]
void makeCounterIntoImported(int value, out ICounter result);

// A native function stores a reference that the caller owns into an `out` parameter, and the
// caller releases the reference that the argument holds before the call.
[noinline]
void testImportedOutParameter()
{
    ICounter counter = makeCounter(100);
    makeCounterIntoImported(101, counter);
    printf("  imported %d\n", valueOf(counter));
}

static Optional<ICounter> gCounter = none;

// A store to a global variable releases the reference that the variable held.
[noinline]
void testGlobalVariable()
{
    gCounter = makeCounter(70);
    gCounter = makeCounter(71);
    printf("  global %d\n", valueOf(gCounter.value));
    gCounter = none;
    printf("  cleared\n");
}

static Optional<ICounter> gFirstCounter = makeCounter(150);
static Optional<ICounter> gSecondCounter = gFirstCounter;

// A global variable that is initialized from another one holds a reference of its own, so the
// object stays alive when the first variable is assigned another one.
[noinline]
void testGlobalInitializer()
{
    gFirstCounter = makeCounter(151);
    printf("  second %d\n", valueOf(gSecondCounter.value));
    gSecondCounter = none;
    printf("  cleared second\n");
    gFirstCounter = none;
}

[noinline]
void keepCounter(inout Optional<ICounter> slot, ICounter counter)
{
    slot = counter;
}

// The first assignment to a variable that starts out as `none` releases the null reference
// that the variable holds, which does nothing.
[noinline]
void testAssignmentToNone()
{
    Optional<ICounter> counter = none;
    counter = makeCounter(130);
    keepCounter(counter, makeCounter(131));
    printf("  kept %d\n", valueOf(counter.value));
}

struct CounterPair
{
    ICounter first;
    ICounter second;
}

[noinline]
CounterPair makePair(int value)
{
    return CounterPair(makeCounter(value), makeCounter(value + 1));
}

[noinline]
int sumPair(CounterPair pair)
{
    return valueOf(pair.first) + valueOf(pair.second);
}

// A copy of a struct or an array that holds COM references adds a reference to each object.
[noinline]
void testAggregates()
{
    CounterPair pair = makePair(80);
    CounterPair copy = pair;
    ICounter counters[2] = { pair.first, copy.second };
    printf("  sum %d\n", sumPair(copy) + valueOf(counters[0]));
}

export __extern_cpp int main()
{
    printf("argument and result\n");
    testArgumentAndResult();
    printf("discarded result\n");
    testDiscardedResult();
    printf("out parameter\n");
    testOutParameter();
    printf("call after out parameter\n");
    testCallAfterOutParameter();
    printf("out parameter from native code\n");
    testOutParameterFromNativeCode();
    printf("throwing out parameter\n");
    testThrowingOutParameter();
    printf("inout parameter\n");
    testInOutParameter();
    printf("native reference\n");
    testNativeRef();
    printf("temporary\n");
    testTemporary();
    printf("imported function\n");
    testImportedFunction();
    printf("imported out parameter\n");
    testImportedOutParameter();
    printf("global variable\n");
    testGlobalVariable();
    printf("global initializer\n");
    testGlobalInitializer();
    printf("assignment to none\n");
    testAssignmentToNone();
    printf("aggregates\n");
    testAggregates();
    printf("live objects: %d\n", int(liveObjectCount()));
    return 0;
}
