// Checks the loop `for (x in sequence)` over arrays and over a type of the program that
// conforms to `IEnumerable`, on every target.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// The integers from `first` up to, but not including, `end`.
struct IntRange : IEnumerable<int>
{
    int first;
    int end;

    // The values that the range has left: `current` is the next one, and `end` is not one of
    // them.
    struct Iterator : IIterator<int>
    {
        int current;
        int end;

        [mutating]
        Optional<int> next()
        {
            if (current >= end)
                return none;
            current++;
            return current - 1;
        }
    }

    Iterator makeIterator() { return Iterator(first, end); }
}

// The sum of the elements of `sequence`, which is zero when it has none.
int sum<S : IEnumerable<int>>(S sequence)
{
    int result = 0;
    for (x in sequence)
        result += x;
    return result;
}

// The last element of `sequence`, or `fallback` when it has none.
T last<T, S : IEnumerable<T>>(S sequence, T fallback)
{
    T result = fallback;
    for (x in sequence)
        result = x;
    return result;
}

int[4] makeValues()
{
    int values[4] = { 1, 2, 3, 4 };
    return values;
}

// The first element of `values` that is greater than `limit`, or -1 when there is none.
int firstAbove(int values[4], int limit)
{
    // A loop attribute applies to the loop, as it does to an ordinary `for` loop.
    [MaxIters(4)]
    for (x in values)
    {
        if (x > limit)
            return x;
    }
    return -1;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int values[4] = makeValues();

    // `continue` goes on with the next element. `for-in-continue-break.slang` has a loop with
    // both `continue` and `break`.
    int skipping = 0;
    for (x in values)
    {
        if (x == 2)
            continue;
        skipping += x;
    }
    // CHECK: {{^}}8{{$}}
    outputBuffer[0] = skipping;

    // `break` ends the loop.
    int stopping = 0;
    for (x in values)
    {
        if (x == 4)
            break;
        stopping += x;
    }
    // CHECK-NEXT: {{^}}6{{$}}
    outputBuffer[1] = stopping;

    // CHECK-NEXT: {{^}}10{{$}}
    outputBuffer[2] = sum(values);

    // CHECK-NEXT: {{^}}6{{$}}
    outputBuffer[3] = sum(IntRange(0, 4));

    // A range without elements runs the body zero times.
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[4] = sum(IntRange(3, 3));

    // CHECK-NEXT: {{^}}25{{$}}
    outputBuffer[5] = int(last(float[2](1.5, 2.5), 0.0f) * 10.0f);

    // A labeled `break` ends an outer loop from inside an inner one.
    int pairs = 0;
    outer:
    for (a in values)
    {
        for (b in IntRange(0, a))
        {
            if (a == 3 && b == 1)
                break outer;
            pairs++;
        }
    }
    // CHECK-NEXT: {{^}}4{{$}}
    outputBuffer[6] = pairs;

    // The variable of the loop exists only in the body, where it hides an outer name.
    int x = 100;
    int inner = 0;
    for (x in IntRange(5, 7))
        inner += x;
    // CHECK-NEXT: {{^}}100{{$}}
    outputBuffer[7] = x;
    // CHECK-NEXT: {{^}}11{{$}}
    outputBuffer[8] = inner;

    // The loop iterates over a copy of the array: a write to the array in the body does not
    // change the elements that the loop visits.
    int seen = 0;
    for (x in values)
    {
        values[3] = 40;
        seen += x;
    }
    // CHECK-NEXT: {{^}}10{{$}}
    outputBuffer[9] = seen;
    // CHECK-NEXT: {{^}}40{{$}}
    outputBuffer[10] = values[3];

    // CHECK-NEXT: {{^}}3{{$}}
    outputBuffer[11] = firstAbove(makeValues(), 2);

    // An ordinary `for` loop may still declare a variable that is named `in`: with an initial
    // value, without one, and together with another variable.
    int plain = 0;
    for (int in = 0; in < 3; in++)
        plain += in;
    for (int in; plain < 5; plain++)
        in = plain;
    for (int in, step = 2; plain < 9; plain += step)
        in = step;
    // CHECK-NEXT: {{^}}9{{$}}
    outputBuffer[12] = plain;
}
