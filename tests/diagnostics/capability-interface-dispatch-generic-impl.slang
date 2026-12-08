// The fold must compose through a generic implementation: Layer<H : IHelper>.eval
// delegates to helper.help, whose StructuredBuffer coopVecMatMul requirement must reach
// the entry point whether eval is called directly or through run<L : ILayer> — one
// generic-implementation level down from the dispatch.
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DDIRECT
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DBYTE_BUFFER
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DBYTE_BUFFER -DDIRECT

//CHECK: error[E36107]
//CHECK: see using of 'coopVecMatMul'

#if defined(BYTE_BUFFER)
#define MATRIX_TYPE ByteAddressBuffer
#else
#define MATRIX_TYPE StructuredBuffer<half>
#endif

interface IHelper
{
    CoopVec<half, 16> help(CoopVec<half, 16> x);
}

struct Helper : IHelper
{
    MATRIX_TYPE matrix;

    CoopVec<half, 16> help(CoopVec<half, 16> x)
    {
        return coopVecMatMul<half, 16>(
            x, CoopVecComponentType.Float16,
            matrix, 0, CoopVecComponentType.Float16,
            CoopVecMatrixLayout.RowMajor, false, 32);
    }
}

interface ILayer
{
    CoopVec<half, 16> eval(CoopVec<half, 16> x);
}

struct Layer<H : IHelper> : ILayer
{
    H helper;

    CoopVec<half, 16> eval(CoopVec<half, 16> x)
    {
        return helper.help(x);
    }
}

half run<L : ILayer>(L layer)
{
    return layer.eval(CoopVec<half, 16>(half(1.0)))[0];
}

uniform Layer<Helper> layer;
RWStructuredBuffer<half> output;

[shader("compute")]
[numthreads(32, 1, 1)]
void main(uint tid : SV_DispatchThreadID)
{
#if defined(DIRECT)
    output[tid] = layer.eval(CoopVec<half, 16>(half(1.0)))[0];
#else
    output[tid] = run(layer);
#endif
}
