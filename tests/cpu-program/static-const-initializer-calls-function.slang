//TEST:EXECUTABLE:

// The C++ backend emits a `static const` variable whose initializer calls a function as a global
// constant, ahead of every function definition, so the function must be declared before the
// constant. The initializer of such a constant runs once.

static int gCallCount = 0;

// `makeValue` counts its calls, so the compiler cannot compute the result of a call.
int makeValue(int value)
{
    gCallCount++;
    return value;
}

int readLocal()
{
    static const int kLocal = makeValue(14);
    return kLocal;
}

struct Holder
{
    static const int kMember = makeValue(15);
}

interface IThing
{
    int get();
}

struct One : IThing
{
    int get() { return 1; }
}

int readGeneric<T : IThing>(T thing)
{
    static const int kGeneric = makeValue(16);
    return kGeneric + thing.get();
}

struct Record
{
    int a;
    int b;
}

struct Scaled
{
    int a;
    __init(int value) { a = value * 2; }
}

// Each element of `records` calls the constructor that the compiler synthesizes for `Record`, and
// each element of `scaled` calls a constructor that the user wrote.
int sumTables(int index)
{
    static const Record records[2] = { { 1, 2 }, { 3, 4 } };
    static const Scaled scaled[2] = { Scaled(5), Scaled(6) };
    return records[index].a + records[index].b + scaled[index].a;
}

export __extern_cpp int main()
{
    printf("local %d %d\n", readLocal(), readLocal());
    printf("member %d %d\n", Holder.kMember, Holder.kMember);
    One one;
    printf("generic %d\n", readGeneric(one));
    printf("tables %d %d\n", sumTables(0), sumTables(1));
    printf("calls %d\n", gCallCount);
    return 0;
}
