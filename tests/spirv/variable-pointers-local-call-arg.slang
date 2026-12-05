//TEST:SIMPLE(filecheck=CHECK):-target spirv -profile spirv_1_6 -entry computeMain -stage compute -capability spvVariablePointersKHR -validate-with-downstream-compiler
//TEST:COMPARE_COMPUTE(filecheck-buffer=BUF, targets=vk):-xslang -capability -xslang spvVariablePointersKHR -output-using-type

// Verify that when SPV_KHR_variable_pointers is enabled, passing a derived pointer
// into a Function- or Private-storage variable to a non-inlined function still
// legalizes through a temporary variable. VariablePointers only lifts the
// memory-object-declaration rule for StorageBuffer and Workgroup pointers.

// CHECK: result code = 0

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

struct Pair
{
    int a;
    int b;
};

static Pair gPair;

[noinline]
void increment(inout int x, int delta)
{
    x += delta;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    Pair localPair = { int(tid.x) + 1, 10 };
    int localArr[2] = { 20, 30 };
    gPair = { 40, 50 };

    increment(localPair.b, 5);
    increment(localArr[1], 7);
    increment(gPair.b, 9);

    // BUF: 15
    // BUF-NEXT: 37
    // BUF-NEXT: 59
    outputBuffer[0] = localPair.b;
    outputBuffer[1] = localArr[1];
    outputBuffer[2] = gPair.b;
}
