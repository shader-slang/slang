// TODO: Remove `no-downstream-validation` when the Metal compiler accepts the output. The Metal
// compiler reports an error at the pointer field `p`.
//TEST:SIMPLE(filecheck=METAL,no-downstream-validation): -target metal -entry fragmentMain -stage fragment

// A pointer that is a varying parameter keeps the semantic index it was declared with: `P` is
// `P0`, which Metal spells `user(P)`, and the next field is not affected by the pointer.

struct FragmentInput
{
    float* p : P;
    float x : X;
}

// METAL-DAG: float device* p_{{[0-9]+}} {{\[\[}}user(P){{\]\]}};
// METAL-DAG: float x_{{[0-9]+}} {{\[\[}}user(X){{\]\]}};

[shader("fragment")]
float4 fragmentMain(FragmentInput input) : SV_Target
{
    return float4(*input.p + input.x);
}
