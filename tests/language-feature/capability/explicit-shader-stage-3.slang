// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3503: 'main': function return value missing semantics
//TEST:SIMPLE(filecheck=CHECK,no-downstream-validation): -target hlsl -stage vertex -entry main -profile sm_5_0

//CHECK: warning[E38006]
[shader("fragment")]
float4 main()
{
    return float4(1.0f);
}
