// Checks the loop `for (x in sequence)` over a sequence whose type is the interface
// `IEnumerable<int>`, so that `makeIterator` and `next` are dispatched at run time.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// The integers from `first` up to, but not including, `end`.
struct IntRange : IEnumerable<int>
{
    int first;
    int end;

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

// The same value `count` times.
struct Repeated : IEnumerable<int>
{
    int value;
    int count;

    struct Iterator : IIterator<int>
    {
        int value;
        int remaining;

        [mutating]
        Optional<int> next()
        {
            if (remaining == 0)
                return none;
            remaining--;
            return value;
        }
    }

    Iterator makeIterator() { return Iterator(value, count); }
}

int sum(IEnumerable<int> sequence)
{
    int result = 0;
    for (x in sequence)
        result += x;
    return result;
}

IEnumerable<int> choose(int which)
{
    if (which == 0)
        return IntRange(1, 5);
    return Repeated(7, 3);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 10
    outputBuffer[0] = sum(choose(0));
    // CHECK-NEXT: 21
    outputBuffer[1] = sum(choose(1));
}
