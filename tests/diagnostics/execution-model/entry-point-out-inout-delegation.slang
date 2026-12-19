// Semantic-carrying `out`/`inout` parameters of the intersection and ray-generation stages
// are the shapes the front end's varying-parameter error deliberately leaves to parameter
// binding, whose `DontExpectOutParametersForStage` diagnostic (E39017) names the stage and
// the passing mode. These entry points stay front-end-clean, so compilation reaches
// parameter binding and the delegated diagnostic fires; the exhaustive CHECK matching also
// pins that the front end's E38049 is absent for every one of them. The struct-carrying
// shape emits E39017 twice at the same span, a pre-existing parameter-binding behavior this
// test pins as-is. The scalar intersection shape is covered by the companion test
// stage-incompatible-out-param.slang; the `in` direction with a user semantic is NOT
// delegated and is covered by entry-point-compute-varying-param.slang.

//TEST:SIMPLE(diag=CHECK): -target spirv

struct StructWithSemanticFields
{
    float a : MY_SEMANTIC;
}

[shader("raygeneration")]
void raygenOutMain(out float3 x : MY_SEMANTIC)
//CHECK: E39017
//CHECK:                      ^ the 'raygeneration' stage does not support `out` or `inout` entry point parameters
{
    x = float3(0.0);
}

[shader("raygeneration")]
void raygenInoutMain(inout float x : MY_SEMANTIC)
//CHECK: E39017
//CHECK:                         ^ the 'raygeneration' stage does not support `out` or `inout` entry point parameters
{
    x = 0.0;
}

[shader("intersection")]
void isectInoutMain(inout float x : MY_SEMANTIC)
//CHECK: E39017
//CHECK:                        ^ the 'intersection' stage does not support `out` or `inout` entry point parameters
{
    x = 0.0;
}

[shader("intersection")]
void isectOutStructMain(out StructWithSemanticFields s)
//CHECK:                                             ^ the 'intersection' stage does not support `out` or `inout` entry point parameters
//CHECK:                                             ^ the 'intersection' stage does not support `out` or `inout` entry point parameters
//CHECK: E39017
//CHECK: E39017
{
    s.a = 1.0;
}
