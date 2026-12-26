//TEST:SIMPLE(filecheck=READ): -entry readOnly -target spirv-asm -O0 -validate-ir
//TEST:SIMPLE(filecheck=WRITE): -entry snapshot -target spirv-asm -O0 -validate-ir
//TEST:SIMPLE(filecheck=CPP): -entry mixed -target cpp -O0 -validate-ir

// Check that passing an element through an unsized buffer view lets the callee
// load just the fields it needs without copying the whole element.

struct Element
{
    float4 values[4];
}

StructuredBuffer<Element> input;
RWStructuredBuffer<Element> writable;
RWStructuredBuffer<float> output;

float readFields(Element element)
{
    return element.values[0].x + element.values[1].y;
}

float readBuffer(__UnsizedStructuredBuffer<Element> buffer, uint count)
{
    float sum = 0.0;
    for (uint i = 0; i < count; ++i)
        sum += readFields(buffer[i]);
    return sum;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void readOnly(uint3 tid : SV_DispatchThreadID)
{
    output[0] = readBuffer(input, tid.x);
}

// READ: OpEntryPoint
// READ-NOT: OpLoad %Element
// READ-NOT: OpCopyLogical
// READ-NOT: OpVariable %_ptr_Function_Element
// READ: OpFunctionCall %float %readFields {{%[a-zA-Z0-9_]+}}
// READ: %readFields = OpFunction %float
// READ: [[INDEX:%[a-zA-Z0-9_]+]] = OpFunctionParameter %uint
// READ: OpAccessChain {{%[a-zA-Z0-9_]+}} %input %int_0 [[INDEX]]
// READ-NOT: OpLoad %Element
// READ-NOT: OpCopyLogical

float readBeforeWrite(__UnsizedRWStructuredBuffer<Element> buffer, uint i)
{
    Element saved = buffer[i];
    buffer[i].values[0].x = 17.0;
    return readFields(saved);
}

[shader("compute")]
[numthreads(1, 1, 1)]
void snapshot(uint3 tid : SV_DispatchThreadID)
{
    output[0] = readBeforeWrite(writable, tid.x);
}

// The call must see the element as it was before the store.
// WRITE: [[SAVED:%[a-zA-Z0-9_]+]] = OpVariable {{%[a-zA-Z0-9_]+}} Function
// WRITE: [[LOADED:%[a-zA-Z0-9_]+]] = OpLoad %Element_std430
// WRITE: [[VALUE:%[a-zA-Z0-9_]+]] = OpCopyLogical {{%[a-zA-Z0-9_]+}} [[LOADED]]
// WRITE: OpStore [[SAVED]] [[VALUE]]
// WRITE: OpStore {{%[^ ]+}} %float_17
// WRITE: OpFunctionCall %float %readFields [[SAVED]]

[shader("compute")]
[numthreads(1, 1, 1)]
void mixed(uint3 tid : SV_DispatchThreadID)
{
    __UnsizedStructuredBuffer<Element> view = input;
    output[tid.x] = readFields(input[tid.y]) + readFields(view[tid.z]);
}

// Each specialized callee must use the access form from its own call site.
// CPP-DAG: return (&({{[^)]+}}->input_0)[
// CPP-DAG: return (&(UnsizedStructuredBuffer<
