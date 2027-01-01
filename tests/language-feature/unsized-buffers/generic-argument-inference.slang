//TEST:SIMPLE(filecheck=CHECK): -target hlsl -entry main

T first<T>(__UnsizedStructuredBuffer<T> values)
{
    return values[0];
}

T readAt<T, L : IBufferDataLayout>(__UnsizedStructuredBuffer<T, L> values, uint i)
{
    return values[i];
}

void copyFirst<T, L : IBufferDataLayout>(__UnsizedRWStructuredBuffer<T, L> values)
{
    values[1] = values[0];
}

struct Erased {}
Erased selectBuffer<T>(__UnsizedStructuredBuffer<T> buffer) { return {}; }
uint selectBuffer<T>(StructuredBuffer<T> buffer) { return 1; }

StructuredBuffer<uint> values;
ConstantBuffer<StructuredBuffer<uint>> wrappedValues;
StructuredBuffer<float, ScalarDataLayout> input;
RWStructuredBuffer<float, ScalarDataLayout> output;

[shader("compute")]
[numthreads(1, 1, 1)]
void main()
{
    output[0] = readAt(input, first(values));
    copyFirst(output);
    output[2] = first(wrappedValues);
    uint exact = selectBuffer(values);
    output[3] = exact;
}

// CHECK-DAG: uint first_{{[0-9]+}}(StructuredBuffer<uint
// CHECK-DAG: float readAt_{{[0-9]+}}(StructuredBuffer<float
// CHECK-DAG: void copyFirst_{{[0-9]+}}(RWStructuredBuffer<float
