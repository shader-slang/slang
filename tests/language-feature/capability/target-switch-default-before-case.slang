//TEST:SIMPLE(filecheck=HLSL):-target hlsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=GLSL):-target glsl -stage compute -entry computeMain

// The `default` case of a `__target_switch` stands for the targets that the other cases leave
// over, wherever the source places it. A function is therefore available on the target of a
// `case` that follows `default`, even when the body of `default` requires another target.
// `tests/diagnostics/target-switch-default-before-case.slang` checks the errors of such a `case`.

[require(glsl)]
int glslOnly()
{
    return 1001;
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

RWStructuredBuffer<int> outputBuffer;

// HLSL-NOT: 1001
// HLSL: 1002
//
// GLSL-NOT: 1002
// GLSL: 1001
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = selectByTarget();
}
