//TEST:SIMPLE(diag=DIAG,exit-code=0): -target metal -entry fragMain -stage fragment

// The attribute only applies to compute, mesh and amplification entry points.

[metal_runtime_threads_per_threadgroup]
/*DIAG:
 ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ warning E38056
 ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ has no effect on this
*/
float4 fragMain() : SV_Target
{
    return float4(1.0);
}
