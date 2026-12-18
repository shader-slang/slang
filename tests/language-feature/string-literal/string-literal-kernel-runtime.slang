// Kernel code for a CPU target has no strings that the program computes, so a `String` in it is
// a `StringLiteral`, and a CPU target represents a `StringLiteral` as a pointer to the bytes of
// a string literal. The program can therefore select a text when it runs. The test selects
// texts with a number that it reads from a buffer, keeps them in local variables, in a field
// and in an array, passes one through a function that calls itself, and hashes what it
// selected. `getStringHash` of such a text is computed when the program runs, and it has to be
// the number that the compiler computes for the literal.
//
// The test runs for kernel C++ and for LLVM, and once more for each as a module of Slang 202c.
// The last line checks the form of the generated C++.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK): -output-using-type
//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=CHECK): -output-using-type -xslang -DSLANG202C=1
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK): -output-using-type -xslang -DSLANG202C=1
//TEST:SIMPLE(filecheck=CPP):-target cpp -entry computeMain -stage compute

#if defined(SLANG202C)
#language 202c
#endif

struct Label
{
    StringLiteral name;
    int id;
}

// CPP: const char* name_{{[0-9]+}};

// The last text has a byte above 0x7F, and the hash of the first one does not fit in a
// positive `int`.
static const StringLiteral kNames[3] = { "ground", "sky", "h\u00e9llo" };

int hashOf(StringLiteral name)
{
    return getStringHash(name);
}

// A function that calls itself, so its parameter is the text of no single call.
int hashAfter(StringLiteral name, int depth)
{
    if (depth == 0)
        return getStringHash(name);
    return hashAfter(name, depth - 1);
}

// Return `slot` followed by the digit 1 when `hash` is the expected hash, and by the digit 0
// otherwise, so that each line of the output is different from the others.
int report(int slot, int hash, int expected)
{
    return slot * 10 + (hash == expected ? 1 : 0);
}

//TEST_INPUT:ubuffer(data=[1], stride=4):name inputBuffer
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    int index = inputBuffer[0];
    bool flag = index > 0;

    StringLiteral many = "many";
    StringLiteral one = "one";
    StringLiteral selected = flag ? many : one;
    // CPP: _getStringHash_{{[0-9]+}}(
    // CHECK: {{^}}11{{$}}
    outputBuffer[0] = report(1, getStringHash(selected), getStringHash("many"));

    Label label;
    label.name = flag ? kNames[0] : kNames[1];
    label.id = 7;
    // CHECK-NEXT: {{^}}21{{$}}
    outputBuffer[1] = report(2, getStringHash(label.name), getStringHash("ground"));
    // CHECK-NEXT: {{^}}30{{$}}
    outputBuffer[2] = report(3, getStringHash(label.name), getStringHash("sky"));

    // CHECK-NEXT: {{^}}41{{$}}
    outputBuffer[3] = report(4, hashOf(kNames[index]), getStringHash("sky"));
    // CHECK-NEXT: {{^}}51{{$}}
    outputBuffer[4] = report(5, hashOf(kNames[index + 1]), getStringHash("h\u00e9llo"));
    // CHECK-NEXT: {{^}}61{{$}}
    outputBuffer[5] = report(6, hashAfter(kNames[index - 1], 3), getStringHash("ground"));

    // A `String` of kernel code is such a pointer as well.
    String legacy = flag ? "yes" : "no";
    // CHECK-NEXT: {{^}}71{{$}}
    outputBuffer[6] = report(7, getStringHash(legacy), getStringHash("yes"));
}
