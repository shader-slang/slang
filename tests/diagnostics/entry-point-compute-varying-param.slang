// A compute entry point exchanges data with the pipeline through uniform parameters (resource
// types are uniform by default), system value semantics (e.g. SV_DispatchThreadID) and explicit
// 'uniform' parameters. A parameter that carries a user-defined semantic would be a varying
// input, and compute entry points have no varying inputs, so the front end rejects it instead
// of leaving every code generator to emit a shape its target cannot accept. A struct is
// affected only when every transitive field carries a semantic: a fully-annotated struct of
// system values is a group of system value inputs and stays accepted, while a struct with any
// un-annotated field takes the auto-uniform conversion. A `Conditional<T, false>` parameter
// allocates no input and is left alone.
//
// The parameters that do not carry a user-defined semantic keep their existing behavior:
// `noSem` and `partial` are automatically converted to uniform (with the E38040 warning), `u`
// is explicit uniform, `tid` is a system value input, `svIn` is a group of system value
// inputs, `condOff` is a compile-time-absent conditional, and `output` is uniform because
// resource types are uniform parameters by default. `regSem`, `userSem`, `condOn` and
// `structWithSemFields` are varying inputs and are rejected. The ray-generation entry point
// pins the same rule on a second stage of the same class.
//
// The companion test entry-point-mod-errors.slang covers the 'packoffset' spelling of the
// error; tests/language-feature/shader-params/entry-point-uniform-params-implicit.slang
// covers the auto-uniform conversion that keeps parameters without any semantic working.

//TEST:SIMPLE(diag=CHECK): -target spirv

struct StructWithSemanticFields
{
    float a : MY_SEMANTIC;
}

struct StructOfSystemValues
{
    uint3 tid : SV_DispatchThreadID;
}

struct PartiallyAnnotatedStruct
{
    float a : MY_SEMANTIC;
    float b;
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
    float regSem : register(r1),
//CHECK:  ^^^^^^ entry point parameter cannot be varying on this stage
//CHECK:  ^^^^^^ entry point parameter 'regSem' cannot be varying on the 'compute' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic
//CHECK:  ^^^^^^ modifier on entry point parameter is unsupported
//CHECK:  ^^^^^^ keyword 'register' on parameter 'regSem' is unsupported on entry point parameters and will be ignored
    float userSem : MY_OTHER_SEMANTIC,
//CHECK:  ^^^^^^^ entry point parameter cannot be varying on this stage
//CHECK:  ^^^^^^^ entry point parameter 'userSem' cannot be varying on the 'compute' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic
    StructOfSystemValues svIn,
    Conditional<float, false> condOff : TEXCOORD0,
    Conditional<float, true> condOn : TEXCOORD0,
//CHECK:                     ^^^^^^ entry point parameter cannot be varying on this stage
//CHECK:                     ^^^^^^ entry point parameter 'condOn' cannot be varying on the 'compute' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic
    StructWithSemanticFields structWithSemFields,
//CHECK:                     ^^^^^^^^^^^^^^^^^^^ entry point parameter cannot be varying on this stage
//CHECK:                     ^^^^^^^^^^^^^^^^^^^ entry point parameter 'structWithSemFields' cannot be varying on the 'compute' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic
    PartiallyAnnotatedStruct partial)
//CHECK:                     ^^^^^^^ entry point parameter treated as uniform
//CHECK:                     ^^^^^^^ parameter 'partial' is treated as 'uniform' because it does not have a system-value semantic.
{
    output[0] = noSem + u + tid.x + userSem + structWithSemFields.a + partial.b;
}

[shader("raygeneration")]
void raygenMain(float x : MY_SEMANTIC)
//CHECK:              ^ entry point parameter cannot be varying on this stage
//CHECK:              ^ entry point parameter 'x' cannot be varying on the 'raygeneration' stage, which cannot exchange varying data with the pipeline; mark the parameter 'uniform' or give it a system value semantic
{
}
