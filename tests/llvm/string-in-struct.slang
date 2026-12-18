// A `String` in code for an LLVM target is a pointer to the bytes of a text that is known when
// the program is compiled. The test puts one into a struct and passes the struct to a function
// with `-O0 -g3`, which gives the parameter a stack slot, so the struct needs the layout of a
// struct that holds a pointer.
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK): -Xslang -O0 -Xslang -g3
//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

struct Named
{
    String name;
    int value;
}

public void consume<each T>(expand each T info)
{
}

[numthreads(1, 1, 1)]
void computeMain()
{
    Named named = Named("hello, world", 7);
    consume(named);
    // CHECK: {{^}}7{{$}}
    outputBuffer[0] = named.value;
}
