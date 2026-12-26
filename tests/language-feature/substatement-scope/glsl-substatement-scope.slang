//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=BUF):-entry computeMain -source-language glsl
#version 460

// GLSL scopes a declaration in an `if` or `else` statement to the end of that
// statement, and the body of a `do`-`while` loop introduces a new scope whether
// the body is simple or compound (GLSL 4.60, section 4.2 "Scoping"). Slang
// parses GLSL sources with the same parser as Slang sources, so an unbraced
// body gets its own scope here too. See shader-slang/slang#12266.

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
buffer OutputBlock
{
    int data[];
} outputBuffer;

// The example from section 4.2: the `while` test and the `return` read the
// outer `i`, because the body's `i` is scoped to the body.
int doWhileBodyScope()
{
    int i = 17;
    do
        int i = 4;
    while (i == 0);
    return i;
}

// The `return` reads the parameter `i`, not the `i` declared by the `if` body.
int ifBodyScope(int i, bool c)
{
    if (c) int i = 1;
    return i;
}

layout(local_size_x = 1) in;
void computeMain()
{
    outputBuffer.data[0] = doWhileBodyScope();
    outputBuffer.data[1] = ifBodyScope(7, true);
    // The buffer is printed in hexadecimal: 0x11 is 17.
    // BUF: {{^}}11{{$}}
    // BUF-NEXT: {{^}}7{{$}}
}
