//TEST:REFLECTION:-no-codegen -target spirv

// A pointer that is a varying parameter takes one semantic index and one location, like a scalar.
// The fields of the struct that it points to are data in memory: they have offsets and sizes in
// bytes, and neither a semantic nor a location.
//
// In `fragmentWholeStruct` the semantic `ATTR` is on the whole struct, so its fields take the
// indices in order: `leaf` is `ATTR0`, `leaves` is `ATTR1` and `ATTR2`, `weight` is `ATTR3` and
// `uv` is `ATTR4`.
//
// In `fragmentFields` the pointer has a semantic of its own, `LEAF`, with index 0.

struct Leaf
{
    float4 position;
    float2 uv;
}

struct WholeStructInput
{
    Leaf* leaf;
    Leaf* leaves[2];
    float weight;
    float2 uv;
}

struct FieldsInput
{
    Leaf* leaf : LEAF;
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentWholeStruct(WholeStructInput input : ATTR) : SV_Target
{
    return input.leaf.position * input.weight + input.leaves[1].position +
           float4(input.uv, 0, 0);
}

[shader("fragment")]
float4 fragmentFields(FieldsInput input) : SV_Target
{
    return input.leaf.position * input.weight;
}
