//TEST:EXECUTABLE:

// A `static const` whose initializer calls a function with an array or a struct argument. The C++
// backend passes such an argument by address where it can, but the value of a constant is a call
// outside of every function, where no temporary variable can hold the argument, so a function
// that a constant calls keeps taking the argument by value.

// `Guid` has no constructor, so `kGuid` calls the constructor that the compiler synthesizes, with
// an array argument.
struct Guid
{
    uint32_t data1;
    uint8_t data4[8];
}

static const Guid kGuid = Guid(1, { 1, 2, 3, 4, 5, 6, 7, 8 });

// `Inner` is the struct that the constructor of `Outer` takes. Its own constructor takes only
// integers.
struct Inner
{
    int a;
    int b;
}

// `Outer` has no constructor, so `kOuter` calls the synthesized one with a struct argument, which
// is the result of another constructor call.
struct Outer
{
    Inner inner;
    int c;
}

static const Outer kOuter = Outer(Inner(1, 2), 3);

// `Table` holds four values and their sum. Its constructor is one that the user wrote.
struct Table
{
    int values[4];
    int total;

    // The constructor takes an array: it copies `v` to `values` and stores the sum of the
    // elements of `v` in `total`.
    __init(int v[4])
    {
        values = v;
        total = v[0] + v[1] + v[2] + v[3];
    }
}

static const Table kTable = Table({ 1, 2, 3, 4 });

// `Row` is the element type of the array that the constructor of `Grid` takes. Its own
// synthesized constructor takes an array as well.
struct Row
{
    int id;
    int cells[2];
}

// `Grid` has no constructor, so `kGrid` calls the synthesized one with an array argument whose
// elements are constructor calls of `Row`.
struct Grid
{
    Row rows[2];
    int count;
}

static const Grid kGrid = Grid({ Row(1, { 2, 3 }), Row(4, { 5, 6 }) }, 2);

// The constructor of `Pair<int>` is a specialization of a generic constructor.
struct Pair<T>
{
    T first;
    T rest[2];
}

static const Pair<int> kPair = Pair<int>(1, { 2, 3 });

// `sum` is an ordinary function that takes an array.
int sum(int values[3])
{
    return values[0] + values[1] + values[2];
}

// `readLocal` returns the sum of two constants of function scope: a byte of a `Guid`, and the
// result of `sum`.
int readLocal()
{
    static const Guid kLocalGuid = Guid(2, { 8, 7, 6, 5, 4, 3, 2, 1 });
    static const int kLocalSum = sum({ 1, 2, 3 });
    return int(kLocalGuid.data4[0]) + kLocalSum;
}

// `callInFunction` returns the sum of the last byte of a `Guid` whose bytes are `i * scale`, and
// of `sum` of the three values `i + scale`. It calls the functions that the constants above call,
// with arguments that are local variables: `scale` is known only when the program runs, so the
// calls stay calls.
int callInFunction(int scale)
{
    uint8_t bytes[8];
    int values[3];
    for (int i = 0; i < 8; i++)
        bytes[i] = uint8_t(i * scale);
    for (int i = 0; i < 3; i++)
        values[i] = i + scale;
    Guid guid = Guid(3, bytes);
    return int(guid.data4[7]) + sum(values);
}

// `main` prints fields of every constant above and the results of `readLocal` and
// `callInFunction`, which the expected output checks, and returns 0.
export __extern_cpp int main()
{
    printf("guid %d %d %d\n", int(kGuid.data1), int(kGuid.data4[0]), int(kGuid.data4[7]));
    printf("outer %d %d %d\n", kOuter.inner.a, kOuter.inner.b, kOuter.c);
    printf("table %d %d\n", kTable.values[3], kTable.total);
    printf(
        "grid %d %d %d %d\n",
        kGrid.rows[0].id,
        kGrid.rows[0].cells[1],
        kGrid.rows[1].cells[0],
        kGrid.count);
    printf("pair %d %d\n", kPair.first, kPair.rest[1]);
    printf("local %d\n", readLocal());
    printf("function %d\n", callInFunction(2));
    return 0;
}
