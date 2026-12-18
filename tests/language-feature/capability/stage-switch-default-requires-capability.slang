//TEST:SIMPLE(filecheck=COMPUTE):-target hlsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=FRAGMENT):-target hlsl -stage fragment -entry fragmentMain

// The `default` case of a `__stage_switch` stands for the stages that the other cases leave
// over, and its body may require a capability that those stages have. The function below is
// available in a compute shader through `case compute:` and in a fragment shader through
// `default`.

[require(fragment)]
int fragmentOnly()
{
    return 2001;
}

int selectByStage()
{
    __stage_switch
    {
    case compute:
        return 2002;
    default:
        return fragmentOnly();
    }
}

RWStructuredBuffer<int> outputBuffer;

// COMPUTE-NOT: 2001
// COMPUTE: 2002
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectByStage();
}

// FRAGMENT-NOT: 2002
// FRAGMENT: 2001
[shader("fragment")]
float4 fragmentMain() : SV_Target
{
    return float4(selectByStage());
}
