// A value of interface type cannot be a varying parameter, but a pointer to one can: the pointer is
// what is passed from stage to stage, and the value of interface type is data in memory that the
// pointer points to. The same goes for a pointer to a struct that has a field of interface type.

//TEST:SIMPLE(filecheck=FIELD): -target spirv -entry fragmentField -stage fragment -conformance "Half:IScale" -conformance "Twice:IScale"
//TEST:SIMPLE(filecheck=FIELD): -target spirv -entry fragmentField -stage fragment -conformance "Half:IScale" -conformance "Twice:IScale" -std 2026
//TEST:SIMPLE(filecheck=DIRECT): -target spirv -entry fragmentDirect -stage fragment -conformance "Half:IScale" -conformance "Twice:IScale"
//TEST:SIMPLE(filecheck=DIRECT): -target spirv -entry fragmentDirect -stage fragment -conformance "Half:IScale" -conformance "Twice:IScale" -std 2026

interface IScale
{
    float scale();
}

struct Half : IScale
{
    float bias;
    float scale() { return 0.5 + bias; }
}

struct Twice : IScale
{
    float2 pair;
    float scale() { return 2.0 * pair.x; }
}

struct WithInterface
{
    IScale scaler;
    float4 value;
}

struct FieldInput
{
    WithInterface* data : DATA;
    float weight : WEIGHT;
}

// FIELD-DAG: OpDecorate %input_data Location 0
// FIELD-DAG: OpDecorate %input_weight Location 1
// FIELD-DAG: %input_data = OpVariable %_ptr_Input_ulong Input
// FIELD: OpSwitch

[shader("fragment")]
float4 fragmentField(FieldInput input) : SV_Target
{
    return input.data.value * input.data.scaler.scale() * input.weight;
}

struct DirectInput
{
    IScale* scaler : SCALER;
    float weight : WEIGHT;
}

// DIRECT-DAG: OpDecorate %input_scaler Location 0
// DIRECT-DAG: OpDecorate %input_weight Location 1
// DIRECT-DAG: %input_scaler = OpVariable %_ptr_Input_ulong Input
// DIRECT: OpSwitch

[shader("fragment")]
float4 fragmentDirect(DirectInput input) : SV_Target
{
    return float4(input.scaler.scale() * input.weight);
}
