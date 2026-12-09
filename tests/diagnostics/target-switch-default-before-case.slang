//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target hlsl -stage compute -entry computeMain

// The `default` case of a `__target_switch` or a `__stage_switch` stands for the targets or
// stages that the other cases leave over, so capability inference visits it after them. A `case`
// that the source places after `default` is checked like any other `case`.

[require(glsl)]
int glslOnly()
{
    return 1;
}

[require(fragment)]
int fragmentOnly()
{
    return 2;
}

[require(compute)]
int computeOnly()
{
    return 3;
}

// `case hlsl:` follows `default` and calls a function that requires GLSL.
int defaultBeforeCase()
/*CHECK:
    ^^^^^^^^^^^^^^^^^ see definition of 'defaultBeforeCase'
*/
{
    __target_switch
    {
    default:
        return 0;
    case hlsl:
        return glslOnly();
/*CHECK:
        ^^^^^^ conflicting capability requirement
        ^^^^^^ + glsl}' that is conflicting
*/
    }
}

// `default` sits between two cases, and the `case` after it is the one with the conflict.
int defaultBetweenCases()
/*CHECK:
    ^^^^^^^^^^^^^^^^^^^ see definition of 'defaultBetweenCases'
*/
{
    __target_switch
    {
    case metal:
        return 1;
    default:
        return 0;
    case hlsl:
        return glslOnly();
/*CHECK:
        ^^^^^^ conflicting capability requirement
        ^^^^^^ + glsl}' that is conflicting
*/
    }
}

// `case compute:` follows `default` and calls a function that requires the fragment stage.
int defaultBeforeStageCase()
/*CHECK:
    ^^^^^^^^^^^^^^^^^^^^^^ see definition of 'defaultBeforeStageCase'
*/
{
    __stage_switch
    {
    default:
        return 0;
    case compute:
        return fragmentOnly();
/*CHECK:
        ^^^^^^ conflicting capability requirement
        ^^^^^^ statement requires capability '{fragment +
*/
    }
}

// `default` stands for every stage except the compute stage that the `case` after it names, so
// a body of `default` that requires the compute stage conflicts with it.
int defaultRequiresStageOfLaterCase()
/*CHECK:
    ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^ see definition of 'defaultRequiresStageOfLaterCase'
*/
{
    __stage_switch
    {
    default:
        return computeOnly();
/*CHECK:
        ^^^^^^ conflicting capability requirement
        ^^^^^^ statement requires capability '{compute +
*/
    case compute:
        return 0;
    }
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 0;
}
