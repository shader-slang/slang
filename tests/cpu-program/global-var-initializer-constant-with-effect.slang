//TEST:EXECUTABLE:

// The initializer of a global variable can be exactly a constant whose own initializer is a call
// that has an effect. The C++ backend declares such a constant once, and the variable refers to
// that declaration, so the call runs once and the variable holds the value of the constant.
//
// Every function below counts its calls in a counter of its own and computes its result from that
// counter, so a second call changes both the counter and the result. The output therefore does
// not depend on the order in which the constants are initialized.

static int gScalarCalls = 0;

// `countScalar` returns the number of calls of it so far.
int countScalar()
{
    gScalarCalls++;
    return gScalarCalls;
}

// `Pair` is the struct type of the constant `Holder.kPair`.
struct Pair
{
    int a;
    int b;
}

static int gPairCalls = 0;

// `countPair` returns a `Pair` of the number of calls of it so far and ten times that number.
Pair countPair()
{
    gPairCalls++;
    return Pair(gPairCalls, gPairCalls * 10);
}

static int gSharedCalls = 0;

// `countShared` returns the number of calls of it so far.
int countShared()
{
    gSharedCalls++;
    return gSharedCalls;
}

static int gCountedValues = 0;

// `Counted` has a constructor that the user wrote, which numbers the values it constructs.
struct Counted
{
    int id;
    __init()
    {
        gCountedValues++;
        id = gCountedValues;
    }
}

// `Holder` has the constants as static members, whose initializers can call any function.
struct Holder
{
    static const int kScalar = countScalar();
    static const Pair kPair = countPair();
    static const int kShared = countShared();
}

// The initializer of a constant of global scope can call a constructor.
static const Counted kCounted = Counted();

// The initializer of each variable below is exactly one of the constants, and `kShared`
// initializes two variables.
static int gScalar = Holder.kScalar;
static Pair gPair = Holder.kPair;
static int gSharedFirst = Holder.kShared;
static int gSharedSecond = Holder.kShared;
static Counted gCounted = kCounted;

// `main` prints each variable next to its constant, and the number of calls that produced them.
export __extern_cpp int main()
{
    printf("scalar %d %d calls %d\n", gScalar, Holder.kScalar, gScalarCalls);
    printf(
        "pair %d %d %d %d calls %d\n",
        gPair.a,
        gPair.b,
        Holder.kPair.a,
        Holder.kPair.b,
        gPairCalls);
    printf("shared %d %d %d calls %d\n", gSharedFirst, gSharedSecond, Holder.kShared, gSharedCalls);
    printf("counted %d %d values %d\n", gCounted.id, kCounted.id, gCountedValues);
    return 0;
}
