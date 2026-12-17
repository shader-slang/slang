// Temporary probe for wrong results of loops on Metal. A loop whose body has both `continue`
// and `break` gave a wrong sum there, also without `for`-`in`. Each function is one way to
// write such a loop, and the entry point calls each with an array that the compiler knows and
// with an array that it reads from a buffer. The test compares with an expected file and not
// with FileCheck, because `slang-test` then prints the actual output when the two differ.

//TEST:COMPARE_COMPUTE(targets=metal+vk+cpu):-output-using-type

//TEST_INPUT: set inputBuffer = ubuffer(data=[1 2 3 4], stride=4)
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

int[4] makeValues()
{
    int values[4] = { 1, 2, 3, 4 };
    return values;
}

// The test for the end is around the body.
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

// The test for the end is in front of the body.
int testBeforeBody(int values[4])
{
    int total = 0;
    int i = 0;
    for (;;)
    {
        if (i >= 4)
            break;
        let x = values[i];
        i++;
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

int whileLoop(int values[4])
{
    int total = 0;
    int i = 0;
    while (i < 4)
    {
        let x = values[i];
        i++;
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return total;
}

// The ordinary loop over the indices, which gave the right sum.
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

// `continue` and `break` test different variables.
int differentTests(int values[4])
{
    int total = 0;
    int i = 0;
    for (;;)
    {
        if (i >= 4)
            break;
        let x = values[i];
        i++;
        if (x == 2)
            continue;
        if (i == 4)
            break;
        total += x;
    }
    return total;
}

// The loop skips an element with an `if` and not with `continue`.
int withoutContinue(int values[4])
{
    int total = 0;
    int i = 0;
    for (;;)
    {
        if (i >= 4)
            break;
        let x = values[i];
        i++;
        if (x != 2)
        {
            if (x == 4)
                break;
            total += x;
        }
    }
    return total;
}

// The loop of `for-in.slang` that gave the wrong sum.
int forIn(int values[4])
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

// The loop with a body that does more before it tests the element.
int forInCounting(int values[4])
{
    int total = 0;
    int count = 0;
    for (x in values)
    {
        count++;
        if (x == 2)
            continue;
        if (x == 4)
            break;
        total += x;
    }
    return count * 100 + total;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    int known[4] = makeValues();
    int read[4];
    for (int i = 0; i < 4; i++)
        read[i] = inputBuffer[i];

    outputBuffer[0] = bodyInsideIf(known);
    outputBuffer[1] = bodyInsideIf(read);
    outputBuffer[2] = testBeforeBody(known);
    outputBuffer[3] = testBeforeBody(read);
    outputBuffer[4] = whileLoop(known);
    outputBuffer[5] = whileLoop(read);
    outputBuffer[6] = indexLoop(known);
    outputBuffer[7] = indexLoop(read);
    outputBuffer[8] = differentTests(known);
    outputBuffer[9] = differentTests(read);
    outputBuffer[10] = withoutContinue(known);
    outputBuffer[11] = withoutContinue(read);
    outputBuffer[12] = forIn(known);
    outputBuffer[13] = forIn(read);
    outputBuffer[14] = forInCounting(known);
    outputBuffer[15] = forInCounting(read);
}
