//TEST:SIMPLE(filecheck=SPV): -entry main -stage compute -target spirv-asm
//TEST:REFLECTION(filecheck=REFLECT): -entry main -stage compute -target spirv -no-codegen

// The fields share source keys, but the two buffer uses have different array strides.
struct Data
{
    float first;
    float placed : packoffset(c0.y);
    float values[2];
    float tail;
};

ConstantBuffer<Data, Std140DataLayout> uniformData;
StructuredBuffer<Data, Std430DataLayout> storageData;
RWStructuredBuffer<float> result;

[numthreads(1, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    Data s = storageData[id.x];
    result[id.x] = uniformData.first + uniformData.placed + uniformData.values[1] +
                   uniformData.tail + s.first + s.placed + s.values[1] + s.tail;
}

// SPV-DAG: OpMemberDecorate %Data_std140 2 Offset 16
// SPV-DAG: OpMemberDecorate %Data_std140 3 Offset 48
// SPV-DAG: OpMemberDecorate %Data_std430 2 Offset 12
// SPV-DAG: OpMemberDecorate %Data_std430 3 Offset 20
// REFLECT: "name": "uniformData"
// REFLECT: "name": "values"
// REFLECT: "offset": 16, "size": 32, "elementStride": 16
// REFLECT: "name": "tail"
// REFLECT: "offset": 48
// REFLECT: "name": "storageData"
// REFLECT: "name": "values"
// REFLECT: "offset": 12, "size": 8, "elementStride": 4
// REFLECT: "name": "tail"
// REFLECT: "offset": 20
