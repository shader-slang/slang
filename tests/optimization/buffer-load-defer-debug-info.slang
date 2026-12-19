//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain -stage compute -line-directive-mode none -g1
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain -stage compute -line-directive-mode none -g2
//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry computeMain -stage compute -line-directive-mode none -g3
//TEST:COMPARE_COMPUTE(targets=cpu+vk, filecheck-buffer=BUF):-output-using-type -Xslang -g2

// Test that debug information does not keep a copy of a whole value that the program reads only
// by element. Each function below loads a whole `Table<int>` and reads one element of it per
// loop iteration. With debug information, the instructions between the load and the read include
// the line and scope markers and the debug variables of `total` and `i`, none of which writes
// `table`. A local of a generic struct type has no debug variable of its own, so no debug
// instruction uses the loaded value.

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

struct Table<T>
{
    T values[16];

    [ForceInline]
    T get(int index) { return values[index]; }
}

// CHECK-LABEL: sumThroughLet_0(
// CHECK-NOT: Table_{{[0-9]+}} _S
int sumThroughLet(int first)
{
    Table<int> table;
    for (int i = 0; i < 16; i++)
        table.values[i] = first + i;
    let bound = table;
    int total = 0;
    for (int i = 0; i < 16; i++)
        total += bound.values[i];
    return total;
}

// CHECK-LABEL: sumThroughInlinedMethod_0(
// CHECK-NOT: Table_{{[0-9]+}} _S
int sumThroughInlinedMethod(int first)
{
    Table<int> table;
    for (int i = 0; i < 16; i++)
        table.values[i] = first + i;
    int total = 0;
    for (int i = 0; i < 16; i++)
        total += table.get(i);
    return total;
}

// A store to `table` between the load and the reads keeps the copy, with or without debug
// information: `bound` holds the elements from before the store.
//
// CHECK-LABEL: sumAfterModification_0(
// CHECK: Table_{{[0-9]+}} _S{{[0-9]+}} = table_{{[0-9]+}};
int sumAfterModification(int first)
{
    Table<int> table;
    for (int i = 0; i < 16; i++)
        table.values[i] = first + i;
    let bound = table;
    table.values[3] = 100;
    int total = table.values[3];
    for (int i = 0; i < 16; i++)
        total += bound.values[i];
    return total;
}

// CHECK-LABEL: computeMain(
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    int first = int(dispatchThreadID.x);

    // BUF: {{^}}120{{$}}
    outputBuffer[0] = sumThroughLet(first);
    // BUF-NEXT: {{^}}120{{$}}
    outputBuffer[1] = sumThroughInlinedMethod(first);
    // BUF-NEXT: {{^}}220{{$}}
    outputBuffer[2] = sumAfterModification(first);
}
