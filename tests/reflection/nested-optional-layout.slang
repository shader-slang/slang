//TEST:REFLECTION(filecheck=CHECK):-stage compute -entry computeMain -target hlsl -no-codegen

// The reflected layout of an `Optional<Optional<int>>` is the layout of the struct that the
// generated code stores it in: the inner optional, an `int` and a `bool`, and then the `bool`
// of the outer optional. The field after it therefore starts at offset 12, not at offset 8.

// The contents of a constant buffer in which a field follows a nested optional.
struct Params
{
    Optional<Optional<int>> nested;
    int after;
}

ConstantBuffer<Params> gParams;
RWStructuredBuffer<int> gOutput;

// CHECK: "name": "nested"
// CHECK: "binding": {"kind": "uniform", "offset": 8, "size": 4,
// CHECK: "binding": {"kind": "uniform", "offset": 0, "size": 12,
// CHECK: "name": "after"
// CHECK: "binding": {"kind": "uniform", "offset": 12, "size": 4,

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    gOutput[0] = gParams.after;
    if (let inner = gParams.nested)
    {
        if (let value = inner)
            gOutput[1] = value;
    }
}
