// A capability requirement of an interface implementation must reach the selected
// entry point through interface dispatch: the StructuredBuffer overload of
// coopVecMatMul is not available on HLSL SM 6.10 (it lowers to dx::linalg, which
// loads matrices only from ByteAddressBuffer), so the compute entry point must be
// rejected whether the call is direct, reached through run<L : ILayer>, or selected
// as a generic entry point.
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DDIRECT
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry genericMain<Layer> -stage compute -target hlsl -profile sm_6_10 -no-codegen
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry staticMain -stage compute -target hlsl -profile sm_6_10 -no-codegen
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DBYTE_BUFFER
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DBYTE_BUFFER -DDIRECT
//TEST:SIMPLE: -entry genericMain<Layer> -stage compute -target hlsl -profile sm_6_10 -no-codegen -DBYTE_BUFFER
// A dispatch under a __target_switch / __stage_switch case is only conditionally
// required, so the scan does not descend into case bodies and the dispatch keeps its
// definition-time behavior. The TARGET_SWITCH runs use a case that does not match the
// compile target and the STAGE_SWITCH run's case content stays stage-conditional; all
// three compile clean, as do the equivalent direct calls. The matching-case pair
// documents the accepted limitation of use-site folding: the dispatch under
// `case hlsl:` compiles clean while the equivalent direct call is rejected.
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DTARGET_SWITCH
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DTARGET_SWITCH -DDIRECT
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DSTAGE_SWITCH
//TEST:SIMPLE: -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DMATCHING_SWITCH
//DIAGNOSTIC_TEST:SIMPLE(filecheck=CHECK,exit-code=2): -entry main -stage compute -target hlsl -profile sm_6_10 -no-codegen -DMATCHING_SWITCH -DDIRECT

//CHECK: error[E36107]
//CHECK: see using of 'coopVecMatMul'

#if defined(BYTE_BUFFER)
#define MATRIX_TYPE ByteAddressBuffer
#else
#define MATRIX_TYPE StructuredBuffer<half>
#endif

interface ILayer
{
    CoopVec<half, 16> eval(CoopVec<half, 16> x);
}

struct Layer : ILayer
{
    MATRIX_TYPE matrix;

    CoopVec<half, 16> eval(CoopVec<half, 16> x)
    {
        return coopVecMatMul<half, 16>(
            x, CoopVecComponentType.Float16,
            matrix, 0, CoopVecComponentType.Float16,
            CoopVecMatrixLayout.RowMajor, false, 32);
    }
}

half evalLayer<L : ILayer>(L layer)
{
    return layer.eval(CoopVec<half, 16>(half(1.0)))[0];
}

half run<L : ILayer>(L layer)
{
#if defined(TARGET_SWITCH)
    __target_switch
    {
    case spirv:
        return evalLayer(layer);
    default:
        return 0;
    }
#elif defined(STAGE_SWITCH)
    __stage_switch
    {
    case compute:
        return evalLayer(layer);
    default:
        return 0;
    }
#elif defined(MATCHING_SWITCH)
    __target_switch
    {
    case hlsl:
        return evalLayer(layer);
    default:
        return 0;
    }
#else
    return evalLayer(layer);
#endif
}

uniform Layer layer;
RWStructuredBuffer<half> output;

[shader("compute")]
[numthreads(32, 1, 1)]
void main(uint tid : SV_DispatchThreadID)
{
#if defined(DIRECT)
#if defined(TARGET_SWITCH)
    __target_switch
    {
    case spirv:
        output[tid] = layer.eval(CoopVec<half, 16>(half(1.0)))[0];
    default:
        output[tid] = 0;
    }
#elif defined(MATCHING_SWITCH)
    __target_switch
    {
    case hlsl:
        output[tid] = layer.eval(CoopVec<half, 16>(half(1.0)))[0];
    default:
        output[tid] = 0;
    }
#else
    output[tid] = layer.eval(CoopVec<half, 16>(half(1.0)))[0];
#endif
#else
    output[tid] = run(layer);
#endif
}

// A generic entry point selected with a concrete argument
// (`-entry genericMain<Layer>`) concretizes the dispatches in its body; the same
// requirement must be enforced.
[shader("compute")]
[numthreads(32, 1, 1)]
void genericMain<L : ILayer>(uniform L genericLayer, uint tid : SV_DispatchThreadID)
{
    output[tid] = run(genericLayer);
}

// The dispatch through a static generic method resolves the same way.
struct Dispatcher
{
    static half run<L : ILayer>(L layer) { return evalLayer(layer); }
}

[shader("compute")]
[numthreads(32, 1, 1)]
void staticMain(uint tid : SV_DispatchThreadID)
{
    output[tid] = Dispatcher.run<Layer>(layer);
}
