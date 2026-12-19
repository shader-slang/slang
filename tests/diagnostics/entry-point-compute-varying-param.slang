// A compute entry point exchanges data with the pipeline through uniform parameters (resource
// types are uniform by default), system value semantics (e.g. SV_DispatchThreadID) and explicit
// 'uniform' parameters. A parameter that carries a user-defined semantic would be a varying
// input, and compute entry points have no varying inputs, so the front end rejects it instead
// of leaving every code generator to emit a shape its target cannot accept.
//
// The parameters that do not carry a user-defined semantic keep their existing behavior:
// `noSem` is automatically converted to uniform, `u` is explicit uniform, `tid` is a system
// value input, and `output` is uniform because resource types are uniform parameters by
// default. `userSem` carries a user-defined semantic directly, and the fields of
// `structWithSemFields` carry semantics, so both are varying inputs and are rejected.
//
// The companion test entry-point-mod-errors.slang covers the 'packoffset' spelling of the
// error; tests/language-feature/shader-params/entry-point-uniform-params-implicit.slang
// covers the auto-uniform conversion that keeps parameters without any semantic working.

//TEST:SIMPLE(diag=CHECK): -target spirv -entry computeMain

struct StructWithSemanticFields
{
    float a : MY_SEMANTIC;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(
    float noSem,
//CHECK:  ^^^^^ entry point parameter treated as uniform
//CHECK:  ^^^^^ parameter 'noSem' is treated as 'uniform' because it does not have a system-value semantic.
    uniform float u,
    uint tid : SV_DispatchThreadID,
    RWStructuredBuffer<float> output,
    float userSem : MY_OTHER_SEMANTIC,
//CHECK:  ^^^^^^^ entry point parameter cannot be varying on this stage
//CHECK:  ^^^^^^^ entry point parameter 'userSem' cannot be varying on the 'compute' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic (resource types are uniform by default)
    StructWithSemanticFields structWithSemFields)
//CHECK:                     ^^^^^^^^^^^^^^^^^^^ entry point parameter cannot be varying on this stage
//CHECK:                     ^^^^^^^^^^^^^^^^^^^ entry point parameter 'structWithSemFields' cannot be varying on the 'compute' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic (resource types are uniform by default)
{
    output[0] = noSem + u + tid + userSem + structWithSemFields.a;
}
