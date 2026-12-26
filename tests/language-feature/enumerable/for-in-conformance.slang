// Checks that the loop `for (x in sequence)` calls `makeCursor` and `readAndMoveNext` through
// the conformance of the sequence type to `IEnumerable<T>`, and not by their names: for a type
// whose own `readAndMoveNext` returns another type than the conformance, for a conformance
// that an extension declares, for one that comes with an interface that extends
// `IEnumerable<int>`, and for a type that conforms for two element types and is visited
// through one of them at a time.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

// The `for`-`in` loop is part of Slang 202c.
#language slang 202c

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// The numbers 1 and 3. The type conforms to `IEnumerable<float>`, and its own method hands
// out each element as an `int`, which the conformance converts to `float`.
struct OneAndThree : IEnumerable<float>
{
    typealias Cursor = int;

    Cursor makeCursor() { return 1; }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor > 3)
            return none;
        cursor += 2;
        return cursor - 2;
    }
}

// The numbers 1 and 3 again, as a sequence of `int` and as a sequence of `float`.
struct IntsAndFloats : IEnumerable<int>, IEnumerable<float>
{
    typealias Cursor = int;

    Cursor makeCursor() { return 1; }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor > 3)
            return none;
        cursor += 2;
        return cursor - 2;
    }
}

// The integers from `start` down to 1. An extension makes the type a sequence.
struct Countdown
{
    int start;
}

extension Countdown : IEnumerable<int>
{
    typealias Cursor = int;

    Cursor makeCursor() { return start; }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor <= 0)
            return none;
        cursor--;
        return cursor + 1;
    }
}

// A sequence of integers that knows the number of its elements.
interface ICountedSequence : IEnumerable<int>
{
    int getCount();
}

// The value 7 `count` times.
struct Sevens : ICountedSequence
{
    int count;

    typealias Cursor = int;

    Cursor makeCursor() { return 0; }

    Optional<int> readAndMoveNext(inout Cursor cursor)
    {
        if (cursor >= count)
            return none;
        cursor++;
        return 7;
    }

    int getCount() { return count; }
}

// Ten times the sum of the halves of the elements of `sequence`. Half of an element is an
// integer, so half of 1 is 0 and half of 3 is 1.
int tenTimesHalvesOfInts<S : IEnumerable<int>>(S sequence)
{
    int halves = 0;
    for (x in sequence)
        halves += x / 2;
    return halves * 10;
}

// Ten times the sum of the halves of the elements of `sequence`, where half of 1 is 0.5 and
// half of 3 is 1.5.
int tenTimesHalvesOfFloats<S : IEnumerable<float>>(S sequence)
{
    float halves = 0;
    for (x in sequence)
        halves += x / 2;
    return int(halves * 10);
}

// The sum of the elements of `sequence` and the number of its elements.
int sumAndCount<S : ICountedSequence>(S sequence)
{
    int result = sequence.getCount();
    for (x in sequence)
        result += x;
    return result;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // The loop variable has the element type of the conformance, `float`, so its halves are
    // 0.5 and 1.5. The method of the type itself returns an `int`, whose halves are 0 and 1.
    float halves = 0;
    for (x in OneAndThree())
        halves += x / 2;
    // CHECK: {{^}}20{{$}}
    outputBuffer[0] = int(halves * 10);

    // A generic function visits the type that conforms twice through the conformance that
    // its constraint names.
    // CHECK-NEXT: {{^}}10{{$}}
    outputBuffer[1] = tenTimesHalvesOfInts(IntsAndFloats());
    // CHECK-NEXT: {{^}}20{{$}}
    outputBuffer[2] = tenTimesHalvesOfFloats(IntsAndFloats());

    int countdown = 0;
    for (x in Countdown(4))
        countdown = countdown * 10 + x;
    // CHECK-NEXT: {{^}}4321{{$}}
    outputBuffer[3] = countdown;

    // CHECK-NEXT: {{^}}24{{$}}
    outputBuffer[4] = sumAndCount(Sevens(3));
}
