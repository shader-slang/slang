//TEST:REFLECTION:-no-codegen -target spirv

// A pointer that is a varying parameter can point to a global generic type parameter that has no
// argument yet. What the pointer points to is not known before the parameter gets its argument, so
// the layout of such a program reports the pointer and leaves the check of the pointed-to data to
// the layout of the specialized program.

interface IData
{
    float get();
}

type_param TData : IData;

struct FragmentInput
{
    TData* data : DATA;
    float weight : WEIGHT;
}

[shader("fragment")]
float4 fragmentMain(FragmentInput input) : SV_Target
{
    return float4(input.weight);
}
