//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// The initializer of a constant that calls a function is a call at module scope in the IR. A
// call that can have an effect runs once, before `main`, however many times the program uses
// the constant. The LLVM backend stores its result in a global variable, which the global
// constructor initializes before it runs the initializer of any global variable. A call that
// has no effect is computed where the program uses the constant.
//
// The test does not check what a constant whose initializer has an effect reads from a global
// variable with a run-time initializer. The C++ backend defines such a constant ahead of that
// variable, and C++ leaves it to the compiler whether the constant then sees the variable as
// zero or as initialized.

// `main` returns 0, and the process ends with that value.
// CHECK: result code = 0

static int gCallCount = 0;

// `makeValue` counts its calls, so the compiler cannot compute the result of a call.
int makeValue(int value)
{
    gCallCount++;
    return value;
}

// `makeFlag` returns whether `value` is not zero, and counts its calls like `makeValue`.
bool makeFlag(int value)
{
    gCallCount++;
    return value != 0;
}

// `Pair` is the aggregate type of the constants below. The LLVM backend passes an aggregate by
// address, so it stores an aggregate constant in a global variable in any case.
struct Pair
{
    int a;
    int b;
}

// `makePair` returns the pair `(a, b)`, and counts its calls like `makeValue`.
Pair makePair(int a, int b)
{
    gCallCount++;
    Pair pair;
    pair.a = a;
    pair.b = b;
    return pair;
}

// `gLate` gets its value at run time, when the global constructor calls `makeValue`.
static int gLate = makeValue(7);

// `readLate` has no effect, and its result depends on whether the initializer of `gLate` has
// run. The attribute declares that it has no effect, because the compiler infers that only for
// a function without debug instructions, and a test run can force a debug level.
[__NoSideEffect]
int readLate()
{
    return gLate;
}

// `Holder` has the constants of the test. They differ in what uses them: only the initializer
// of a global variable, or also a function and another constant.
struct Holder
{
    // The call in this initializer has no effect, so it is computed in the two users of the
    // constant: the initializer of `gFromLate`, which runs after the one of `gLate`, and `main`.
    static const int kReadsLate = readLate();

    // Only the initializer of the global variable `gSum` uses this aggregate constant.
    static const Pair kPair = makePair(3, 4);

    // Only the initializer of the global variable `gScalar` uses this scalar constant.
    static const int kScalar = makeValue(20);

    // A function, `main`, and another constant use this constant.
    static const int kShared = makeValue(30);
    static const Pair kUsesShared = makePair(kShared, kShared + 1);

    // `main` uses this `bool` constant. The global variable of a `bool` holds it as a byte, so
    // the store in the global constructor and the load in `main` both convert the value.
    static const bool kFlag = makeFlag(1);
}

static int gSum = Holder.kPair.a + Holder.kPair.b;
static int gScalar = Holder.kScalar + 1;
static int gFromLate = Holder.kReadsLate;

// `readShared` returns the sum of `kShared` and of the two fields of `kUsesShared`.
int readShared()
{
    return Holder.kShared + Holder.kUsesShared.a + Holder.kUsesShared.b;
}

static int gSeenByInitializer = -1;

// `initSelfReader` is the initializer of `gSelfReader`, and it reads that variable. A global
// variable is zero until its initializer has run.
int initSelfReader()
{
    gSeenByInitializer = gSelfReader;
    return 5;
}

static int gSelfReader = initSelfReader();

export __extern_cpp int main()
{
    // CHECK: sum 7
    printf("sum %d\n", gSum);
    // CHECK: scalar 21
    printf("scalar %d\n", gScalar);
    // CHECK: shared 91 30
    printf("shared %d %d\n", readShared(), Holder.kShared);
    // CHECK: flag 1
    printf("flag %d\n", Holder.kFlag ? 1 : 0);

    // Both users of `kReadsLate` see the value that the initializer of `gLate` stored.
    // CHECK: late 7 7
    printf("late %d %d\n", gFromLate, Holder.kReadsLate);

    // Each of the six initializers that call a counting function ran once.
    // CHECK: calls 6
    printf("calls %d\n", gCallCount);

    // CHECK: self 0 5
    printf("self %d %d\n", gSeenByInitializer, gSelfReader);
    return 0;
}
