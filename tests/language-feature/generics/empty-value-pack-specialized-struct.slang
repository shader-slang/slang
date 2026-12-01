//TEST:COMPARE_COMPUTE(filecheck-buffer=CHECK):-cpu -output-using-type

// A struct specialized with an empty value pack must compile for shader targets too. The runtime
// type identity of `Shape<4>` records its empty `Tail` pack; tuple lowering used to rewrite that
// pack into an empty struct value that type legalization could not handle.

struct Shape<let Head : int, let each Tail : int>
{
    int value;
}

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Shape<4> empty = { 4 };
    Shape<5, 6, 7> nonEmpty = { 5 };
    outputBuffer[0] = empty.value;
    outputBuffer[1] = nonEmpty.value;
}

// CHECK: 4
// CHECK-NEXT: 5
