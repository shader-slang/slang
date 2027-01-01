//TEST:SIMPLE(filecheck=VERTEX): -target spirv -entry vertexMain -stage vertex
//TEST:SIMPLE(filecheck=FRAGMENT): -target spirv -entry fragmentMain -stage fragment

// A pointer to a struct that points back to itself is passed from the vertex stage to the fragment
// stage. The pointer takes one location, and the fields after it take the locations that follow.

struct Node
{
    Node* next;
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
    float3 normal : NORMAL;
}

// VERTEX-DAG: OpDecorate %input_node Location 0
// VERTEX-DAG: OpDecorate %input_position Location 1
// VERTEX-DAG: OpDecorate %entryPointParam_vertexMain_node Location 0
// VERTEX-DAG: OpDecorate %entryPointParam_vertexMain_normal Location 1
// VERTEX-DAG: %Node_natural = OpTypeStruct %_ptr_PhysicalStorageBuffer_Node_natural %v4float
// VERTEX-DAG: %input_node = OpVariable %_ptr_Input_ulong Input

[shader("vertex")]
VertexOutput vertexMain(VertexInput input)
{
    VertexOutput output;
    output.position = input.position + input.node.value;
    output.node = input.node.next;
    output.normal = input.node.value.xyz;
    return output;
}

// FRAGMENT-DAG: OpDecorate %input_node Location 0
// FRAGMENT-DAG: OpDecorate %input_node Flat
// FRAGMENT-DAG: OpDecorate %input_normal Location 1
// FRAGMENT-DAG: %Node_natural = OpTypeStruct %_ptr_PhysicalStorageBuffer_Node_natural %v4float
// FRAGMENT-DAG: %input_node = OpVariable %_ptr_Input_ulong Input

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target
{
    return input.node.next.value + float4(input.normal, 0);
}
