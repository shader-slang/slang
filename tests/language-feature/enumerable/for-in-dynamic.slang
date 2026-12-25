// Checks the loop `for (x in sequence)` over a sequence whose type is the interface
// `IEnumerable<int>`, so that `makeCursor` and `readAndMoveNext` are dispatched at run time.
// The two types have different cursor types.

//TEST:COMPARE_COMPUTE(targets=cpp, filecheck-buffer=CHECK):-output-using-type

// The `for`-`in` loop is part of Slang 202c.
#language slang 202c

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// The integers from `first` up to, but not including, `end`.
struct IntRange : IEnumerable<int>
{
    int first;
    int end;

    // A cursor is the next integer that the range hands out.
    typealias Cursor = int;

    Cursor makeCursor() { return first; }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor >= end)
            return none;
        cursor++;
        return cursor - 1;
    }
}

// The same value `count` times.
struct Repeated : IEnumerable<int>
{
    int value;
    int count;

    // A cursor holds the number of values that are left, which is never negative.
    struct Cursor
    {
        int remaining;
    }

    Cursor makeCursor() { return Cursor(count); }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor.remaining == 0)
            return none;
        cursor.remaining--;
        return value;
    }
}

// The sum of the elements of `sequence`, which is zero when it has none.
int sum(IEnumerable<int> sequence)
{
    int result = 0;
    for (x in sequence)
        result += x;
    return result;
}

// The integers 1 to 4 when `which` is 0, and the value 7 three times otherwise.
IEnumerable<int> choose(int which)
{
    if (which == 0)
        return IntRange(1, 5);
    return Repeated(7, 3);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: {{^}}10{{$}}
    outputBuffer[0] = sum(choose(0));
    // CHECK-NEXT: {{^}}21{{$}}
    outputBuffer[1] = sum(choose(1));
}
