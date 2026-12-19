//TEST:EXECUTABLE(targets=cpu+llvm, filecheck=CHECK):

// The initializer of a constant that calls a function is a call at module scope in the IR. The
// call runs once, before `main`, however many times the program uses the constant. The LLVM
// backend stores its result in a global variable, which the global constructor initializes
// before the initializers of the global variables that use the constant.

static int gCallCount = 0;

// `makeValue` counts its calls, so the compiler cannot compute the result of a call.
int makeValue(int value)
{
    gCallCount++;
    return value;
}

struct Pair
{
    int a;
    int b;
}

Pair makePair(int a, int b)
{
    gCallCount++;
    Pair pair;
    pair.a = a;
    pair.b = b;
    return pair;
}

struct Holder
{
    // Only the initializer of the global variable `gSum` uses this aggregate constant.
    static const Pair kPair = makePair(3, 4);

    // Only the initializer of the global variable `gScalar` uses this scalar constant.
    static const int kScalar = makeValue(20);

    // A function, `main`, and another constant use this constant.
    static const int kShared = makeValue(30);
    static const Pair kUsesShared = makePair(kShared, kShared + 1);
}

static int gSum = Holder.kPair.a + Holder.kPair.b;
static int gScalar = Holder.kScalar + 1;

int readShared()
{
    return Holder.kShared + Holder.kUsesShared.a + Holder.kUsesShared.b;
}

export __extern_cpp int main()
{
    // CHECK: sum 7
    printf("sum %d\n", gSum);
    // CHECK: scalar 21
    printf("scalar %d\n", gScalar);
    // CHECK: shared 91 30
    printf("shared %d %d\n", readShared(), Holder.kShared);

    // Each of the four initializers ran once.
    // CHECK: calls 4
    printf("calls %d\n", gCallCount);
    return 0;
}
