//TEST:SIMPLE(filecheck=HLSL):-target hlsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=GLSL):-target glsl -stage compute -entry computeMain

// The `default` case of a `__target_switch` or a `__stage_switch` stands for the targets or
// stages that the other cases leave over, wherever the source places it. A function is therefore
// available on the target or stage of a `case` that follows `default`, even when the body of
// `default` requires something else.
// `tests/diagnostics/target-switch-default-before-case.slang` checks the errors of such a `case`.

[require(glsl)]
int glslOnly()
{
    return 1001;
}

[require(fragment)]
int fragmentOnly()
{
    return 2001;
}

// `default` requires GLSL, and `case hlsl:` makes the function available on HLSL as well.
int selectByTarget()
{
    __target_switch
    {
    default:
        return glslOnly();
    case hlsl:
        return 1002;
    }
}

// `default` requires the fragment stage, and `case compute:` makes the function available in a
// compute shader as well.
int selectByStage()
{
    __stage_switch
    {
    default:
        return fragmentOnly();
    case compute:
        return 2002;
    }
}

RWStructuredBuffer<int> outputBuffer;

// HLSL-NOT: 1001
// HLSL: 1002
// HLSL-NOT: 2001
// HLSL: 2002
//
// GLSL-NOT: 1002
// GLSL: 1001
// GLSL-NOT: 2001
// GLSL: 2002
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectByTarget();
    outputBuffer[1] = selectByStage();
}
