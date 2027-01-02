// A pointer can point to data with a field of interface type: the value of such a field is data
// in memory, so the rule that a pointer cannot point to data that holds a resource does not
// apply to it, in a parameter or in a local variable.

//TEST:SIMPLE(filecheck=SPIRV): -target spirv -entry computeMain -stage compute -conformance PlainScale:IScale=0 -conformance OtherScale:IScale=1

interface IScale
{
    float4 scale();
}

// The two implementations have different sizes, so a value of type `IScale` has to hold either.
struct PlainScale : IScale
{
    float4 factor;
    float4 scale() { return factor; }
}

struct OtherScale : IScale
{
    float factor;
    float4 scale() { return float4(factor); }
}

// The data behind the pointers: a value of interface type next to plain data.
struct WithInterface
{
    IScale scaler;
    float4 value;
}

uniform WithInterface* gData;
StructuredBuffer<uint64_t> gAddresses;
RWStructuredBuffer<float4> output;

// SPIRV: OpEntryPoint
// SPIRV: OpTypePointer PhysicalStorageBuffer %WithInterface

[numthreads(1, 1, 1)]
void computeMain()
{
    WithInterface* local = (WithInterface*)gAddresses[0];
    output[0] = gData.scaler.scale() * gData.value + local.scaler.scale();
}
