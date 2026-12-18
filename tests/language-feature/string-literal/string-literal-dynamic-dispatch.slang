// A CPU target represents a `StringLiteral` as a pointer to the bytes of a string literal, so
// a struct that holds one is packed for dynamic dispatch like a struct that holds any other
// pointer. The test returns structs of two types through an interface, with a number that it
// reads from a buffer, and hashes the text that the selected method returns. A `String` in
// kernel code is a `StringLiteral`, so the `String` field of `Ground` is such a pointer as well.
//
// tests/language-feature/dynamic-dispatch/diagnose-string-in-impl.slang covers the targets
// that cannot pack the field.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK): -output-using-type

interface INamed
{
    StringLiteral getName();
}

struct Sky : INamed
{
    StringLiteral name;
    StringLiteral getName() { return name; }
}

struct Ground : INamed
{
    String name;
    int height;
    StringLiteral getName() { return name; }
}

INamed make(int index)
{
    if (index == 0)
    {
        Sky sky;
        sky.name = "sky";
        return sky;
    }
    Ground ground;
    ground.name = "ground";
    ground.height = 3;
    return ground;
}

// Return `slot` followed by the digit 1 when `hash` is the expected hash, and by the digit 0
// otherwise, so that each line of the output is different from the others.
int report(int slot, int hash, int expected)
{
    return slot * 10 + (hash == expected ? 1 : 0);
}

//TEST_INPUT:ubuffer(data=[0 1], stride=4):name inputBuffer
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    INamed first = make(inputBuffer[0]);
    INamed second = make(inputBuffer[1]);
    // CHECK: {{^}}11{{$}}
    outputBuffer[0] = report(1, getStringHash(first.getName()), getStringHash("sky"));
    // CHECK-NEXT: {{^}}21{{$}}
    outputBuffer[1] = report(2, getStringHash(second.getName()), getStringHash("ground"));
    // CHECK-NEXT: {{^}}30{{$}}
    outputBuffer[2] = report(3, getStringHash(second.getName()), getStringHash("sky"));
}
