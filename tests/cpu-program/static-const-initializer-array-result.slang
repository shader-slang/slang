//TEST:EXECUTABLE:
//TEST:SIMPLE(filecheck=CPP): -target host-cpp -whole-program

// A `static const` whose initializer calls a function that returns an array. The C++ backend
// passes the array that a function returns through an `out` parameter, which needs a temporary
// variable and a call statement at the call site. The value of a constant is a call outside of
// every function, where no statement can run, so a function that a constant calls keeps returning
// its array.
//
// The expected output checks the values, which are the same whichever way a function takes and
// returns an array. The `CPP` lines therefore check the signatures in the generated C++: an array
// parameter or result of a function that a constant calls is a `FixedArray` value, and `reverse`,
// which no constant calls, takes a pointer to its argument and a pointer to the variable that
// receives its result.

// `makeRamp` returns the three values `base`, `base + 1` and `base + 2`. The global constant
// `kGlobalRamp` calls it, so it is marked `[__readNone]`: the initializer of a global constant can
// call an ordinary function only when the function has no side effects.
// CPP-DAG: FixedArray<int32_t, 3> makeRamp_{{[0-9]+}}(int32_t {{[a-zA-Z0-9_]+}})
[__readNone]
int[3] makeRamp(int base)
{
    int result[3];
    for (int i = 0; i < 3; i++)
        result[i] = base + i;
    return result;
}

static const int kGlobalRamp[3] = makeRamp(10);

// `addOne` takes an array and returns an array: each element of the result is the element of
// `values` plus one. The constant `kBumped` calls it.
// CPP-DAG: FixedArray<int32_t, 3> addOne_{{[0-9]+}}(FixedArray<int32_t, 3> {{[a-zA-Z0-9_]+}})
int[3] addOne(int values[3])
{
    int result[3];
    for (int i = 0; i < 3; i++)
        result[i] = values[i] + 1;
    return result;
}

// `sum` returns the sum of the three elements of `values`.
int sum(int values[3])
{
    return values[0] + values[1] + values[2];
}

// `Table` has an array field and no constructor, so a constant of this type calls the constructor
// that the compiler synthesizes. `kTable` below passes it the array that another call returns.
struct Table
{
    int values[3];
    int count;
}

// `makePair` is a generic function that returns its two arguments as an array.
T[2] makePair<T>(T first, T second)
{
    T result[2];
    result[0] = first;
    result[1] = second;
    return result;
}

// `Range` is a struct with a method that returns an array.
struct Range
{
    int first;
    int step;

    // `expand` returns the three values `first`, `first + step` and `first + 2 * step`.
    int[3] expand() { return { first, first + step, first + 2 * step }; }
}

// `makeGrid` returns an array of arrays, whose element `[i][j]` is `base + i * 2 + j`.
int[2][2] makeGrid(int base)
{
    int result[2][2];
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 2; j++)
            result[i][j] = base + i * 2 + j;
    return result;
}

// `reverse` returns the elements of `values` in the opposite order. No constant calls it, so the
// C++ backend passes its argument by address and returns its array through an `out` parameter.
// CPP-DAG: void reverse_{{[0-9]+}}(FixedArray<int32_t, 3> * {{.*}}, FixedArray<int32_t, 3> * {{.*}})
int[3] reverse(int values[3])
{
    return { values[2], values[1], values[0] };
}

// `callInFunction` computes the reversed, incremented ramp that starts at `base` and returns its
// `sum`, plus 100 times its element `[0]`, plus the element `[1][0]` of the grid that starts at
// `base`. The weight makes the result depend on the order of the elements. It calls the functions
// that the constants call, with an argument that is known only when the program runs, so the calls
// stay calls.
int callInFunction(int base)
{
    int ramp[3] = makeRamp(base);
    int reversed[3] = reverse(addOne(ramp));
    int grid[2][2] = makeGrid(base);
    return sum(reversed) + reversed[0] * 100 + grid[1][0];
}

// `main` prints elements of the global constant and of constants of function scope, whose
// initializers can call any function, and the result of `callInFunction`. The expected output
// checks them. It returns 0.
export __extern_cpp int main()
{
    static const int kRamp[3] = makeRamp(1);
    static const int kBumped[3] = addOne({ 1, 2, 3 });
    static const int kSum = sum(makeRamp(4));
    static const Table kTable = Table(makeRamp(7), 3);
    static const int kPair[2] = makePair<int>(3, 4);
    static const Range kRange = Range(5, 2);
    static const int kExpanded[3] = kRange.expand();
    static const int kGrid[2][2] = makeGrid(1);

    printf("global %d %d\n", kGlobalRamp[0], kGlobalRamp[2]);
    printf("ramp %d %d\n", kRamp[0], kRamp[2]);
    printf("bumped %d %d\n", kBumped[0], kBumped[2]);
    printf("sum %d\n", kSum);
    printf("table %d %d\n", kTable.values[2], kTable.count);
    printf("pair %d %d\n", kPair[0], kPair[1]);
    printf("expanded %d %d\n", kExpanded[1], kExpanded[2]);
    printf("grid %d %d\n", kGrid[0][1], kGrid[1][1]);
    printf("function %d\n", callInFunction(2));
    return 0;
}
