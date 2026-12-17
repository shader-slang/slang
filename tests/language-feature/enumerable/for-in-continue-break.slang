// Checks a loop `for (x in sequence)` whose body has both `continue` and `break`.
//
// The test leaves out Metal: on the Metal device of the CI, a loop whose body has both
// statements gives a wrong result also when the program writes it with `for (;;)` and an
// index, so the cause is not in the `for`-`in` loop. `for-in.slang` checks `continue` and
// `break` in loops of their own on every target.

//TEST:COMPARE_COMPUTE(targets=all-metal, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0], stride=4)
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

int[4] makeValues()
{
    int values[4] = { 1, 2, 3, 4 };
    return values;
}

// The sum of the elements of `sequence` that come before the first 4 and are not 2.
int sumUntilFour<S : IEnumerable<int>>(S sequence)
{
    int total = 0;
    for (x in sequence)
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int values[4] = makeValues();

    // `continue` goes on with the next element, and `break` ends the loop.
    int total = 0;
    for (x in values)
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    // CHECK: {{^}}4{{$}}
    outputBuffer[0] = total;

    // CHECK-NEXT: {{^}}4{{$}}
    outputBuffer[1] = sumUntilFour(values);

    // CHECK-NEXT: {{^}}3{{$}}
    outputBuffer[2] = sumUntilFour(IntRange(3, 9));
}
