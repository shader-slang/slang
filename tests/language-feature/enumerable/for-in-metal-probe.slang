// Temporary probe for the failure of `for-in.slang` on Metal, where the first loop of that
// test gives a wrong sum. Each output is one variant of that loop. The test compares with an
// expected file and not with FileCheck, because `slang-test` then prints the actual output
// when the two differ.

//TEST:COMPARE_COMPUTE(targets=metal+vk+cpu):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4)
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

int[4] makeValues()
{
    int values[4] = { 1, 2, 3, 4 };
    return values;
}

// The loop of `for-in.slang` in a function of its own.
int continueAndBreak(int values[4])
{
    int total = 0;
    for (x in values)
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

int continueOnly(int values[4])
{
    int total = 0;
    for (x in values)
    {
        if (x == 2)
            continue;
        total += x;
    }
    return total;
}

int breakOnly(int values[4])
{
    int total = 0;
    for (x in values)
    {
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

// What the parser makes of the loop, written by hand.
int explicitIterator(int values[4])
{
    int total = 0;
    var iterator = values.makeIterator();
    for (;;)
    {
        if (let x = iterator.next())
        {
            if (x == 2)
                continue;
            if (x == 4)
                break;
            total += x;
        }
        else
            break;
    }
    return total;
}

// The same loop with the test for the end in front of the body, and not around it.
int testBeforeBody(int values[4])
{
    int total = 0;
    var iterator = values.makeIterator();
    for (;;)
    {
        let next = iterator.next();
        if (!next.hasValue)
            break;
        let x = next.value;
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

int indexLoop(int values[4])
{
    int total = 0;
    for (int i = 0; i < 4; i++)
    {
        let x = values[i];
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

int rangeContinueAndBreak()
{
    int total = 0;
    for (x in IntRange(1, 5))
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

// The control flow of the loop without an iterator.
int bodyInsideIf(int values[4])
{
    int total = 0;
    int i = 0;
    for (;;)
    {
        if (i < 4)
        {
            let x = values[i];
            i++;
            if (x == 2)
                continue;
            if (x == 4)
                break;
            total += x;
        }
        else
            break;
    }
    return total;
}

// One bit for each element that the loop visits, set before the body can leave.
int visitedElements(int values[4])
{
    int visited = 0;
    int total = 0;
    for (x in values)
    {
        visited |= 1 << x;
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return visited * 100 + total;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int values[4] = makeValues();

    // The loop as `for-in.slang` has it, in the entry point.
    int total = 0;
    for (x in values)
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    outputBuffer[0] = total;

    outputBuffer[1] = continueAndBreak(values);
    outputBuffer[2] = continueOnly(values);
    outputBuffer[3] = breakOnly(values);
    outputBuffer[4] = explicitIterator(values);
    outputBuffer[5] = testBeforeBody(values);
    outputBuffer[6] = indexLoop(values);
    outputBuffer[7] = rangeContinueAndBreak();
    outputBuffer[8] = bodyInsideIf(values);
    outputBuffer[9] = visitedElements(values);

    // The loop again, followed by the loop with a labeled `break` that follows it in
    // `for-in.slang`.
    int again = 0;
    for (x in values)
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        again += x;
    }
    outputBuffer[10] = again;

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
    outputBuffer[11] = pairs;

    // The loop over a copy that is made here, and over the array that a function returns.
    int copy[4] = values;
    int overCopy = 0;
    for (x in copy)
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        overCopy += x;
    }
    outputBuffer[12] = overCopy;

    int overResult = 0;
    for (x in makeValues())
    {
        if (x == 2)
            continue;
        if (x == 4)
            break;
        overResult += x;
    }
    outputBuffer[13] = overResult;
}
