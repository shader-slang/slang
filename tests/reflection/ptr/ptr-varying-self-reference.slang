//TEST:REFLECTION:-no-codegen -target spirv

// A pointer that is a varying parameter can point to a struct that points back to itself, either
// directly, as `Node` does, or through another struct, as `First` and `Second` do. Only the pointer
// is a varying parameter: it takes one location, and what it points to is reported as data in
// memory.

struct Node
{
    Node* next;
    float4 value;
}

struct First
{
    Second* second;
    float4 value;
}

struct Second
{
    First* first;
    float4 value;
}

struct VertexInput
{
    Node* node : NODE;
    float4 position : POSITION;
}

struct VertexOutput
{
    float4 position : SV_Position;
    Node* node : NODE;
}

struct FragmentInput
{
    Node* node : NODE;
    Node* nodes[2] : NODES;
    First* first : FIRST;
    float3 normal : NORMAL;
}

[shader("vertex")]
VertexOutput vertexMain(VertexInput input)
{
    VertexOutput output;
    output.position = input.position + input.node.value;
    output.node = input.node.next;
    return output;
}

[shader("fragment")]
float4 fragmentMain(FragmentInput input) : SV_Target
{
    return input.node.value + input.nodes[1].next.value + input.first.second.value +
           float4(input.normal, 0);
}
