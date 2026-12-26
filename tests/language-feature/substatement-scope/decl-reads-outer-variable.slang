//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

// A declaration written as the unbraced substatement of a statement is scoped
// to that substatement, exactly as if the substatement were enclosed in braces.
// A reference to the same name before or after the statement therefore reads
// the outer variable, here the parameter `i`. See shader-slang/slang#14118 and
// shader-slang/slang#12266.

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

int readBeforeIf(int i, bool c)
{
    int value = 0;
    {
        value = i;
        if (c) int i = 1;
    }
    return value;
}

int readBeforeElse(int i, bool c)
{
    int value = 0;
    {
        value = i;
        if (c) {} else int i = 1;
    }
    return value;
}

int readBeforeWhile(int i, bool c)
{
    int value = 0;
    {
        value = i;
        while (c) int i = 1;
    }
    return value;
}

int readBeforeDoWhile(int i, bool c)
{
    int value = 0;
    {
        value = i;
        do int i = 1; while (c);
    }
    return value;
}

int readAfterIf(int i, bool c)
{
    if (c) int i = 1;
    return i;
}

int readAfterElse(int i, bool c)
{
    if (c) {} else int i = 1;
    return i;
}

int readAfterDoWhile(int i, bool c)
{
    do int i = 1; while (c);
    return i;
}

int readAfterFor(int i)
{
    for (int k = 0; k < 2; ++k) int i = k;
    return i;
}

int readAfterDefer(int i)
{
    int value = 0;
    {
        defer int i = 1;
        value = i;
    }
    return value;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = readBeforeIf(10, true);
    outputBuffer[1] = readBeforeElse(11, false);
    outputBuffer[2] = readBeforeWhile(12, false);
    outputBuffer[3] = readBeforeDoWhile(13, false);
    outputBuffer[4] = readAfterIf(14, true);
    outputBuffer[5] = readAfterElse(15, false);
    outputBuffer[6] = readAfterDoWhile(16, false);
    outputBuffer[7] = readAfterFor(17);
    outputBuffer[8] = readAfterDefer(18);
}

// CHECK: {{^}}10{{$}}
// CHECK-NEXT: {{^}}11{{$}}
// CHECK-NEXT: {{^}}12{{$}}
// CHECK-NEXT: {{^}}13{{$}}
// CHECK-NEXT: {{^}}14{{$}}
// CHECK-NEXT: {{^}}15{{$}}
// CHECK-NEXT: {{^}}16{{$}}
// CHECK-NEXT: {{^}}17{{$}}
// CHECK-NEXT: {{^}}18{{$}}
