//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// The initializer of a constant that calls a function is a call at module scope in the IR. The
// call runs once, before `main`, however many times the program uses the constant. The LLVM
// backend stores its result in a global variable, which the global constructor initializes
// before the initializers of the global variables that use the constant.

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

// `Holder` has the constants of the test. They differ in what uses them: only the initializer
// of a global variable, or also a function and another constant.
struct Holder
{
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

    // Each of the five initializers ran once.
    // CHECK: calls 5
    printf("calls %d\n", gCallCount);

    // CHECK: self 0 5
    printf("self %d %d\n", gSeenByInitializer, gSelfReader);
    return 0;
}
