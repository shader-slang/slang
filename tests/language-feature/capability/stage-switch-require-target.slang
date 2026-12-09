//TEST:SIMPLE(filecheck=CHECK):-target cpp -stage compute -entry computeMain

// Semantic checking turns the stage that a `__stage_switch` case names into its stage atom, so
// `case raygen:` becomes the stage `_raygen`. Capability checking judges the case by that stage
// and not by the alias `raygen`, which also requires a ray-tracing target. A function that
// requires C++ may therefore have a `case raygen:` arm, and C++ uses the `default` arm.

[require(cpp)]
int selectStage()
{
    __stage_switch
    {
    case raygen:
        return 1001;
    default:
        return 1002;
    }
}

RWStructuredBuffer<int> outputBuffer;

// CHECK-NOT: 1001
// CHECK: 1002
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectStage();
}
