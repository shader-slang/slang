//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=NO_COPY):-target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute

// The `for`-`in` loop is part of Slang 202c.
#language slang 202c

// Checks that the loop `for (x in array)` reads each element where the array is stored and
// makes no copy of the array: for an array in a constant buffer, for an array in an element of
// a structured buffer, for a generic function that gets such an array, and for a local array.
// A sequence hands out its elements through a cursor so that this holds: an iterator, which
// hands out the elements by itself, would have to contain the array.

struct Params
{
    float weights[256];
    int count;
}

struct Item
{
    float weights[64];
    int count;
}

ConstantBuffer<Params> gParams;
StructuredBuffer<Item> gItems;
StructuredBuffer<float> gInput;
RWStructuredBuffer<float> outputBuffer;

float sumUniform()
{
    float total = 0;
    for (w in gParams.weights)
        total += w;
    return total;
}

float sumBufferElement(uint index)
{
    float total = 0;
    for (w in gItems[index].weights)
        total += w;
    return total;
}

float sumAll<S : IEnumerable<float>>(S sequence)
{
    float total = 0;
    for (w in sequence)
        total += w;
    return total;
}

float sumLocal(uint first)
{
    float values[64];
    for (int i = 0; i < 64; i++)
        values[i] = gInput[first + i];
    float total = 0;
    for (v in values)
        total += v;
    return total;
}

// Each loop reads one element of the array per iteration. The generic function is specialized
// for the array in the constant buffer and has no parameter left.
// HLSL-DAG: = gParams_0.weights_{{[0-9]+}}[{{[A-Za-z0-9_]+}}];
// HLSL-DAG: = gItems_0[index_0].weights_{{[0-9]+}}[{{[A-Za-z0-9_]+}}];
// HLSL-DAG: = values_0[{{[A-Za-z0-9_]+}}];
// HLSL-DAG: float sumAll_0()

// The two methods of an array are inlined, and no variable is initialized with a whole array.
// NO_COPY: struct Params_0
// NO_COPY-NOT: readAndMoveNext
// NO_COPY-NOT: makeCursor
// NO_COPY-NOT: {{\[(64|256)L?\] = }}

// No instruction loads or builds a whole array.
// SPIRV: OpEntryPoint
// SPIRV-NOT: OpLoad %_arr_
// SPIRV-NOT: OpCompositeConstruct %_arr_

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    outputBuffer[0] = sumUniform();
    outputBuffer[1] = sumBufferElement(id.x);
    outputBuffer[2] = sumAll(gParams.weights);
    outputBuffer[3] = sumLocal(id.x);
}
