// A pointer can only point to data in memory. A texture, a sampler or a buffer is not data in
// memory on a target such as SPIR-V or Metal: the compiler takes such a resource out of the data
// that holds it and binds it on its own, and it cannot do that for data behind a pointer.
//
// The pointers in this test are not in the parameters of the program, so its layout does not
// show them: they are local variables, parameters and results of functions, and fields of
// structs that only the code uses, and for some of them the type is known only after
// specialization. The compiler reports each such pointer type once, at a use of that type, and
// it reports the same with debug information.

//TEST:SIMPLE(diag=CHECK): -target spirv -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK): -target metal -entry computeMain -stage compute
//TEST:SIMPLE(diag=CHECK): -target spirv -entry computeMain -stage compute -g2
//TEST:SIMPLE(diag=CHECK): -target metal -entry computeMain -stage compute -g2

StructuredBuffer<uint64_t> gAddresses;
RWStructuredBuffer<float4> output;

// A local variable; the code reads the texture.
struct LocalUsed
{
    Texture2D texture;
    float4 value;
}

float4 testLocalUsed()
{
    LocalUsed* data = (LocalUsed*)gAddresses[0];
//CHECK:              ^ error E38208
//CHECK:              ^ a pointer cannot point to 'LocalUsed'
    return data.texture.Load(int3(0, 0, 0)) + data.value;
}

// A local variable; the code never reads the texture.
struct LocalUnused
{
    Texture2D texture;
    float4 value;
}

float4 testLocalUnused()
{
    LocalUnused* data = (LocalUnused*)gAddresses[1];
//CHECK:                ^ error E38208
//CHECK:                ^ a pointer cannot point to 'LocalUnused'
    return data.value;
}

// A parameter and the result of a function.
struct ParamData
{
    SamplerState sampler;
    float4 value;
}

[noinline]
ParamData* advance(ParamData* data, int count)
//CHECK:                      ^^^^ error E38208
//CHECK:                      ^^^^ a pointer cannot point to 'ParamData'
{
    return data + count;
}

float4 testParameter()
{
    return advance(Ptr<ParamData>(gAddresses[2]), 1).value;
}

// The parameter of a generic function, whose type is known only after specialization.
interface IValue
{
    float4 getValue();
}

// `GenericData` holds a buffer and `PlainData` does not, so the same generic function is an error
// for a pointer to the first and legal for a pointer to the second.
struct GenericData : IValue
{
    StructuredBuffer<float4> values;
    float4 value;
    float4 getValue() { return value; }
}

struct PlainData : IValue
{
    float4 value;
    float4 getValue() { return value; }
}

[noinline]
float4 readAt<T : IValue>(Ptr<T> data, int index)
//CHECK:                         ^^^^ error E38208
//CHECK:                         ^^^^ a pointer cannot point to 'GenericData'
{
    return data[index].getValue();
}

float4 testGeneric()
{
    return readAt(Ptr<GenericData>(gAddresses[3]), 1) + readAt(Ptr<PlainData>(gAddresses[4]), 1);
}

// A field of a struct that only the code uses.
struct FieldData
{
    Texture2D texture;
    float4 value;
}

// `current` points to the record to read next, and `remaining` counts the records that are left.
struct Cursor
{
    FieldData* current;
    int remaining;
}

[noinline]
Cursor makeCursor(uint64_t address, int count)
{
    Cursor cursor;
    cursor.current = (FieldData*)address;
    cursor.remaining = count;
    return cursor;
}

// Reads two `FieldData` records through a `Cursor` that is made from an address, and returns the
// sum of their values. No variable, parameter or result has the pointer type: only the field
// `Cursor::current` has it.
float4 testField()
{
    Cursor cursor = makeCursor(gAddresses[5], 2);
    float4 sum = 0;
    while (cursor.remaining > 0)
    {
        sum += cursor.current.value;
        cursor.current = cursor.current + 1;
//CHECK:                                ^ error E38208
//CHECK:                                ^ a pointer cannot point to 'FieldData'
        cursor.remaining--;
    }
    return sum;
}

// A field of a generic struct.
struct HeldData
{
    Texture2D texture;
    float4 value;
}

// `Holder<T>` holds a pointer to data of its type parameter, so the pointer type exists only once
// the struct is specialized.
struct Holder<T>
{
    T* data;
    float4 scale;
}

[noinline]
float4 readHolder(Holder<HeldData> holder)
{
    return holder.data.value * holder.scale;
//CHECK:               ^^^^^ error E38208
//CHECK:               ^^^^^ a pointer cannot point to 'HeldData'
}

float4 testGenericStruct()
{
    Holder<HeldData> holder;
    holder.data = (HeldData*)gAddresses[6];
    holder.scale = 2;
    return readHolder(holder);
}

// The resource is behind a second pointer: the pointer to `Middle` is fine by itself, and the
// pointer to `LeafData` in it is not.
struct LeafData
{
    Texture2D texture;
    float4 value;
}

struct Middle
/*CHECK:
       ^^^^^^ error E38208
       ^^^^^^ a pointer cannot point to 'LeafData'
*/
{
    LeafData* links[2];
    float4 value;
}

float4 testNested()
{
    Middle* middle = (Middle*)gAddresses[7];
    return middle.value;
}

// The struct that the pointer points to has a sampler, and points back to itself.
struct SamplerNode
{
    SamplerNode* next;
    SamplerState sampler;
    float4 value;
}

float4 testCycle()
{
    SamplerNode* node = (SamplerNode*)gAddresses[8];
    return node.next.value;
//CHECK:        ^^^^ error E38208
//CHECK:        ^^^^ a pointer cannot point to 'SamplerNode'
}

// The pointer points straight to a texture.
float4 testDirect()
{
    Texture2D<float4>* texture = (Texture2D<float4>*)gAddresses[9];
//CHECK:                         ^ error E38208
//CHECK:                         ^ a pointer cannot point to 'Texture2D'
    return (*texture).Load(int3(0, 0, 0));
}

// The address of a constant buffer, which a function that is not inlined receives.
struct Constants
{
    float4 value;
}

ConstantBuffer<Constants> gConstants;

[noinline]
float4 readConstants(ConstantBuffer<Constants>* constants)
//CHECK:                                        ^^^^^^^^^ error E38208
//CHECK:                                        ^^^^^^^^^ a pointer cannot point to 'cbuffer<Constants>'
{
    return (*constants).value;
}

float4 testConstantBufferAddress(ConstantBuffer<Constants> constants)
{
    return readConstants(__getAddress(constants));
}

// A pointer that the code reads through, next to local variables of a struct with such a pointer
// as a field, which no code is left for. With debug information, the debug variables keep the
// struct, and the compiler still reports the pointer at its use by the code.
struct UnreadData
{
    Texture2D texture;
    float4 value;
}

// `UnreadHolder` has such a pointer as its field. Only the local variables of `ignoreHolders` have
// this type, so with debug information only their debug variables keep it.
struct UnreadHolder
{
    UnreadData* data;
}

float4 readKept()
{
    UnreadData* kept = (UnreadData*)gAddresses[12];
//CHECK:               ^ error E38208
//CHECK:               ^ a pointer cannot point to 'UnreadData'
    return kept.value;
}

float4 ignoreHolders()
{
    UnreadHolder unreadHolder;
    UnreadHolder unreadCopy;
    unreadCopy = unreadHolder;
    return float4(0);
}

float4 testNextToUnusedStruct()
{
    return readKept() + ignoreHolders();
}

// A struct with such a pointer as a field, which the code makes from plain data. The code that
// `reinterpret` becomes has no location, so the compiler reports the pointer at the struct.
//
// `RawRecord` is the plain data in the buffer: it holds an address, not a pointer.
struct RawRecord
{
    uint64_t address;
    uint64_t count;
}

// `RecordData` is the data with a texture that the pointer in a `Record` points to.
struct RecordData
{
    Texture2D texture;
    float4 value;
}

// `Record` is the struct that the code reinterprets a `RawRecord` as. It has a pointer to
// `RecordData` where `RawRecord` has an address.
struct Record
/*CHECK:
       ^^^^^^ error E38208
       ^^^^^^ a pointer cannot point to 'RecordData'
*/
{
    RecordData* data;
    uint64_t count;
}

StructuredBuffer<RawRecord> gRecords;

float4 testReinterpreted()
{
    Record record = reinterpret<Record>(gRecords[0]);
    return float4(record.count);
}

// A pointer to plain data is fine, and so is a pointer to data with a `DescriptorHandle`, which
// is the type for a resource that is stored in memory. A struct with a texture that the code
// passes by value or as an `inout` parameter is fine as well.
struct WithHandle
{
    DescriptorHandle<Texture2D> texture;
    float4 value;
}

struct WithTexture
{
    Texture2D texture;
    float4 value;
}

uniform WithTexture gValue;

[noinline]
float4 readHandle(WithHandle* data)
{
    return data.texture.Load(int3(0, 0, 0)) + data.value;
}

[noinline]
void scale(inout WithTexture data, float factor)
{
    data.value *= factor;
}

float4 testAllowed()
{
    PlainData* plain = (PlainData*)gAddresses[10];
    WithTexture copy = gValue;
    scale(copy, 2);
    return plain.value + readHandle((WithHandle*)gAddresses[11]) +
           copy.texture.Load(int3(0, 0, 0)) + copy.value;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    output[0] = testLocalUsed() + testLocalUnused() + testParameter() + testGeneric() +
                testField() + testGenericStruct() + testNested() + testCycle() + testDirect() +
                testConstantBufferAddress(gConstants) + testNextToUnusedStruct() +
                testReinterpreted() + testAllowed();
}
